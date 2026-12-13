#include "DictionaryEraPick.h"

#include <Epub.h>
#include <HalStorage.h>
#include <Logging.h>

#include <algorithm>
#include <cstdlib>
#include <numeric>
#include <string>

#include "DictionaryRegistry.h"

namespace DictionaryEraPick {
namespace {
constexpr int kModernAfterYears = 30;

// The last 4-digit year (1500-2100) in a dictionary folder name, or 0.
int folderYear(const std::string& name) {
  int found = 0;
  for (size_t i = 0; i + 4 <= name.size(); ++i) {
    bool digits = true;
    for (size_t k = i; k < i + 4; ++k) digits = digits && name[k] >= '0' && name[k] <= '9';
    if (!digits || (i > 0 && name[i - 1] >= '0' && name[i - 1] <= '9') ||
        (i + 4 < name.size() && name[i + 4] >= '0' && name[i + 4] <= '9'))
      continue;
    const int year = std::atoi(name.substr(i, 4).c_str());
    if (year >= 1500 && year <= 2100) found = year;
  }
  return found;
}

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

// Points <cache>/dictionary.bin at the era dictionary for `year`, or removes it so the global dictionary is used.
void applyYear(const std::string& cache, const int year) {
  if (dictionaryRegistry.getEntries().empty()) dictionaryRegistry.discover();
  const auto& entries = dictionaryRegistry.getEntries();
  const int lastEra =
      std::accumulate(entries.begin(), entries.end(), 0,
                      [](const int latest, const DictionaryEntry& e) { return std::max(latest, folderYear(e.name)); });
  if (lastEra == 0) return;  // no era dictionaries installed: nothing to pick

  const DictionaryEntry* best = nullptr;
  if (year > 0 && year <= lastEra + kModernAfterYears) {
    int bestGap = 0;
    for (const auto& entry : entries) {
      const int era = folderYear(entry.name);
      if (era == 0) continue;
      const int gap = std::abs(era - year);
      if (!best || gap < bestGap) {
        best = &entry;
        bestGap = gap;
      }
    }
  }
  const std::string bookDict = cache + "/dictionary.bin";
  const std::string wanted = best ? best->basePath : std::string{};
  if (readFile(bookDict) == wanted && (best || !Storage.exists(bookDict.c_str()))) return;
  if (best) {
    writeFile(bookDict, wanted);
  } else {
    Storage.remove(bookDict.c_str());
  }
  LOG_INF("DERA", "Book from %d uses %s", year, best ? best->name.c_str() : "the global dictionary");
}

std::string manualMarker(const std::string& cache) { return cache + "/dictionary.manual"; }
std::string yearFile(const std::string& cache) { return cache + "/dictionary.era"; }
}  // namespace

void apply(Epub& epub) {
  const std::string& cache = epub.getCachePath();
  if (cache.empty() || Storage.exists(manualMarker(cache).c_str())) return;
  // Read the year fresh each open (OPF metadata only): resaving a book with a corrected year keeps its cache folder.
  const int year = epub.loadPublishYear();
  const std::string yearText = std::to_string(year);
  if (readFile(yearFile(cache)) != yearText) writeFile(yearFile(cache), yearText);
  applyYear(cache, year);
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
  const std::string yearText = readFile(yearFile(cachePath));
  applyYear(cachePath, yearText.empty() ? 0 : std::atoi(yearText.c_str()));
}
}  // namespace DictionaryEraPick
