#pragma once

// Skerb Reader: book details the user edited on the device.
//
// Kept in one small text file on the SD card, keyed by the Library's complete
// path hash, so the book file itself is never rewritten. The Library builder
// applies an override after reading the book's own metadata, so edits win
// over the EPUB and survive rebuilds. Moving or renaming the book changes its
// path hash, which drops the override, like other path-keyed book state.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace library {

struct BookDetailOverride {
  uint64_t pathHash = 0;
  // An empty title keeps the book's own title (or filename); empty author and
  // series mean "none". seriesNumber is free text such as "3" or "2.5".
  std::string title;
  std::string author;
  std::string series;
  std::string seriesNumber;
};

class BookDetailOverrides {
 public:
  static constexpr size_t MAX_FIELD_BYTES = 255;
  // A missing file is an empty set and counts as success.
  bool load();
  bool save() const;
  const BookDetailOverride* find(uint64_t pathHash) const;
  void set(BookDetailOverride entry);
  bool empty() const { return entries.empty(); }

  static const char* path();

 private:
  std::vector<BookDetailOverride> entries;
};

// Text form of an index series position, for pre-filling the edit dialog.
// Empty for the "unknown" sentinel.
std::string seriesPositionText(uint32_t sortableBits);

}  // namespace library
