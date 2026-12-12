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
constexpr int kCoverTopGap = 8;
constexpr int kTextGap = 10;
constexpr int kProgressBarWidth = 240;
constexpr int kProgressBarHeight = 10;
constexpr int kButtonHeight = 46;

// Draws the cached cover thumbnail centered at `coverY`. Returns the drawn width so the frame matches the art.
int drawCenteredCover(GfxRenderer& renderer, const Rect& rect, int coverY, const RecentBook& book) {
  const int coverHeight = SkerbMetrics::values.homeCoverHeight;
  int coverWidth = coverHeight * 2 / 3;
  bool hasCover = false;

  if (!book.coverBmpPath.empty()) {
    const std::string thumbPath = UITheme::getCoverThumbPath(book.coverBmpPath, coverHeight);
    HalFile file;
    if (Storage.openFileForRead("HOME", thumbPath, file)) {
      Bitmap bitmap(file);
      if (bitmap.parseHeaders() == BmpReaderError::Ok) {
        coverWidth = std::min(static_cast<int>(bitmap.getWidth()), rect.width);
        const int coverX = rect.x + (rect.width - coverWidth) / 2;
        renderer.drawBitmap(bitmap, coverX, coverY, coverWidth, coverHeight);
        hasCover = true;
      }
      file.close();
    }
  }

  const int coverX = rect.x + (rect.width - coverWidth) / 2;
  if (!hasCover) {
    // No thumbnail yet: a solid block with the book icon keeps the layout stable until art is generated.
    renderer.fillRect(coverX, coverY + coverHeight / 3, coverWidth, coverHeight * 2 / 3, true);
    drawLucideIcon(renderer, icon_book_open_32, coverX + 24, coverY + 24);
  }
  renderer.drawRect(coverX, coverY, coverWidth, coverHeight, true);
  return coverWidth;
}

void drawCenteredLine(const GfxRenderer& renderer, int fontId, const Rect& rect, int y, const char* text, bool black,
                      EpdFontFamily::Style style = EpdFontFamily::REGULAR) {
  const auto fitted = renderer.truncatedText(fontId, text, rect.width, style);
  const int width = renderer.getTextWidth(fontId, fitted.c_str(), style);
  renderer.drawText(fontId, rect.x + (rect.width - width) / 2, y, fitted.c_str(), black, style);
}
}  // namespace

void SkerbTheme::drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                                     int selectorIndex, bool& coverRendered, bool& coverBufferStored,
                                     bool& /*bufferRestored*/, const std::function<bool()>& storeCoverBuffer,
                                     const BookReadingStats* /*stats*/, float progressPercent,
                                     const GlobalReadingStats* /*globalStats*/,
                                     const char* currentChapterTitle) const {
  if (recentBooks.empty()) {
    drawEmptyRecents(renderer, rect);
    return;
  }

  const RecentBook& book = recentBooks[0];
  const Rect content{rect.x + SkerbMetrics::values.contentSidePadding, rect.y,
                     rect.width - 2 * SkerbMetrics::values.contentSidePadding, rect.height};
  const int coverY = rect.y + kCoverTopGap;
  const int coverHeight = SkerbMetrics::values.homeCoverHeight;

  // The cover is the slow part (an SD read and bitmap decode), so draw it once and let Home restore the snapshot.
  if (!coverRendered) {
    drawCenteredCover(renderer, content, coverY, book);
    coverBufferStored = storeCoverBuffer();
    coverRendered = coverBufferStored;
  }

  int y = coverY + coverHeight + kTextGap;
  const int titleFont = renderer.filenameFontId(UI_12_FONT_ID);
  drawCenteredLine(renderer, titleFont, content, y, book.title.c_str(), true, EpdFontFamily::BOLD);
  y += renderer.getLineHeight(titleFont);

  // "Chapter title · 42%" when both are known, otherwise whichever exists.
  char detail[160];
  const bool hasProgress = progressPercent >= 0.0f;
  const bool hasChapter = currentChapterTitle != nullptr && currentChapterTitle[0] != '\0';
  const int percent = hasProgress ? static_cast<int>(std::clamp(progressPercent, 0.0f, 100.0f) + 0.5f) : 0;
  if (hasChapter && hasProgress) {
    snprintf(detail, sizeof(detail), "%s · %d%%", currentChapterTitle, percent);
  } else if (hasChapter) {
    snprintf(detail, sizeof(detail), "%s", currentChapterTitle);
  } else if (hasProgress) {
    snprintf(detail, sizeof(detail), "%d%%", percent);
  } else {
    snprintf(detail, sizeof(detail), "%s", book.author.c_str());
  }
  const int detailFont = renderer.filenameFontId(UI_10_FONT_ID);
  drawCenteredLine(renderer, detailFont, content, y, detail, true);
  y += renderer.getLineHeight(detailFont) + 6;

  if (hasProgress) {
    const int barWidth = std::min(kProgressBarWidth, content.width);
    const int barX = content.x + (content.width - barWidth) / 2;
    renderer.drawRect(barX, y, barWidth, kProgressBarHeight, true);
    const int filled = (barWidth - 4) * percent / 100;
    if (filled > 0) renderer.fillRect(barX + 2, y + 2, filled, kProgressBarHeight - 4, true);
  }
  y += kProgressBarHeight + kTextGap;

  // Continue Reading button. Black when it is the selected Home item, which it is on startup.
  const Rect button{content.x, std::min(y, rect.y + rect.height - kButtonHeight), content.width, kButtonHeight};
  const bool selected = selectorIndex == 0;
  if (selected) {
    drawPixelButton(renderer, button.x, button.y, button.width, button.height, true);
  } else {
    drawPixelButton(renderer, button.x, button.y, button.width, button.height, false);
  }
  const int buttonFont = UI_12_FONT_ID;
  const int textY = button.y + (button.height - renderer.getLineHeight(buttonFont)) / 2;
  drawCenteredLine(renderer, buttonFont, button, textY, tr(STR_CONTINUE_READING), !selected, EpdFontFamily::BOLD);

  // The whole block (cover through button) opens the book.
  TouchRegistry::getInstance().add(Rect{content.x, rect.y, content.width, button.y + button.height - rect.y}, 0,
                                   TouchRegistry::Cover);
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
