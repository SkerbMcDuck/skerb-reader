#include "SeekBookmark.h"

#include <HalStorage.h>
#include <Logging.h>
#include <OwnedFileSwap.h>

#include <cstring>

namespace SeekBookmark {
namespace {
constexpr uint8_t kVersion = 1;
constexpr size_t kSize = 9;

std::string markPath(const std::string& cachePath) { return cachePath + "/seek_mark.bin"; }
}  // namespace

std::optional<Mark> load(const std::string& cachePath, const int spineCount) {
  const std::string path = markPath(cachePath);
  if (!OwnedFileSwap::recover(path) || !Storage.exists(path.c_str())) return std::nullopt;
  uint8_t data[kSize];
  FsFile file;
  if (!Storage.openFileForRead("SEEK", path, file)) return std::nullopt;
  const bool complete = file.size() == kSize && file.read(data, kSize) == static_cast<int>(kSize);
  file.close();
  Mark mark;
  if (complete) {
    mark.spineIndex = static_cast<uint16_t>(data[1] | (data[2] << 8));
    mark.paragraphIndex = static_cast<uint16_t>(data[3] | (data[4] << 8));
    memcpy(&mark.progress, data + 5, sizeof(mark.progress));
  }
  if (!complete || data[0] != kVersion || mark.spineIndex >= spineCount || !(mark.progress >= 0.0f) ||
      mark.progress > 1.0f) {
    LOG_ERR("SEEK", "Ignoring unreadable bookmark: %s", path.c_str());
    return std::nullopt;
  }
  return mark;
}

bool save(const std::string& cachePath, const Mark& mark) {
  uint8_t data[kSize] = {kVersion, static_cast<uint8_t>(mark.spineIndex & 0xff),
                         static_cast<uint8_t>(mark.spineIndex >> 8), static_cast<uint8_t>(mark.paragraphIndex & 0xff),
                         static_cast<uint8_t>(mark.paragraphIndex >> 8)};
  memcpy(data + 5, &mark.progress, sizeof(mark.progress));
  return OwnedFileSwap::save("SEEK", markPath(cachePath), data, sizeof(data));
}

bool remove(const std::string& cachePath) {
  const std::string path = markPath(cachePath);
  bool ok = true;
  for (const std::string& file : {path + ".bak", path}) {
    if (Storage.exists(file.c_str()) && !Storage.remove(file.c_str())) ok = false;
  }
  if (!ok) LOG_ERR("SEEK", "Could not remove %s", path.c_str());
  return ok;
}
}  // namespace SeekBookmark
