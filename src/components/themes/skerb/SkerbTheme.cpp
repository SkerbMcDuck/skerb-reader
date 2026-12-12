#include "SkerbTheme.h"

#include <GfxRenderer.h>
#include <HalStorage.h>
#include <I18n.h>

#include <algorithm>
#include <cstdio>
#include <string>

#include "RecentBooksStore.h"
#include "components/TouchRegistry.h"
#include "components/UITheme.h"
#include "components/UiAppHelpers.h"
#include "fontIds.h"

namespace {
constexpr int kGap = 16;
constexpr int kShelfGap = 10;
constexpr int kShelfCount = 3;
constexpr int kProgressBarHeight = 10;
constexpr int kButtonHeight = 46;
constexpr int kTabHeight = 64;
constexpr int kGrabBarWidth = 64;
constexpr int kGrabBarHeight = 6;

// Draws a cover thumbnail into the box, or a placeholder when there is none yet. The thumbnail was generated at
// the big cover's height, so the small shelf covers are scaled down from the same file.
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

void drawLine(const GfxRenderer& renderer, int fontId, int x, int y, int width, const char* text,
              EpdFontFamily::Style style = EpdFontFamily::REGULAR) {
  const auto fitted = renderer.truncatedText(fontId, text, width, style);
  renderer.drawText(fontId, x, y, fitted.c_str(), true, style);
}

void drawCenteredLine(const GfxRenderer& renderer, int fontId, const Rect& rect, int y, const char* text, bool black,
                      EpdFontFamily::Style style = EpdFontFamily::REGULAR) {
  const auto fitted = renderer.truncatedText(fontId, text, rect.width, style);
  const int width = renderer.getTextWidth(fontId, fitted.c_str(), style);
  renderer.drawText(fontId, rect.x + (rect.width - width) / 2, y, fitted.c_str(), black, style);
}

// The pull tab along the bottom: tap it or swipe up to open the menu drawer.
void drawMenuTab(const GfxRenderer& renderer) {
  const int w = renderer.getScreenWidth();
  const int top = renderer.getScreenHeight() - kTabHeight;
  renderer.fillRect(0, top, w, kTabHeight, false);
  // A short grab bar is the only hint; the whole strip stays tappable.
  renderer.fillRoundedRect(w / 2 - kGrabBarWidth / 2, top + kTabHeight - 22, kGrabBarWidth, kGrabBarHeight,
                           kGrabBarHeight / 2, Color::Black);
  // Item 0 is the Home "Menu" control in the swipe-up Home interaction.
  TouchRegistry::getInstance().add(Rect{0, top, w, kTabHeight}, 0, TouchRegistry::Item);
}
}  // namespace

void SkerbTheme::drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                                     int selectorIndex, bool& coverRendered, bool& coverBufferStored,
                                     bool& /*bufferRestored*/, const std::function<bool()>& storeCoverBuffer,
                                     const BookReadingStats* /*stats*/, float progressPercent,
                                     const GlobalReadingStats* /*globalStats*/, const char* currentChapterTitle) const {
  if (recentBooks.empty()) {
    drawEmptyRecents(renderer, rect);
    drawMenuTab(renderer);
    return;
  }

  const RecentBook& book = recentBooks[0];
  const int side = SkerbMetrics::values.contentSidePadding;
  const Rect content{rect.x + side, rect.y + 8, rect.width - 2 * side, rect.height - 8};
  const int coverH = SkerbMetrics::values.homeCoverHeight;
  const int coverW = coverH * 2 / 3;

  const int shelfLabelY = content.y + coverH + 24;
  const int shelfY = shelfLabelY + renderer.getLineHeight(SKERB_TITLE_FONT_ID) + 6;
  const int shelfCount = std::min(kShelfCount, static_cast<int>(recentBooks.size()) - 1);
  const int tileW = (content.width - (kShelfCount - 1) * kShelfGap) / kShelfCount;
  const int tileH = tileW * 3 / 2;

  // Covers are the slow part (SD reads and bitmap decodes): draw them once and let Home restore the snapshot.
  if (!coverRendered) {
    drawCoverBox(renderer, book, content.x, content.y, coverW, coverH);
    for (int i = 0; i < shelfCount; ++i) {
      drawCoverBox(renderer, recentBooks[i + 1], content.x + i * (tileW + kShelfGap), shelfY, tileW, tileH);
    }
    coverBufferStored = storeCoverBuffer();
    coverRendered = coverBufferStored;
  }

  // Beside the big cover: title, author, chapter and progress, then Continue Reading at the cover's foot.
  const int infoX = content.x + coverW + kGap;
  const int infoW = content.x + content.width - infoX;
  const int titleFont = renderer.filenameFontId(UI_12_FONT_ID);
  const int detailFont = renderer.filenameFontId(UI_10_FONT_ID);
  const bool hasProgress = progressPercent >= 0.0f;
  const bool hasChapter = currentChapterTitle != nullptr && currentChapterTitle[0] != '\0';
  const int percent = hasProgress ? static_cast<int>(std::clamp(progressPercent, 0.0f, 100.0f) + 0.5f) : 0;

  const auto titleLines = renderer.wrappedText(titleFont, book.title.c_str(), infoW, 3, EpdFontFamily::BOLD);
  const int titleLineH = renderer.getLineHeight(titleFont);
  const int detailLineH = renderer.getLineHeight(detailFont);
  const int blockH =
      static_cast<int>(titleLines.size()) * titleLineH + 2 * detailLineH + 8 + kProgressBarHeight + 14 + kButtonHeight;
  int y = std::max(content.y, content.y + coverH - blockH);
  for (const auto& line : titleLines) {
    renderer.drawText(titleFont, infoX, y, line.c_str(), true, EpdFontFamily::BOLD);
    y += titleLineH;
  }
  drawLine(renderer, detailFont, infoX, y, infoW, book.author.c_str());
  y += detailLineH;
  char detail[160];
  if (hasChapter && hasProgress) {
    snprintf(detail, sizeof(detail), "%s \xC2\xB7 %d%%", currentChapterTitle, percent);
  } else if (hasChapter) {
    snprintf(detail, sizeof(detail), "%s", currentChapterTitle);
  } else if (hasProgress) {
    snprintf(detail, sizeof(detail), "%d%%", percent);
  } else {
    detail[0] = '\0';
  }
  drawLine(renderer, detailFont, infoX, y, infoW, detail);
  y += detailLineH + 8;
  renderer.drawRect(infoX, y, infoW, kProgressBarHeight, true);
  const int filled = (infoW - 4) * percent / 100;
  if (filled > 0) renderer.fillRect(infoX + 2, y + 2, filled, kProgressBarHeight - 4, true);
  y += kProgressBarHeight + 14;

  const Rect button{infoX, y, infoW, kButtonHeight};
  const bool selected = selectorIndex == 0;
  drawPixelButton(renderer, button.x, button.y, button.width, button.height, selected);
  const int buttonFont = UI_12_FONT_ID;
  drawCenteredLine(renderer, buttonFont, button, button.y + (button.height - renderer.getLineHeight(buttonFont)) / 2,
                   tr(STR_CONTINUE), !selected, EpdFontFamily::BOLD);
  TouchRegistry::getInstance().add(Rect{content.x, content.y, content.width, coverH}, 0, TouchRegistry::Cover);

  if (shelfCount > 0) {
    renderer.drawText(SKERB_TITLE_FONT_ID, content.x, shelfLabelY, tr(STR_RECENT_SHELF), true);
    for (int i = 0; i < shelfCount; ++i) {
      TouchRegistry::getInstance().add(Rect{content.x + i * (tileW + kShelfGap), shelfY, tileW, tileH}, i + 1,
                                       TouchRegistry::Cover);
    }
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
