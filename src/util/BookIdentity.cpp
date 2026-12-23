#include "BookIdentity.h"

#include <HalStorage.h>
#include <Logging.h>

#include <algorithm>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string_view>
#include <vector>

namespace BookIdentity {
namespace {
constexpr char kIndexPath[] = "/.crosspoint/book-index.txt";
// Everything that belongs to "my place in this book". Path-bound files (progress-path.bin) and caches are left out.
constexpr const char* kPlaceFiles[] = {"progress.bin",          "progress.bin.bak",  "progress_percent.bin",
                                       "reader_settings.bin",   "dictionary.manual", "dictionary.bin",
                                       "dictionary.unassigned", "seek_mark.bin"};
constexpr uint32_t kEocdSignature = 0x06054b50;
constexpr uint32_t kCentralSignature = 0x02014b50;
constexpr size_t kEocdMinSize = 22;
constexpr size_t kCentralHeaderSize = 46;

struct Entry {
  uint64_t key;
  std::string folder;
};

uint16_t le16(const uint8_t* p) { return static_cast<uint16_t>(p[0] | (p[1] << 8)); }
uint32_t le32(const uint8_t* p) {
  return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) | (static_cast<uint32_t>(p[2]) << 16) |
         (static_cast<uint32_t>(p[3]) << 24);
}

uint64_t mix(uint64_t h) {
  h ^= h >> 33;
  h *= 0xff51afd7ed558ccdull;
  h ^= h >> 33;
  h *= 0xc4ceb9fe1a85ec53ull;
  h ^= h >> 33;
  return h;
}

bool isTextEntry(std::string_view name) {
  const auto endsWith = [&](std::string_view suffix) {
    if (name.size() < suffix.size()) return false;
    for (size_t i = 0; i < suffix.size(); ++i) {
      char c = name[name.size() - suffix.size() + i];
      if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
      if (c != suffix[i]) return false;
    }
    return true;
  };
  return endsWith(".html") || endsWith(".xhtml") || endsWith(".htm");
}

std::string folderName(const std::string& cachePath) {
  const size_t slash = cachePath.find_last_of('/');
  return slash == std::string::npos ? cachePath : cachePath.substr(slash + 1);
}

std::vector<Entry> loadIndex() {
  std::vector<Entry> entries;
  HalFile file;
  if (!Storage.openFileForRead("BKID", kIndexPath, file)) return entries;
  std::string line;
  char chunk[512];
  const auto flush = [&]() {
    if (line.size() > 17 && line[16] == ' ') {
      Entry e{std::strtoull(line.substr(0, 16).c_str(), nullptr, 16), line.substr(17)};
      if (e.key != 0 && !e.folder.empty()) entries.push_back(std::move(e));
    }
    line.clear();
  };
  // Read the progress index one SD sector at a time. Lines can span chunks.
  int count;
  while ((count = file.read(chunk, sizeof(chunk))) > 0) {
    for (int i = 0; i < count; ++i) {
      const char c = chunk[i];
      if (c == '\n')
        flush();
      else if (c != '\r' && line.size() < 128)
        line.push_back(c);
    }
  }
  flush();
  file.close();
  return entries;
}

void saveIndex(const std::vector<Entry>& entries) {
  HalFile file;
  if (!Storage.openFileForWrite("BKID", kIndexPath, file)) {
    LOG_ERR("BKID", "Cannot write the book index");
    return;
  }
  char key[20];
  for (const auto& e : entries) {
    snprintf(key, sizeof(key), "%016" PRIx64 " ", e.key);
    file.write(reinterpret_cast<const uint8_t*>(key), 17);
    file.write(reinterpret_cast<const uint8_t*>(e.folder.data()), e.folder.size());
    file.write(reinterpret_cast<const uint8_t*>("\n"), 1);
  }
  file.close();
}

bool copyFile(const std::string& from, const std::string& to) {
  HalFile in;
  if (!Storage.openFileForRead("BKID", from, in)) return false;
  HalFile out;
  if (!Storage.openFileForWrite("BKID", to, out)) {
    in.close();
    return false;
  }
  uint8_t buf[256];
  bool ok = true;
  int n = 0;
  while ((n = in.read(buf, sizeof(buf))) > 0) {
    if (out.write(buf, static_cast<size_t>(n)) != static_cast<size_t>(n)) {
      ok = false;
      break;
    }
  }
  in.close();
  out.close();
  return ok;
}

bool hasPlace(const std::string& cachePath) { return Storage.exists((cachePath + "/progress.bin").c_str()); }
}  // namespace

uint64_t contentKey(const std::string& epubPath) {
  HalFile file;
  if (!Storage.openFileForRead("BKID", epubPath, file)) return 0;
  const size_t size = file.fileSize();
  uint64_t key = 0;
  // The end-of-central-directory record sits in the last 22 bytes when the ZIP has no comment (EPUBs don't).
  uint8_t eocd[kEocdMinSize];
  if (size >= kEocdMinSize && file.seek(size - kEocdMinSize) && file.read(eocd, sizeof(eocd)) == sizeof(eocd) &&
      le32(eocd) == kEocdSignature) {
    const uint16_t count = le16(eocd + 10);
    size_t pos = le32(eocd + 16);
    uint8_t header[kCentralHeaderSize];
    char name[256];
    int textFiles = 0;
    for (uint16_t i = 0; i < count; ++i) {
      if (!file.seek(pos) || file.read(header, sizeof(header)) != sizeof(header) || le32(header) != kCentralSignature) {
        key = 0;
        textFiles = 0;
        break;
      }
      const uint16_t nameLen = le16(header + 28);
      const size_t nameRead = nameLen < sizeof(name) ? nameLen : sizeof(name) - 1;
      if (file.read(name, nameRead) != static_cast<int>(nameRead)) break;
      if (isTextEntry(std::string_view(name, nameRead))) {
        // Order-independent: the sum of mixed (CRC, size) pairs.
        key += mix((static_cast<uint64_t>(le32(header + 16)) << 32) | le32(header + 24));
        ++textFiles;
      }
      pos += kCentralHeaderSize + nameLen + le16(header + 30) + le16(header + 32);
    }
    if (textFiles == 0) key = 0;
  }
  file.close();
  return key;
}

void adoptProgress(const std::string& epubPath, const std::string& cachePath) {
  if (cachePath.empty()) return;
  const std::string folder = folderName(cachePath);
  auto index = loadIndex();
  uint64_t key = 0;
  // Last entry for this folder wins, so read the index from the end.
  const auto it = std::find_if(index.rbegin(), index.rend(), [&folder](const auto& e) { return e.folder == folder; });
  if (it != index.rend()) key = it->key;
  const bool known = key != 0;
  if (known && hasPlace(cachePath)) return;  // the usual open: nothing to do
  if (!known) key = contentKey(epubPath);
  if (key == 0) return;

  if (!hasPlace(cachePath)) {
    for (const auto& e : index) {
      if (e.key != key || e.folder == folder) continue;
      const std::string oldCache = "/.crosspoint/" + e.folder;
      if (!hasPlace(oldCache)) continue;
      Storage.mkdir(cachePath.c_str());
      for (const char* name : kPlaceFiles) {
        const std::string from = oldCache + "/" + name;
        if (Storage.exists(from.c_str())) copyFile(from, cachePath + "/" + name);
      }
      LOG_INF("BKID", "Kept your place: %s continues from %s", folder.c_str(), e.folder.c_str());
      break;
    }
  }
  if (known) return;
  // Remember this folder. Older folders for the same contents stay listed until their place is gone, so a book
  // moved back to an earlier name still finds it.
  index.push_back({key, folder});
  saveIndex(index);
}

}  // namespace BookIdentity
