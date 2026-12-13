#include "BigCoverThumb.h"

#include <Epub.h>
#include <FsHelpers.h>
#include <GfxRenderer.h>
#include <HalStorage.h>
#include <Logging.h>

#include "CrossPointSettings.h"

std::string ensureBigCoverThumb(const GfxRenderer& renderer, const std::string& bookPath) {
  if (!FsHelpers::hasEpubExtension(bookPath)) return {};
  Epub epub(bookPath, "/.crosspoint");
  const int height = renderer.getScreenHeight();
  std::string path = epub.getThumbBmpPath(0, height);
  if (Storage.exists(path.c_str())) return path;
  bool made = false;
  if (Epub::hasCache(bookPath, "/.crosspoint")) {
    made = epub.load(false, true, Epub::XLocationLoadMode::Skip) && epub.hasCoverImage() &&
           epub.generateThumbBmp(0, height, &renderer, SETTINGS.getReaderFontId());
  } else {
    made = epub.generateThumbBmpFromSource(0, height, &renderer, SETTINGS.getReaderFontId());
  }
  if (!made || !Storage.exists(path.c_str())) {
    LOG_ERR("COVER", "No cover thumbnail for %s", bookPath.c_str());
    return {};
  }
  return path;
}
