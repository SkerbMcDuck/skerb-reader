#include "BigCoverThumb.h"

#include <Epub.h>
#include <FsHelpers.h>
#include <GfxRenderer.h>
#include <HalStorage.h>
#include <Logging.h>

#include "CrossPointSettings.h"

namespace {
// Marker files in a book's cache folder saying its big cover is whole (not cropped): the PC tool's (v1/v2) or
// the reader's own. Big covers made before this without a marker were cropped and are remade once.
constexpr const char* kWholeCoverMarkers[] = {"pc_cover_fit_v1", "pc_cover_fit_v2", "cover_whole_v1"};
constexpr const char* kReaderWholeMarker = "cover_whole_v1";

bool hasMarker(const std::string& cacheDir, const char* name) {
  const std::string path = cacheDir + "/" + name;
  return Storage.exists(path.c_str());
}
}  // namespace

std::string ensureBigCoverThumb(const GfxRenderer& renderer, const std::string& bookPath) {
  if (!FsHelpers::hasEpubExtension(bookPath)) return {};
  Epub epub(bookPath, "/.crosspoint");
  const int height = renderer.getScreenHeight();
  std::string path = epub.getThumbBmpPath(0, height);
  const std::string& cacheDir = epub.getCachePath();
  bool whole = false;
  for (const char* marker : kWholeCoverMarkers) whole = whole || hasMarker(cacheDir, marker);
  if (Storage.exists(path.c_str())) {
    if (whole) return path;
    Storage.remove(path.c_str());  // Made by an older build that cropped the top and bottom off; remake it whole.
  }
  bool made = false;
  if (Epub::hasCache(bookPath, "/.crosspoint")) {
    made = epub.load(false, true, Epub::XLocationLoadMode::Skip) && epub.hasCoverImage() &&
           epub.generateWholeThumbBmp(0, height, &renderer, SETTINGS.getReaderFontId());
  } else {
    made = epub.generateWholeThumbBmpFromSource(0, height, &renderer, SETTINGS.getReaderFontId());
  }
  if (!made || !Storage.exists(path.c_str())) {
    LOG_ERR("COVER", "No cover thumbnail for %s", bookPath.c_str());
    return {};
  }
  FsFile marker;
  if (Storage.openFileForWrite("COVER", cacheDir + "/" + kReaderWholeMarker, marker)) {
    marker.close();
  } else {
    LOG_ERR("COVER", "Cannot write whole-cover marker for %s", bookPath.c_str());
  }
  return path;
}

bool dropOldLibraryThumb(const std::string& bookPath, const std::string& thumbPath) {
  if (!FsHelpers::hasEpubExtension(bookPath) || thumbPath.empty()) return false;
  const Epub epub(bookPath, "/.crosspoint");
  // Library tiles made by older builds and tools were cut, shrunk or dithered differently from book to book. Remake
  // every book's tile once with today's fill-the-tile picture; the marker stops it happening again.
  const std::string redone = epub.getCachePath() + "/library_fill_v2";
  if (Storage.exists(redone.c_str())) return false;
  if (Storage.exists(thumbPath.c_str())) Storage.remove(thumbPath.c_str());
  FsFile marker;
  if (Storage.openFileForWrite("COVER", redone, marker)) {
    marker.close();
  } else {
    LOG_ERR("COVER", "Cannot write library-fill marker for %s", bookPath.c_str());
  }
  return true;
}
