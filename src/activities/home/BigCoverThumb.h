#pragma once

#include <string>

class GfxRenderer;

// The screen-height cover thumbnail shared by Skerb Home and the cover page. Made once per book and kept in the
// book's cache folder. A never-opened book reads only its package file to find the cover (fast); an opened book
// uses its existing cache. Returns the thumbnail path, or an empty string when the book has no usable cover.
std::string ensureBigCoverThumb(const GfxRenderer& renderer, const std::string& bookPath);

// Removes each book's Library tile picture once (marker library_whole_v1), so the reader remakes every old tile
// as the whole cover. Returns true the one time it runs for a book.
bool dropOldLibraryThumb(const std::string& bookPath, const std::string& thumbPath);
