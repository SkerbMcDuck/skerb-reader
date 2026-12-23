#include "OpfDescriptionReader.h"

#include <Utf8.h>

#include <cstdlib>
#include <cstring>

#include "htmlEntities.h"

namespace {
constexpr char kOpen[] = "<dc:description";
constexpr char kClose[] = "</dc:description";
constexpr char kMetadataEnd[] = "</metadata";
constexpr size_t kWindow = sizeof(kOpen) - 1;

bool endsWith(const std::string& text, const char* suffix) {
  const size_t length = strlen(suffix);
  return text.size() >= length && text.compare(text.size() - length, length, suffix) == 0;
}

std::string decodeEntities(const std::string& in) {
  std::string out;
  out.reserve(in.size());
  for (size_t i = 0; i < in.size(); ++i) {
    const size_t end = in[i] == '&' ? in.find(';', i) : std::string::npos;
    if (end == std::string::npos || end - i > 10) {
      out.push_back(in[i]);
      continue;
    }
    if (in[i + 1] == '#') {
      const bool hex = in[i + 2] == 'x' || in[i + 2] == 'X';
      const unsigned long code = strtoul(in.c_str() + i + (hex ? 3 : 2), nullptr, hex ? 16 : 10);
      if (code > 0 && code <= 0x10FFFF) utf8AppendCodepoint(static_cast<uint32_t>(code), out);
    } else if (const char* value = lookupHtmlEntity(in.c_str() + i, end - i + 1)) {
      out.append(value);
    } else {
      out.append(in, i, end - i + 1);
    }
    i = end;
  }
  return out;
}

// Tags out; paragraph and line breaks become newlines, other runs of white space a single space.
std::string plainText(const std::string& in) {
  std::string out;
  out.reserve(in.size());
  const auto gap = [&out](const char c) {
    if (out.empty() || out.back() == '\n') return;
    if (out.back() == ' ') out.pop_back();
    out.push_back(c);
  };
  for (size_t i = 0; i < in.size(); ++i) {
    if (in.compare(i, 9, "<![CDATA[") == 0) {
      i += 8;
    } else if (in.compare(i, 3, "]]>") == 0) {
      i += 2;
    } else if (in[i] == '<') {
      const size_t end = in.find('>', i);
      if (end == std::string::npos) break;
      if (in.compare(i, 3, "<br") == 0 || in.compare(i, 3, "</p") == 0 || in.compare(i, 5, "</div") == 0) gap('\n');
      i = end;
    } else if (in[i] == ' ' || in[i] == '\n' || in[i] == '\r' || in[i] == '\t') {
      if (!out.empty() && out.back() != ' ') gap(' ');
    } else {
      out.push_back(in[i]);
    }
  }
  while (!out.empty() && (out.back() == ' ' || out.back() == '\n')) out.pop_back();
  return out;
}
}  // namespace

size_t OpfDescriptionReader::write(const uint8_t c) { return write(&c, 1); }

size_t OpfDescriptionReader::write(const uint8_t* buffer, const size_t size) {
  for (size_t i = 0; i < size; ++i) {
    const char c = static_cast<char>(buffer[i]);
    switch (state) {
      case State::Searching:
        if (window.size() == kWindow) window.erase(0, 1);
        window.push_back(c);
        if (window == kOpen) state = State::InTag;
        if (endsWith(window, kMetadataEnd)) state = State::Done;
        break;
      case State::InTag:
        if (c == '>') state = window.back() == '/' ? State::Done : State::Reading;
        window.back() = c;
        break;
      case State::Reading:
        raw.push_back(c);
        if (c == 'n' && endsWith(raw, kClose)) {
          raw.resize(raw.size() - (sizeof(kClose) - 1));
          state = State::Done;
        } else if (raw.size() >= kMaxBytes) {
          raw.resize(raw.find_last_of(' ') == std::string::npos ? 0 : raw.find_last_of(' '));  // whole words only
          state = State::Done;
        }
        break;
      case State::Done:
        return i;
    }
  }
  return size;
}

std::string OpfDescriptionReader::text() const {
  // Descriptions are usually HTML escaped into the XML, sometimes with entities of their own inside.
  return decodeEntities(plainText(decodeEntities(raw)));
}
