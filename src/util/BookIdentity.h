#pragma once

#include <cstdint>
#include <string>

// Keeps your place when a book's file is renamed or moved (Calibre renames files when titles change).
//
// Reading progress lives on the SD card under /.crosspoint/epub_<hash of the path>/, never inside the book. A
// renamed book gets a new, empty cache folder. To carry the place over, each book is also recognized by its
// CONTENTS: the CRC-32s of its text files (.html/.xhtml/.htm) from the ZIP directory. Calibre's metadata edits
// change the OPF and cover, not the text, so the key survives them.
//
// /.crosspoint/book-index.txt maps content key -> cache folder, one line per book ("<16 hex> <folder>").
namespace BookIdentity {

// On opening an EPUB: if this cache folder has no place saved yet but another folder holds a place for a book with
// the same contents, copy that place (and the book's own settings) over. Then remember this folder for the key.
// Costs one ZIP directory walk only the first time a folder is seen; after that it is a small text lookup.
void adoptProgress(const std::string& epubPath, const std::string& cachePath);

// The content key of an EPUB, or 0 when its ZIP directory cannot be read. Exposed for tests.
uint64_t contentKey(const std::string& epubPath);

}  // namespace BookIdentity
