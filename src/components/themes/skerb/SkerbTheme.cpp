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
#include "fontIds.h"

namespace {
constexpr int kShelfColumns = 3;
constexpr int kShelfRows = 3;
constexpr int kShelfBarGap = 6;
constexpr int kShelfBarHeight = 4;
constexpr int kTabHeight = SkerbTheme::kMenuTabHeight;
constexpr int kGrabBarWidth = 64;
constexpr int kGrabBarHeight = 6;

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

// The pull tab along the bottom: tap it or swipe up to open the menu drawer.
void drawMenuTab(const GfxRenderer& renderer) {
  const int w = renderer.getScreenWidth();
  const int top = renderer.getScreenHeight() - kTabHeight;
  renderer.fillRect(0, top, w, kTabHeight, false);
  // A short grab bar is the only hint; the whole strip stays tappable.
  renderer.fillRoundedRect(w / 2 - kGrabBarWidth / 2, top + kTabHeight - 16, kGrabBarWidth, kGrabBarHeight,
                           kGrabBarHeight / 2, Color::Black);
  // Item 0 is the Home "Menu" control in the swipe-up Home interaction.
  TouchRegistry::getInstance().add(Rect{0, top, w, kTabHeight}, 0, TouchRegistry::Item);
}
}  // namespace

void SkerbTheme::drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                                     int /*selectorIndex*/, bool& coverRendered, bool& coverBufferStored,
                                     bool& /*bufferRestored*/, const std::function<bool()>& storeCoverBuffer,
                                     const BookReadingStats* /*stats*/, float /*progressPercent*/,
                                     const GlobalReadingStats* /*globalStats*/,
                                     const char* /*currentChapterTitle*/) const {
  if (recentBooks.empty()) {
    drawEmptyRecents(renderer, rect);
    drawMenuTab(renderer);
    return;
  }

  // A wall of covers, kShelfColumns across and kShelfRows down; Home passes one page of books at a time.
  constexpr int side = 12;  // narrow edges so three covers fill the width
  const int coverH = SkerbMetrics::values.homeCoverHeight;
  const int coverW = coverH * 2 / 3;
  const int rowH = coverH + kShelfBarGap + kShelfBarHeight;
  const int innerW = rect.width - 2 * side;
  const int colGap = std::max(0, (innerW - kShelfColumns * coverW) / (kShelfColumns - 1));
  const int left = rect.x + side + (innerW - kShelfColumns * coverW - (kShelfColumns - 1) * colGap) / 2;
  const int availH = renderer.getScreenHeight() - kTabHeight - rect.y;
  const int rowGap = std::clamp((availH - kShelfRows * rowH) / kShelfRows, 6, 28);
  const int top = rect.y + rowGap / 2;
  const int count = std::min(static_cast<int>(recentBooks.size()), kShelfColumns * kShelfRows);

  // Covers and progress lines are the slow part (SD reads and bitmap decodes): draw them once per page and let
  // Home restore the snapshot.
  if (!coverRendered) {
    for (int i = 0; i < count; ++i) {
      const int x = left + (i % kShelfColumns) * (coverW + colGap);
      const int y = top + (i / kShelfColumns) * (rowH + rowGap);
      const RecentBook& book = recentBooks[i];
      // A white card under each book keeps covers and progress lines solid over a Home background picture
      // (bitmaps only paint their dark pixels).
      renderer.fillRect(x - 3, y - 3, coverW + 6, rowH + 6, false);
      drawCoverBox(renderer, book, x, y, coverW, coverH);
      const float progress = FsHelpers::hasEpubExtension(book.path) ? RecentBookProgress::loadCachedEpubPercent(book)
                                                                    : RecentBookProgress::loadPercent(book);
      if (RecentBookProgress::hasPercent(progress)) {
        const int barY = y + coverH + kShelfBarGap;
        const int filled = static_cast<int>(static_cast<float>(coverW) * std::clamp(progress, 0.0f, 100.0f) / 100.0f);
        renderer.fillRect(x, barY + kShelfBarHeight / 2, coverW, 1, true);
        if (filled > 0) renderer.fillRect(x, barY, filled, kShelfBarHeight, true);
      }
    }
    coverBufferStored = storeCoverBuffer();
    coverRendered = coverBufferStored;
  }

  auto& touch = TouchRegistry::getInstance();
  for (int i = 0; i < count; ++i) {
    const int x = left + (i % kShelfColumns) * (coverW + colGap);
    const int y = top + (i / kShelfColumns) * (rowH + rowGap);
    touch.add(Rect{x, y, coverW, rowH}, i, TouchRegistry::Cover);
  }
  drawMenuTab(renderer);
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
