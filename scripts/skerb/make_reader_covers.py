#!/usr/bin/env python3
"""Make Skerb Reader cover pictures on a PC, straight onto the SD card.

The reader shows small black-and-white cover pictures on Home and in the Library,
and a full-screen one on each book's cover page. Making them on the device means
unzipping and decoding every cover, which is slow. This script makes the exact
same files on a PC so the reader only has to show them.

Usage (Windows, SD card in drive E:):
    py make_reader_covers.py E:\\

Run it after copying new books to the card. Books that already have their
pictures are skipped, so later runs are quick. Needs Pillow (pip install pillow).

The big cover-page picture is never cut: the whole cover is scaled to fit inside
the frame. The small Library picture fills its 2:3 slot edge to edge (trimming a
sliver off a cover with a different shape) so the Library grid stays even.
Pictures made by older versions are remade once, and only the two cover files
are touched: reading progress and the rest of .crosspoint stay.

What it writes, per book, into <card>/.crosspoint/epub_<id>/:
    thumb_132x198_v2.bmp   Library grid covers (filled)
    thumb_533x800_v2.bmp   Home and the full-screen cover page (whole)
<id> is the FNV-1a 64-bit hash of the book's path on the card ("/Books/x.epub"),
the same name the firmware uses (Epub::cachePathForFilePath).
"""

import io
import os
import posixpath
import struct
import sys
import zipfile
import xml.etree.ElementTree as ET

try:
    from PIL import Image, ImageOps
except ImportError:
    sys.exit("Pillow is missing. Install it with:  py -m pip install pillow")
from urllib.parse import unquote

# (width, height, mode) of each frame; sizes must match the firmware's thumbnail names.
# "fill" covers the whole slot (crop the overflow), "fit" keeps the whole cover (may be narrower than the slot).
SIZES = [(132, 198, "fill"), (533, 800, "fit")]
OLD_FIT_MARKER = "pc_cover_fit_v1"  # v1 made both pictures "fit": its big picture is right, its small one is not
FIT_MARKER = "pc_cover_fit_v2"  # in each book's cache folder once both pictures are made by this version
CONTRAST = 1.15  # lib/GfxRenderer/BitmapHelpers.cpp CONTRAST_FACTOR
SKIP_DIRS = {".crosspoint", "sleep", "screenshots", "System Volume Information"}


def fnv1a64(text: str) -> int:
    h = 14695981039346656037
    for b in text.encode("utf-8"):
        h ^= b
        h = (h * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return h


def local(tag: str) -> str:
    return tag.rsplit("}", 1)[-1]


def find_cover_bytes(epub_path: str):
    """Return the cover image bytes of an EPUB, or None when it has no cover image."""
    with zipfile.ZipFile(epub_path) as z:
        names = set(z.namelist())
        container = ET.fromstring(z.read("META-INF/container.xml"))
        opf_path = next(
            (el.get("full-path") for el in container.iter() if local(el.tag) == "rootfile" and el.get("full-path")),
            None,
        )
        if not opf_path or opf_path not in names:
            return None
        opf = ET.fromstring(z.read(opf_path))
        base = posixpath.dirname(opf_path)
        items = {}
        cover_href = None
        for el in opf.iter():
            if local(el.tag) == "item":
                items[el.get("id")] = (el.get("href") or "", el.get("media-type") or "", el.get("properties") or "")
        for item_id, (href, media, props) in items.items():
            if "cover-image" in props.split():
                cover_href = href
        if not cover_href:
            for el in opf.iter():
                if local(el.tag) == "meta" and el.get("name") == "cover" and el.get("content") in items:
                    cover_href = items[el.get("content")][0]
        if not cover_href:
            for item_id, (href, media, props) in items.items():
                if media.startswith("image/") and "cover" in (item_id or "").lower() + href.lower():
                    cover_href = href
                    break
        if not cover_href:
            return None
        full = posixpath.normpath(posixpath.join(base, unquote(cover_href)))
        if full not in names:
            return None
        return z.read(full)


def atkinson_1bit(gray: Image.Image):
    """Atkinson-dither an 8-bit image to rows of 0/1 (1 = white), like the firmware's Atkinson1BitDitherer."""
    w, h = gray.size
    px = gray.tobytes()
    err = [0] * ((w + 4) * (h + 2))
    stride = w + 4
    out = bytearray(w * h)
    for y in range(h):
        row = y * w
        erow = y * stride + 2
        for x in range(w):
            g = int((px[row + x] - 128) * CONTRAST + 128)
            g = 0 if g < 0 else 255 if g > 255 else g
            v = g + err[erow + x]
            v = 0 if v < 0 else 255 if v > 255 else v
            if v < 128:
                q = 0
                e = v >> 3
            else:
                q = 1
                e = (v - 255) >> 3
            out[row + x] = q
            i = erow + x
            err[i + 1] += e
            err[i + 2] += e
            err[i + stride - 1] += e
            err[i + stride] += e
            err[i + stride + 1] += e
            err[i + 2 * stride] += e
    return out


def write_bmp_1bit(path: str, bits, w: int, h: int):
    """Top-down 1-bit BMP with a black/white palette, the layout the firmware writes and checks."""
    row_bytes = (w + 31) // 32 * 4
    data = bytearray(row_bytes * h)
    for y in range(h):
        base = y * row_bytes
        for x in range(w):
            if bits[y * w + x]:
                data[base + (x >> 3)] |= 0x80 >> (x & 7)
    header_size = 14 + 40 + 8
    file_header = struct.pack("<2sIHHI", b"BM", header_size + len(data), 0, 0, header_size)
    info = struct.pack("<IiiHHIIiiII", 40, w, -h, 1, 1, 0, len(data), 2835, 2835, 2, 2)
    palette = bytes([0, 0, 0, 0, 255, 255, 255, 0])
    tmp = path + ".tmp"
    with open(tmp, "wb") as f:
        f.write(file_header + info + palette + data)
    os.replace(tmp, path)


def make_thumbs(card_root: str, epub_path: str) -> str:
    rel = os.path.relpath(epub_path, card_root).replace(os.sep, "/")
    device_path = "/" + rel
    cache_dir = os.path.join(card_root, ".crosspoint", "epub_%d" % fnv1a64(device_path))
    targets = [(w, h, mode, os.path.join(cache_dir, "thumb_%dx%d_v2.bmp" % (w, h))) for w, h, mode in SIZES]
    marker = os.path.join(cache_dir, FIT_MARKER)
    redo = not os.path.exists(marker)  # made by an older version (or by the reader itself)
    big_ok = os.path.exists(os.path.join(cache_dir, OLD_FIT_MARKER))  # v1 already made the big picture whole
    if not redo and all(os.path.exists(t[3]) for t in targets):
        return "skip"
    data = find_cover_bytes(epub_path)
    if not data:
        return "nocover"  # the reader makes its own title cover for these
    img = Image.open(io.BytesIO(data))
    img = ImageOps.exif_transpose(img).convert("L")
    os.makedirs(cache_dir, exist_ok=True)
    any_existing = any(os.path.exists(t[3]) for t in targets)
    for w, h, mode, target in targets:
        if os.path.exists(target) and (not redo or (mode == "fit" and big_ok)):
            continue
        if mode == "fill":
            # Library grid: fill the slot so every tile is the same size; a slightly different shape loses a
            # sliver at the edges, which is invisible at this size.
            fitted = ImageOps.fit(img, (w, h), method=Image.LANCZOS, centering=(0.5, 0.5))
        else:
            # Cover page: fit the whole cover inside the frame, never crop. The picture keeps its own shape, so
            # it can be narrower than the frame (a 480x800 cover stays 480x800 in the 533x800 slot): the reader
            # reads the real size from the file and centres it.
            fitted = ImageOps.contain(img, (w, h), method=Image.LANCZOS)
        fw, fh = fitted.size
        write_bmp_1bit(target, atkinson_1bit(fitted), fw, fh)
    with open(marker, "w") as f:
        f.write("library cover filled, cover page fitted whole by make_reader_covers.py\n")
    return "remade" if redo and any_existing else "made"


def make_all(root: str) -> dict:
    """Make cover pictures for every EPUB on the card at root; returns counts."""
    counts = {"made": 0, "remade": 0, "skip": 0, "nocover": 0, "error": 0}
    for dirpath, dirnames, filenames in os.walk(root):
        dirnames[:] = [d for d in dirnames if d not in SKIP_DIRS and not d.startswith(".")]
        for name in sorted(filenames):
            if not name.lower().endswith(".epub") or name.startswith("."):
                continue
            path = os.path.join(dirpath, name)
            try:
                result = make_thumbs(root, path)
            except Exception as exc:  # one bad book must not stop the rest
                result = "error"
                print("  could not read %s: %s" % (name, exc))
            counts[result] += 1
            if result in ("made", "remade"):
                print("  covers %s: %s" % (result, name))
    print(
        "Done. Made %d, fixed %d, already there %d, no cover image %d, errors %d."
        % (counts["made"], counts["remade"], counts["skip"], counts["nocover"], counts["error"])
    )
    return counts


def main():
    if len(sys.argv) != 2:
        sys.exit("Usage: py make_reader_covers.py <SD card folder, for example E:\\>")
    root = os.path.abspath(sys.argv[1])
    if not os.path.isdir(root):
        sys.exit("Not a folder: %s" % root)
    make_all(root)


if __name__ == "__main__":
    main()
