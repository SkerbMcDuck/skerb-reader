#!/usr/bin/env python3
"""Repacks ChatGPT's Skerbie control art for drawIcon (skerb-collab, handoffs/2026-12-23).

Controls03 (nine framed 80x48 keys) and the three new Icons05 glyphs arrive row by row, left to right, 1 = white.
drawIcon wants one row of bytes per screen column, right to left. Writes src/components/icons/SkerbieControls.h:
  python3 scripts/make_skerbie_controls.py <SkerbieControls.h> <Skerbie05.h>
"""
import re
import sys
from pathlib import Path

OUT = Path("src/components/icons/SkerbieControls.h")
KEYS = ("Back", "Sort", "Minus", "Plus", "Apply", "Mark", "Marked", "Return")
GLYPHS = ("Seek48", "Sun48", "RadiosOff48")


def repack(source, names):
    lines = []
    for name in names:
        body = re.search(rf"uint8_t {name}Data\[\]\s*=\s*\{{([^}}]*)\}}", source).group(1)
        data = [int(v) for v in re.findall(r"\d+", body)]
        w, h = map(int, re.search(rf"Icon {name}\s*=\s*\{{{name}Data,(\d+),(\d+)\}}", source).groups())
        stride = (w + 7) // 8
        assert len(data) == stride * h, name
        out = []
        for x in reversed(range(w)):
            column = [0xFF] * ((h + 7) // 8)
            for y in range(h):
                if not data[y * stride + x // 8] & (0x80 >> (x % 8)):
                    column[y // 8] &= ~(0x80 >> (y % 8)) & 0xFF
            out += column
        lines.append(f"inline constexpr uint8_t {name}Data[] = {{")
        lines += ["    " + ", ".join(f"0x{b:02x}" for b in out[i : i + 16]) + "," for i in range(0, len(out), 16)]
        lines += ["};", f"inline constexpr skerb_style::Icon {name} = {{{name}Data, {w}, {h}}};"]
    return lines


def main():
    controls, icons = (Path(p).read_text() for p in sys.argv[1:3])
    lines = [
        "#pragma once",
        "// Skerbie Controls03 and Icons05, repacked by scripts/make_skerbie_controls.py: do not edit by hand.",
        '#include "components/icons/SkerbAssets.h"',
        "",
        "namespace skerbie03 {",
        *repack(controls, KEYS),
        "}  // namespace skerbie03",
        "",
        "namespace skerbie05 {",
        *repack(icons, GLYPHS),
        "}  // namespace skerbie05",
    ]
    OUT.write_text("\n".join(lines) + "\n")


if __name__ == "__main__":
    main()
