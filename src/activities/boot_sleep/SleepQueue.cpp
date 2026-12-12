#include "SleepQueue.h"

#include <Arduino.h>
#include <FsHelpers.h>
#include <HalStorage.h>
#include <Logging.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>

#include "CrossPointState.h"
#include "ImageFolderIndex.h"

namespace SleepQueue {
namespace {

constexpr char QUEUE_FILE[] = "/.queue";
constexpr char QUEUE_TMP_FILE[] = "/.queue.tmp";
constexpr char OFF_DIR[] = "/off";
constexpr size_t MAX_LINE = 260;
constexpr size_t COPY_CHUNK = 512;

bool readLine(HalFile& file, std::string& line) {
  line.clear();
  bool any = false;
  while (file.available() > 0) {
    const int c = file.read();
    if (c < 0) break;
    any = true;
    if (c == '\n') return true;
    if (c != '\r' && line.size() < MAX_LINE) line.push_back(static_cast<char>(c));
  }
  return any;
}

struct QueueFile {
  Mode mode = Mode::Random;
  uint32_t pos = 0;
  std::vector<std::string> order;
};

bool readQueue(const std::string& folder, QueueFile& queue) {
  const std::string path = folder + QUEUE_FILE;
  if (!Storage.exists(path.c_str())) return true;
  HalFile file;
  if (!Storage.openFileForRead("SLPQ", path, file)) {
    LOG_ERR("SLPQ", "Cannot open %s", path.c_str());
    return false;
  }
  queue.order.reserve(64);
  std::string line;
  while (readLine(file, line)) {
    if (line.empty()) continue;
    if (line.rfind("mode=", 0) == 0) {
      queue.mode = line == "mode=order" ? Mode::InOrder : Mode::Random;
    } else if (line.rfind("pos=", 0) == 0) {
      queue.pos = static_cast<uint32_t>(std::strtoul(line.c_str() + 4, nullptr, 10));
    } else if (queue.order.size() < MAX_ENTRIES) {
      queue.order.push_back(line);
    }
  }
  file.close();
  return true;
}

bool writeQueue(const std::string& folder, const QueueFile& queue) {
  const std::string tmp = folder + QUEUE_TMP_FILE;
  const std::string path = folder + QUEUE_FILE;
  HalFile file;
  if (!Storage.openFileForWrite("SLPQ", tmp, file)) {
    LOG_ERR("SLPQ", "Cannot write %s", tmp.c_str());
    return false;
  }
  char header[48];
  const int headerLen = snprintf(header, sizeof(header), "mode=%s\npos=%u\n",
                                 queue.mode == Mode::InOrder ? "order" : "random", static_cast<unsigned>(queue.pos));
  bool ok = file.write(reinterpret_cast<const uint8_t*>(header), headerLen) == static_cast<size_t>(headerLen);
  for (const auto& name : queue.order) {
    if (!ok) break;
    ok = file.write(reinterpret_cast<const uint8_t*>(name.data()), name.size()) == name.size() &&
         file.write(reinterpret_cast<const uint8_t*>("\n"), 1) == 1;
  }
  if (!file.close()) ok = false;
  if (!ok) {
    LOG_ERR("SLPQ", "Writing sleep queue failed");
    Storage.remove(tmp.c_str());
    return false;
  }
  if (Storage.exists(path.c_str()) && !Storage.remove(path.c_str())) {
    LOG_ERR("SLPQ", "Cannot replace %s", path.c_str());
    return false;
  }
  if (!Storage.rename(tmp.c_str(), path.c_str())) {
    LOG_ERR("SLPQ", "Cannot publish %s", path.c_str());
    return false;
  }
  return true;
}

// Image file names directly inside `dir`, unsorted.
void listImages(const std::string& dir, std::vector<std::string>& names) {
  FsFile handle = Storage.open(dir.c_str());
  if (!handle || !handle.isDirectory()) {
    if (handle) handle.close();
    return;
  }
  char name[MAX_LINE];
  for (auto file = handle.openNextFile(); file && names.size() < MAX_ENTRIES; file = handle.openNextFile()) {
    if (!file.isDirectory()) {
      file.getName(name, sizeof(name));
      if (isImageName(name)) names.emplace_back(name);
    }
    file.close();
  }
  handle.close();
}

std::string joinPath(const std::string& dir, const std::string& name) {
  std::string path = dir;
  if (path.empty() || path.back() != '/') path.push_back('/');
  path += name;
  return path;
}

}  // namespace

bool isImageName(const std::string& name) {
  return !name.empty() && name.front() != '.' && (FsHelpers::hasBmpExtension(name) || FsHelpers::hasPngExtension(name));
}

std::string offFolder(const std::string& folder) { return folder + OFF_DIR; }

bool resolveFolder(std::string& folder) {
  folder.clear();
  if (!APP_STATE.preferredSleepFolderPath.empty() && Storage.exists(APP_STATE.preferredSleepFolderPath.c_str())) {
    folder = APP_STATE.preferredSleepFolderPath;
    return true;
  }
  char resolved[16];
  if (FsHelpers::resolveRootDirectoryIgnoreCase("/.sleep", resolved, sizeof(resolved)) && Storage.exists(resolved)) {
    folder = resolved;
    return true;
  }
  if (FsHelpers::resolveRootDirectoryIgnoreCase("/sleep", resolved, sizeof(resolved)) && Storage.exists(resolved)) {
    folder = resolved;
    return true;
  }
  if (!Storage.mkdir("/sleep")) {
    LOG_ERR("SLPQ", "Cannot create /sleep");
    return false;
  }
  folder = "/sleep";
  return true;
}

bool load(const std::string& folder, std::vector<Entry>& entries, Mode& mode) {
  entries.clear();
  QueueFile queue;
  readQueue(folder, queue);
  mode = queue.mode;

  std::vector<std::string> onNames;
  std::vector<std::string> offNames;
  onNames.reserve(64);
  offNames.reserve(16);
  listImages(folder, onNames);
  listImages(offFolder(folder), offNames);
  std::sort(onNames.begin(), onNames.end());
  std::sort(offNames.begin(), offNames.end());

  entries.reserve(onNames.size() + offNames.size());
  // Saved order first, for images that are still there.
  for (const auto& name : queue.order) {
    const auto it = std::find(onNames.begin(), onNames.end(), name);
    if (it == onNames.end()) continue;
    entries.push_back({*it, true});
    it->clear();
  }
  // New images (copied in from a computer, screenshots, quotes) join the end of the queue.
  for (auto& name : onNames) {
    if (!name.empty()) entries.push_back({std::move(name), true});
  }
  for (auto& name : offNames) {
    if (entries.size() >= MAX_ENTRIES) break;
    entries.push_back({std::move(name), false});
  }
  return true;
}

bool save(const std::string& folder, const std::vector<Entry>& entries, const Mode mode) {
  QueueFile previous;
  readQueue(folder, previous);
  QueueFile queue;
  queue.mode = mode;
  queue.order.reserve(entries.size());
  for (const auto& entry : entries) {
    if (entry.on) queue.order.push_back(entry.name);
  }
  queue.pos = previous.pos < queue.order.size() ? previous.pos : 0;
  return writeQueue(folder, queue);
}

bool setOn(const std::string& folder, Entry& entry, const bool on) {
  if (entry.on == on) return true;
  const std::string off = offFolder(folder);
  if (!on && !Storage.exists(off.c_str()) && !Storage.mkdir(off.c_str())) {
    LOG_ERR("SLPQ", "Cannot create %s", off.c_str());
    return false;
  }
  const std::string from = joinPath(entry.on ? folder : off, entry.name);
  const std::string to = joinPath(on ? folder : off, entry.name);
  if (Storage.exists(to.c_str())) {
    LOG_ERR("SLPQ", "%s already exists", to.c_str());
    return false;
  }
  if (!Storage.rename(from.c_str(), to.c_str())) {
    LOG_ERR("SLPQ", "Cannot move %s to %s", from.c_str(), to.c_str());
    return false;
  }
  entry.on = on;
  ImageFolderIndex::invalidateForPath(from.c_str());
  ImageFolderIndex::invalidateForPath(to.c_str());
  return true;
}

bool remove(const std::string& folder, const Entry& entry) {
  const std::string path = joinPath(entry.on ? folder : offFolder(folder), entry.name);
  if (!Storage.remove(path.c_str())) {
    LOG_ERR("SLPQ", "Cannot delete %s", path.c_str());
    return false;
  }
  if (APP_STATE.favoriteSleepImagePath == path) {
    APP_STATE.favoriteSleepImagePath.clear();
    APP_STATE.saveToFile();
  }
  ImageFolderIndex::invalidateForPath(path.c_str());
  return true;
}

bool addCopy(const std::string& sourcePath, std::string& addedName) {
  std::string folder;
  if (!resolveFolder(folder)) return false;
  const size_t slash = sourcePath.find_last_of('/');
  const std::string base = slash == std::string::npos ? sourcePath : sourcePath.substr(slash + 1);
  if (!isImageName(base)) {
    LOG_ERR("SLPQ", "Not a sleep image: %s", sourcePath.c_str());
    return false;
  }
  // "name.bmp", then "name-2.bmp", "name-3.bmp"... so nothing in the folder is overwritten.
  const size_t dot = base.find_last_of('.');
  const std::string stem = base.substr(0, dot);
  const std::string ext = base.substr(dot);
  addedName = base;
  for (int n = 2; Storage.exists(joinPath(folder, addedName).c_str()) ||
                  Storage.exists(joinPath(offFolder(folder), addedName).c_str());
       ++n) {
    if (n > 999) return false;
    addedName = stem + "-" + std::to_string(n) + ext;
  }
  const std::string target = joinPath(folder, addedName);

  HalFile in;
  HalFile out;
  if (!Storage.openFileForRead("SLPQ", sourcePath, in)) {
    LOG_ERR("SLPQ", "Cannot read %s", sourcePath.c_str());
    return false;
  }
  if (!Storage.openFileForWrite("SLPQ", target, out)) {
    in.close();
    LOG_ERR("SLPQ", "Cannot write %s", target.c_str());
    return false;
  }
  // Fixed stack chunk: copying never allocates, whatever the image size.
  uint8_t chunk[COPY_CHUNK];
  bool ok = true;
  while (ok && in.available() > 0) {
    const int got = in.read(chunk, sizeof(chunk));
    if (got <= 0) break;
    ok = out.write(chunk, static_cast<size_t>(got)) == static_cast<size_t>(got);
  }
  in.close();
  if (!out.close()) ok = false;
  if (!ok) {
    LOG_ERR("SLPQ", "Copy to %s failed", target.c_str());
    Storage.remove(target.c_str());
    return false;
  }
  ImageFolderIndex::invalidateForPath(target.c_str());
  return true;
}

void shuffle(std::vector<Entry>& entries) {
  // On images are at the front; shuffle only that range (Fisher-Yates).
  size_t onCount = 0;
  while (onCount < entries.size() && entries[onCount].on) ++onCount;
  for (size_t i = onCount; i > 1; --i) {
    const size_t j = static_cast<size_t>(random(static_cast<long>(i)));
    std::swap(entries[i - 1], entries[j]);
  }
}

bool nextInOrder(const bool allowPng, std::string& path) {
  std::string folder;
  if (!resolveFolder(folder)) return false;
  QueueFile queue;
  if (!readQueue(folder, queue) || queue.mode != Mode::InOrder) return false;

  // load() folds in images added since the queue was last saved, so they take their turn too.
  std::vector<Entry> entries;
  Mode mode = Mode::InOrder;
  load(folder, entries, mode);
  QueueFile updated;
  updated.mode = Mode::InOrder;
  updated.order.reserve(entries.size());
  std::vector<uint16_t> usable;
  usable.reserve(entries.size());
  for (const auto& entry : entries) {
    if (!entry.on) continue;
    // PNGs only draw in Page Overlay mode; they keep their place in the order but are skipped here.
    if (allowPng || FsHelpers::hasBmpExtension(entry.name))
      usable.push_back(static_cast<uint16_t>(updated.order.size()));
    updated.order.push_back(entry.name);
  }
  if (usable.empty()) return false;

  const uint32_t step = queue.pos % usable.size();
  path = joinPath(folder, updated.order[usable[step]]);
  updated.pos = (step + 1) % usable.size();
  writeQueue(folder, updated);
  return true;
}

}  // namespace SleepQueue
