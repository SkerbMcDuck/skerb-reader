#pragma once

#include <cstdint>
#include <optional>
#include <string>

// The one bookmark Seek can place in a book. It stays put until it is moved or removed by hand, and it is separate
// from the reading position. Stored in the book's cache folder as seek_mark.bin (docs/file-formats.md).
namespace SeekBookmark {
struct Mark {
  uint16_t spineIndex = 0;
  uint16_t paragraphIndex = UINT16_MAX;  // UINT16_MAX: unknown, use progress
  float progress = 0.0f;                 // 0..1 within the chapter
};

std::optional<Mark> load(const std::string& cachePath, int spineCount);
bool save(const std::string& cachePath, const Mark& mark);
bool remove(const std::string& cachePath);
}  // namespace SeekBookmark
