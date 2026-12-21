#include "DictionaryEraPick.h"

#include <Epub.h>
#include <HalStorage.h>
#include <Logging.h>

// Dictionary names are resolved against the installed catalog.
#include <algorithm>
#include <string>

#include "Dictionary.h"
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

// Skerb (Dec 21): no matching by era or name per book. New books use the reader's default dictionary (Settings),
// which starts as the Modern dictionary the first time one is installed and no default is set yet.
void ensureInitialDefault() {
  if (!Dictionary::readDictPath(nullptr).empty()) return;
  if (dictionaryRegistry.getEntries().empty()) dictionaryRegistry.discover();
  const auto& entries = dictionaryRegistry.getEntries();
  const auto modern = std::find_if(entries.begin(), entries.end(), [](const DictionaryEntry& entry) {
    std::string name = entry.name;
    std::transform(name.begin(), name.end(), name.begin(),
                   [](char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; });
    return name.find("modern") != std::string::npos;
  });
  if (modern == entries.end()) return;
  LOG_INF("DERA", "Default dictionary set to %s", modern->basePath.c_str());
  Dictionary::saveGlobalDictPath(modern->basePath.c_str());
}

std::string manualMarker(const std::string& cache) { return cache + "/dictionary.manual"; }
std::string unassignedMarker(const std::string& cache) { return cache + "/dictionary.unassigned"; }
}  // namespace

void apply(const Epub& epub) {
  const std::string& cache = epub.getCachePath();
  if (cache.empty()) return;
  ensureInitialDefault();
  const std::string file = cache + "/dictionary.bin";
  if (Storage.exists(manualMarker(cache).c_str())) {
    // A hand-picked dictionary stays until it is deleted. The book cache lives on the same card, so reaching this
    // point means the card is mounted: a missing folder really was removed. The book is then left unassigned (lookup
    // offers "Dictionary: Select") rather than quietly switched to another dictionary.
    const std::string chosen = readFile(file);
    if (chosen.empty() || Storage.exists(chosen.c_str())) return;
    LOG_INF("DERA", "Book dictionary %s is gone; book left unassigned", chosen.c_str());
    Storage.remove(manualMarker(cache).c_str());
    Storage.remove(file.c_str());
    writeFile(unassignedMarker(cache), "1");
    return;
  }
  // Older builds wrote an automatic per-book pick without the manual marker. Drop it so the default applies.
  if (Storage.exists(file.c_str())) Storage.remove(file.c_str());
}

bool isManual(const std::string& cachePath) {
  return !cachePath.empty() && Storage.exists(manualMarker(cachePath).c_str());
}

void setBookChoice(const std::string& cachePath, const std::string& dictPath) {
  if (cachePath.empty()) return;
  Storage.remove(unassignedMarker(cachePath).c_str());
  if (!dictPath.empty()) {
    writeFile(cachePath + "/dictionary.bin", dictPath);
    writeFile(manualMarker(cachePath), "1");
    return;
  }
  Storage.remove(manualMarker(cachePath).c_str());
  Storage.remove((cachePath + "/dictionary.bin").c_str());
}
}  // namespace DictionaryEraPick
