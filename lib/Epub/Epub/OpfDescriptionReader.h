#pragma once

#include <Print.h>

#include <string>

// Picks the book description out of a content.opf while it streams by, without a parser or a full copy: the text
// between <dc:description ...> and </dc:description>, at most kMaxBytes of it. text() returns it as plain text (tags
// dropped, entities decoded). Stops the stream (a short write) once it has the description or the metadata ends.
class OpfDescriptionReader final : public Print {
 public:
  static constexpr size_t kMaxBytes = 4096;

  size_t write(uint8_t c) override;
  size_t write(const uint8_t* buffer, size_t size) override;
  std::string text() const;

 private:
  enum class State { Searching, InTag, Reading, Done };
  State state = State::Searching;
  std::string window;  // the last few characters while searching
  std::string raw;
};
