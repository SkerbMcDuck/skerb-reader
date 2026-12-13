#include "HomeBackground.h"

#include <Bitmap.h>
#include <BmpToBmpConverter.h>
#include <GfxRenderer.h>
#include <HalStorage.h>
#include <Logging.h>

#include <cstdio>
#include <cstring>
#include <functional>
#include <string>

namespace HomeBackground {
namespace {
// Path of the screen-sized cached wallpaper, empty when there is no picture in the folder.
std::string cachedPath;

bool hasBmpExtension(const char* name) {
  const size_t len = std::strlen(name);
  return len > 4 && strcasecmp(name + len - 4, ".bmp") == 0;
}

// The first .bmp by name, so the choice is stable and "drop one picture in" just works.
bool findPicture(char* out, const size_t outSize, size_t& fileSize) {
  HalFile dir = Storage.open(kFolder);
  if (!dir || !dir.isDirectory()) {
    dir.close();
    return false;
  }
  char name[128];
  bool found = false;
  while (true) {
    HalFile entry = dir.openNextFile();
    if (!entry) {
      entry.close();
      break;
    }
    const bool directory = entry.isDirectory();
    const size_t nameLength = entry.getName(name, sizeof(name));
    const size_t size = entry.size();
    entry.close();
    if (directory || nameLength >= sizeof(name) - 1 || std::strncmp(name, "._", 2) == 0 || !hasBmpExtension(name))
      continue;
    if (!found || std::strcmp(name, out + std::strlen(kFolder) + 1) < 0) {
      std::snprintf(out, outSize, "%s/%s", kFolder, name);
      fileSize = size;
      found = true;
    }
  }
  dir.close();
  return found;
}
}  // namespace

void refresh(const GfxRenderer& renderer) {
  char source[160] = {};
  size_t sourceSize = 0;
  if (!findPicture(source, sizeof(source), sourceSize)) {
    cachedPath.clear();
    return;
  }
  // Rebuild when the picture, its size or the screen bounds change.
  const std::string key = std::string(source) + '|' + std::to_string(sourceSize) + '|' +
                          std::to_string(renderer.getScreenWidth()) + 'x' + std::to_string(renderer.getScreenHeight()) +
                          "|v1";
  const std::string path = "/.crosspoint/home_bg_" + std::to_string(std::hash<std::string>{}(key)) + ".bmp";
  if (path == cachedPath && Storage.exists(path.c_str())) return;
  if (!Storage.exists(path.c_str())) {
    HalFile in;
    if (!Storage.openFileForRead("HBG", source, in)) {
      LOG_ERR("HBG", "Cannot open home background %s", source);
      cachedPath.clear();
      return;
    }
    const std::string tmpPath = path + ".tmp";
    HalFile out;
    bool ok = Storage.openFileForWrite("HBG", tmpPath, out) &&
              BmpToBmpConverter::bmpFileToBmpStream(in, out, renderer.getScreenWidth(), renderer.getScreenHeight(),
                                                    true, imageToneProfile(false));
    in.close();
    if (out.isOpen()) ok = out.close() && ok;
    if (ok) ok = Storage.rename(tmpPath.c_str(), path.c_str());
    if (!ok) {
      LOG_ERR("HBG", "Failed to convert home background %s", source);
      Storage.remove(tmpPath.c_str());
      cachedPath.clear();
      return;
    }
    LOG_INF("HBG", "Converted home background %s", source);
  }
  cachedPath = path;
}

bool draw(const GfxRenderer& renderer) {
  if (cachedPath.empty()) return false;
  HalFile file;
  if (!Storage.openFileForRead("HBG", cachedPath, file)) {
    cachedPath.clear();
    return false;
  }
  Bitmap bitmap(file);
  const bool ok = bitmap.parseHeaders() == BmpReaderError::Ok &&
                  renderer.drawBitmap(bitmap, 0, 0, renderer.getScreenWidth(), renderer.getScreenHeight());
  file.close();
  if (!ok) LOG_ERR("HBG", "Failed to draw home background %s", cachedPath.c_str());
  return ok;
}
}  // namespace HomeBackground
