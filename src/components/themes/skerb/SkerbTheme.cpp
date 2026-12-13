#include "SkerbTheme.h"

#include <FsHelpers.h>
#include <GfxRenderer.h>
#include <HalStorage.h>
#include <I18n.h>

#include <algorithm>
#include <cstdio>
#include <string>

#include "RecentBooksStore.h"
#include "activities/home/RecentBookProgress.h"
#include "components/TouchRegistry.h"
#include "components/UITheme.h"
#include "components/UiAppHelpers.h"
#include "components/icons/readingStatsIcons.h"
#include "fontIds.h"

namespace {
constexpr int kIconRowHeight = SkerbTheme::kMenuTabHeight;
constexpr int kMarksGap = 10;      // between the cover and its quarter marks
constexpr int kMarksHeight = 6;
constexpr int kCoverSide = 16;     // margin left and right of the Home cover
std::string homeCoverThumb;        // screen-height thumbnail of the book on Home, set by Home before each draw

// Draws a cover thumbnail into the box, or a placeholder when there is none yet. The thumbnail is generated at
// the shelf cover height (homeCoverHeight), so it normally draws 1:1.
void drawCoverBox(GfxRenderer& renderer, const RecentBook& book, const int x, const int y, const int w, const int h) {
  bool hasCover = false;
  if (!book.coverBmpPath.empty()) {
    const std::string thumbPath = UITheme::getCoverThumbPath(book.coverBmpPath, SkerbMetrics::values.homeCoverHeight);
    HalFile file;
    if (Storage.openFileForRead("HOME", thumbPath, file)) {
      Bitmap bitmap(file);
      if (bitmap.parseHeaders() == BmpReaderError::Ok) {
        const float ratio = static_cast<float>(bitmap.getWidth()) / static_cast<float>(bitmap.getHeight());
        const float boxRatio = static_cast<float>(w) / static_cast<float>(h);
        const float cropX = ratio > boxRatio ? 1.0f - boxRatio / ratio : 0.0f;
        renderer.drawBitmap(bitmap, x, y, w, h, cropX);
        hasCover = true;
      }
      file.close();
    }
  }
  if (!hasCover) {
    renderer.fillRect(x, y + h / 3, w, h * 2 / 3, true);
    if (w > 48) drawLucideIcon(renderer, icon_book_open_32, x + (w - 32) / 2, y + 12);
  }
  renderer.drawRect(x, y, w, h, 2, true);
}

// The icon row along the bottom of Home: Library, Settings, Reading Stats. No words; swipe up still opens the menu.
void drawIconRow(const GfxRenderer& renderer) {
  const int w = renderer.getScreenWidth();
  const int top = renderer.getScreenHeight() - kIconRowHeight;
  renderer.fillRect(0, top, w, kIconRowHeight, false);
  const freeink::Icon* icons[] = {&icon_lyra_library_32, &icon_cog_32, &icon_reading_stats_32};
  auto& touch = TouchRegistry::getInstance();
  for (int i = 0; i < 3; ++i) {
    const int cellX = w * i / 3;
    const int cellW = w / 3;
    drawLucideIcon(renderer, *icons[i], cellX + (cellW - 32) / 2, top + (kIconRowHeight - 32) / 2);
    touch.add(Rect{cellX, top, cellW, kIconRowHeight}, SkerbTheme::kHomeIconLibrary + i, TouchRegistry::Item);
  }
}
}  // namespace

void SkerbTheme::setHomeCoverThumb(std::string path) { homeCoverThumb = std::move(path); }

void SkerbTheme::drawQuarterMarks(const GfxRenderer& renderer, const int y, const float percent, int x, int width) {
  if (width <= 0) {
    x = kCoverSide;
    width = renderer.getScreenWidth() - 2 * kCoverSide;
  }
  constexpr int kGap = 8;
  const int segment = (width - 3 * kGap) / 4;
  const int reached = RecentBookProgress::hasPercent(percent)
                          ? static_cast<int>(std::clamp(percent, 0.0f, 100.0f) / 25.0f + 0.001f)
                          : 0;
  for (int i = 0; i < 4; ++i) {
    const int sx = x + i * (segment + kGap);
    if (i < reached) {
      renderer.fillRect(sx, y, segment, kMarksHeight, true);
    } else {
      renderer.fillRect(sx, y + kMarksHeight / 2 - 1, segment, 2, true);
    }
  }
}

void SkerbTheme::drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                                     int /*selectorIndex*/, bool& coverRendered, bool& coverBufferStored,
                                     bool& /*bufferRestored*/, const std::function<bool()>& storeCoverBuffer,
                                     const BookReadingStats* /*stats*/, float /*progressPercent*/,
                                     const GlobalReadingStats* /*globalStats*/,
                                     const char* /*currentChapterTitle*/) const {
  if (recentBooks.empty()) {
    drawEmptyRecents(renderer, rect);
    drawIconRow(renderer);
    return;
  }

  // One book, big: Home passes the book on screen (the one being read first). The cover fills the space between
  // the battery line and the icon row, with quarter marks for how far in you are just under it.
  const RecentBook& book = recentBooks[0];
  const int boxX = rect.x + kCoverSide;
  const int boxW = rect.width - 2 * kCoverSide;
  const int boxY = rect.y;
  const int boxH = renderer.getScreenHeight() - kIconRowHeight - kMarksGap - kMarksHeight - 8 - boxY;

  // The cover is the slow part (an SD read and a bitmap decode): draw it once and let Home restore the snapshot.
  if (!coverRendered) {
    bool drawn = false;
    int coverBottom = boxY + boxH;
    if (!homeCoverThumb.empty()) {
      HalFile file;
      if (Storage.openFileForRead("HOME", homeCoverThumb, file)) {
        Bitmap bitmap(file);
        if (bitmap.parseHeaders() == BmpReaderError::Ok) {
          const float scale = std::min(1.0f, std::min(static_cast<float>(boxW) / bitmap.getWidth(),
                                                      static_cast<float>(boxH) / bitmap.getHeight()));
          const int w = static_cast<int>(bitmap.getWidth() * scale);
          const int h = static_cast<int>(bitmap.getHeight() * scale);
          const int x = boxX + (boxW - w) / 2;
          const int y = boxY + (boxH - h) / 2;
          drawn = renderer.drawBitmap(bitmap, x, y, w, h);
          if (drawn) {
            renderer.drawRect(x, y, w, h, 2, true);
            coverBottom = y + h;
          }
        }
        file.close();
      }
    }
    if (!drawn) {
      const int h = boxH;
      const int w = std::min(boxW, h * 2 / 3);
      drawCoverBox(renderer, book, boxX + (boxW - w) / 2, boxY, w, h);
    }
    const float progress = FsHelpers::hasEpubExtension(book.path) ? RecentBookProgress::loadCachedEpubPercent(book)
                                                                  : RecentBookProgress::loadPercent(book);
    if (RecentBookProgress::hasPercent(progress)) drawQuarterMarks(renderer, coverBottom + kMarksGap, progress);
    coverBufferStored = storeCoverBuffer();
    coverRendered = coverBufferStored;
  }

  TouchRegistry::getInstance().add(Rect{boxX, boxY, boxW, boxH}, 0, TouchRegistry::Cover);
  drawIconRow(renderer);
}

namespace {
// Fills a rectangle whose corners are cut in a two-step staircase of `step` pixels.
void fillSteppedRect(const GfxRenderer& renderer, const int x, const int y, const int w, const int h, const int step,
                     const bool black) {
  if (w <= 4 * step || h <= 4 * step) {
    renderer.fillRect(x, y, w, h, black);
    return;
  }
  renderer.fillRect(x + 2 * step, y, w - 4 * step, h, black);
  renderer.fillRect(x + step, y + step, w - 2 * step, h - 2 * step, black);
  renderer.fillRect(x, y + 2 * step, w, h - 4 * step, black);
}
}  // namespace

void SkerbTheme::drawPixelButton(const GfxRenderer& renderer, const int x, const int y, const int width,
                                 const int height, const bool filled) {
  constexpr int kStep = 4;
  constexpr int kBorder = 2;
  fillSteppedRect(renderer, x, y, width, height, kStep, true);
  if (!filled) {
    fillSteppedRect(renderer, x + kBorder, y + kBorder, width - 2 * kBorder, height - 2 * kBorder, kStep, false);
  }
}
