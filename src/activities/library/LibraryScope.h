#pragma once

// Skerb Reader shelves: a fixed filter applied on top of the Library index.
// The Library keeps its own sort, search and file-type filters; a scope only
// narrows which indexed books are eligible.

#include <cstdint>
#include <string>

struct LibraryScope {
  enum class Kind : uint8_t {
    All,       // plain Library, no shelf filter
    Reading,   // opened (has saved progress) and not finished
    Unread,    // never opened and not finished
    Finished,  // marked finished
    Author,    // one author, matched on the index's settled author spelling
    Series,    // one series, shown in series order
  };

  Kind kind = Kind::All;
  // Author or series name for the Author/Series kinds; unused otherwise.
  std::string value;
  // Header title shown while the scope is active.
  std::string title;

  bool active() const { return kind != Kind::All; }
  bool needsReadingState() const { return kind == Kind::Reading || kind == Kind::Unread || kind == Kind::Finished; }
};
