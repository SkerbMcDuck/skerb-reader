#include "DictionaryEraPick.h"

#include <Epub.h>
#include <HalStorage.h>
#include <Logging.h>

// Dictionary names are resolved against the installed catalog.
#include <algorithm>
#include <string>

#include "DictionaryRegistry.h"

namespace DictionaryEraPick {
namespace {
void writeFile(const std::string& path, const std::string& content) {
  HalFile f;
  if (!Storage.openFileForWrite("DERA", path, f)) {
    LOG_ERR("DERA", "Cannot write %s", path.c_str());
    return;
  }
  f.write(reinterpret_cast<const uint8_t*>(content.data()), content.size());
  f.close();
}

std::string readFile(const std::string& path) {
  std::string content;
  HalFile f;
  if (!Storage.openFileForRead("DERA", path, f)) return content;
  const int size = static_cast<int>(f.fileSize());
  if (size > 0 && size < 512) {
    content.resize(size);
    const int n = f.read(&content[0], size);
    content.resize(n > 0 ? n : 0);
  }
  f.close();
  return content;
}

void applyDefault(const std::string& cache) {
  if (dictionaryRegistry.getEntries().empty()) dictionaryRegistry.discover();
  const auto& entries = dictionaryRegistry.getEntries();
  const auto modern = std::find_if(entries.begin(), entries.end(), [](const DictionaryEntry& entry) {
    std::string name = entry.name;
    std::transform(name.begin(), name.end(), name.begin(),
                   [](char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; });
    return name.find("modern") != std::string::npos;
  });
  const std::string file = cache + "/dictionary.bin";
  if (modern == entries.end()) {
    if (Storage.exists(file.c_str())) Storage.remove(file.c_str());
  } else if (readFile(file) != modern->basePath) {
    writeFile(file, modern->basePath);
  }
}

std::string manualMarker(const std::string& cache) { return cache + "/dictionary.manual"; }
}  // namespace

void apply(const Epub& epub) {
  const std::string& cache = epub.getCachePath();
  if (cache.empty()) return;
  if (Storage.exists(manualMarker(cache).c_str())) {
    // Skerb: a book keeps its hand-picked dictionary until that dictionary is deleted. The book cache lives on the
    // same card, so reaching this point means the card is mounted: a missing folder really was removed. Then the
    // book falls back to the Modern pick instead of showing no dictionary.
    const std::string chosen = readFile(cache + "/dictionary.bin");
    if (chosen.empty() || Storage.exists(chosen.c_str())) return;
    LOG_INF("DERA", "Book dictionary %s is gone; back to the default", chosen.c_str());
    Storage.remove(manualMarker(cache).c_str());
  }
  applyDefault(cache);
}

bool isManual(const std::string& cachePath) {
  return !cachePath.empty() && Storage.exists(manualMarker(cachePath).c_str());
}

void setBookChoice(const std::string& cachePath, const std::string& dictPath) {
  if (cachePath.empty()) return;
  if (!dictPath.empty()) {
    writeFile(cachePath + "/dictionary.bin", dictPath);
    writeFile(manualMarker(cachePath), "1");
    return;
  }
  Storage.remove(manualMarker(cachePath).c_str());
  Storage.remove((cachePath + "/dictionary.bin").c_str());
  applyDefault(cachePath);
}
}  // namespace DictionaryEraPick
