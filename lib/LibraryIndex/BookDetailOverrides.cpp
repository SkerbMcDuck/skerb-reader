#include "BookDetailOverrides.h"

#include <HalStorage.h>
#include <Logging.h>

#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>

#include "LibraryFormat.h"

namespace library {
namespace {

constexpr char OVERRIDES_PATH[] = "/.crosspoint/skerb_book_details.tsv";
constexpr char OVERRIDES_TMP_PATH[] = "/.crosspoint/skerb_book_details.tsv.tmp";
constexpr size_t MAX_FIELD_BYTES = BookDetailOverrides::MAX_FIELD_BYTES;
constexpr size_t MAX_ENTRIES = 4096;

// Tabs and newlines are the file's separators; user text cannot contain them.
std::string clean(const std::string& text) {
  std::string out = text.substr(0, MAX_FIELD_BYTES);
  for (char& c : out) {
    if (c == '\t' || c == '\n' || c == '\r') c = ' ';
  }
  return out;
}

bool readLine(HalFile& file, std::string& line) {
  line.clear();
  bool any = false;
  while (file.available() > 0) {
    const int c = file.read();
    if (c < 0) break;
    any = true;
    if (c == '\n') return true;
    if (line.size() < 4 * MAX_FIELD_BYTES + 32) line.push_back(static_cast<char>(c));
  }
  return any;
}

}  // namespace

const char* BookDetailOverrides::path() { return OVERRIDES_PATH; }

bool BookDetailOverrides::load() {
  entries.clear();
  if (!Storage.exists(OVERRIDES_PATH)) return true;
  HalFile file;
  if (!Storage.openFileForRead("BOOKDET", OVERRIDES_PATH, file)) {
    LOG_ERR("BOOKDET", "Cannot open %s", OVERRIDES_PATH);
    return false;
  }
  std::string line;
  while (entries.size() < MAX_ENTRIES && readLine(file, line)) {
    if (line.empty()) continue;
    BookDetailOverride entry;
    size_t fieldStart = 0;
    std::string fields[5];
    int count = 0;
    for (size_t i = 0; i <= line.size() && count < 5; ++i) {
      if (i == line.size() || line[i] == '\t') {
        fields[count++] = line.substr(fieldStart, i - fieldStart);
        fieldStart = i + 1;
      }
    }
    if (count != 5) continue;
    char* end = nullptr;
    entry.pathHash = std::strtoull(fields[0].c_str(), &end, 16);
    if (end == fields[0].c_str()) continue;
    entry.title = std::move(fields[1]);
    entry.author = std::move(fields[2]);
    entry.series = std::move(fields[3]);
    entry.seriesNumber = std::move(fields[4]);
    set(std::move(entry));
  }
  file.close();
  return true;
}

bool BookDetailOverrides::save() const {
  HalFile file;
  if (!Storage.openFileForWrite("BOOKDET", OVERRIDES_TMP_PATH, file)) {
    LOG_ERR("BOOKDET", "Cannot write %s", OVERRIDES_TMP_PATH);
    return false;
  }
  bool ok = true;
  char hash[17];
  for (const auto& entry : entries) {
    snprintf(hash, sizeof(hash), "%016" PRIx64, entry.pathHash);
    std::string line = hash;
    line.push_back('\t');
    line += clean(entry.title);
    line.push_back('\t');
    line += clean(entry.author);
    line.push_back('\t');
    line += clean(entry.series);
    line.push_back('\t');
    line += clean(entry.seriesNumber);
    line.push_back('\n');
    if (file.write(reinterpret_cast<const uint8_t*>(line.data()), line.size()) != line.size()) {
      ok = false;
      break;
    }
  }
  if (!file.close()) ok = false;
  if (!ok) {
    LOG_ERR("BOOKDET", "Writing book details failed");
    Storage.remove(OVERRIDES_TMP_PATH);
    return false;
  }
  if (Storage.exists(OVERRIDES_PATH) && !Storage.remove(OVERRIDES_PATH)) {
    LOG_ERR("BOOKDET", "Cannot replace %s", OVERRIDES_PATH);
    return false;
  }
  if (!Storage.rename(OVERRIDES_TMP_PATH, OVERRIDES_PATH)) {
    LOG_ERR("BOOKDET", "Cannot publish %s", OVERRIDES_PATH);
    return false;
  }
  return true;
}

const BookDetailOverride* BookDetailOverrides::find(const uint64_t pathHash) const {
  for (const auto& entry : entries) {
    if (entry.pathHash == pathHash) return &entry;
  }
  return nullptr;
}

void BookDetailOverrides::set(BookDetailOverride entry) {
  for (auto& existing : entries) {
    if (existing.pathHash == entry.pathHash) {
      existing = std::move(entry);
      return;
    }
  }
  entries.push_back(std::move(entry));
}

std::string seriesPositionText(const uint32_t sortableBits) {
  if (sortableBits == CLIX_UNKNOWN_SERIES_POSITION) return std::string();
  // Inverse of the builder's sign flip: positives had the sign bit set.
  const uint32_t bits = (sortableBits & 0x80000000u) ? (sortableBits ^ 0x80000000u) : ~sortableBits;
  float value = 0;
  memcpy(&value, &bits, sizeof(value));
  char text[24];
  snprintf(text, sizeof(text), "%g", static_cast<double>(value));
  return text;
}

}  // namespace library
