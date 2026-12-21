#include "SkerbTheme.h"

#include <FsHelpers.h>
#include <GfxRenderer.h>
#include <HalStorage.h>
#include <I18n.h>

#include <algorithm>
#include <cstdio>
#include <string>

#include "CrossPointSettings.h"
#include "RecentBooksStore.h"
#include "activities/home/RecentBookProgress.h"
#include "components/TouchRegistry.h"
#include "components/UITheme.h"
#include "components/UiAppHelpers.h"
#include "components/icons/SkerbieArt.h"
#include "components/themes/skerb/SkerbStyle.h"
#include "fontIds.h"

namespace {
constexpr int kIconRowHeight = SkerbTheme::kMenuTabHeight;
constexpr int kMarksGap = 10;  // between the cover and its quarter marks
constexpr int kMarksHeight = 6;
constexpr int kCoverSide = 16;  // margin left and right of the Home cover
std::string homeCoverThumb;     // screen-height thumbnail of the book on Home, set by Home before each draw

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
        const float scale =
            std::min({1.0f, static_cast<float>(w) / bitmap.getWidth(), static_cast<float>(h) / bitmap.getHeight()});
        const int imageWidth = std::max(1, static_cast<int>(bitmap.getWidth() * scale));
        const int imageHeight = std::max(1, static_cast<int>(bitmap.getHeight() * scale));
        hasCover =
            renderer.drawBitmap(bitmap, x + (w - imageWidth) / 2, y + (h - imageHeight) / 2, imageWidth, imageHeight);
      }
      file.close();
    }
  }
  if (!hasCover) {
    // One static Art 01 fallback cover, the largest that fits the box. The book file is never changed.
    const skerb_style::Icon& fallback =
        (w >= skerbie_art::Cover320.w && h >= skerbie_art::Cover320.h) ? skerbie_art::Cover320 : skerbie_art::Cover120;
    if (w >= fallback.w && h >= fallback.h) {
      SkerbStyle::drawIcon(renderer, fallback, x + (w - fallback.w) / 2, y + (h - fallback.h) / 2);
    } else {
      renderer.fillRect(x, y + h / 3, w, h * 2 / 3, true);
      if (w > 48) drawLucideIcon(renderer, icon_book_open_32, x + (w - 32) / 2, y + 12);
    }
  }
  renderer.drawRect(x, y, w, h, 1, true);
}

bool homeIconsShown = false;  // set by Home before each draw

// The tray along the bottom of Home: Books, Connections and Settings in Skerb's pixel icons. No words. Always
// shown while the books are showing. Tools has no icon on purpose (Skerb: it stays a secret, see HomeActivity).
void drawIconRow(const GfxRenderer& renderer) {
  if (!homeIconsShown) return;
  const int w = renderer.getScreenWidth();
  const int top = renderer.getScreenHeight() - kIconRowHeight;
  renderer.fillRect(0, top, w, kIconRowHeight, false);
  // Home is between books: Library, Get books and Settings. Reading tools live inside the book.
  renderer.fillRect(0, top, w, 2, true);
  const skerb_style::Icon* icons[] = {&skerbie_art::Books48, &skerbie_art::Connections48, &skerbie_art::Settings48};
  constexpr int ids[] = {SkerbTheme::kHomeIconLibrary, SkerbTheme::kHomeIconGetBooks, SkerbTheme::kHomeIconSettings};
  constexpr int kIcons = 3;
  auto& touch = TouchRegistry::getInstance();
  for (int i = 0; i < kIcons; ++i) {
    const int cellX = w * i / kIcons;
    const int cellW = w / kIcons;
    SkerbStyle::drawIcon(renderer, *icons[i], cellX + (cellW - icons[i]->w) / 2,
                         top + (kIconRowHeight - icons[i]->h) / 2);
    touch.add(Rect{cellX, top, cellW, kIconRowHeight}, ids[i], TouchRegistry::Item);
  }
}

}  // namespace

void SkerbTheme::setHomeCoverThumb(std::string path) { homeCoverThumb = std::move(path); }

void SkerbTheme::setHomeIconsShown(const bool shown) { homeIconsShown = shown; }

void SkerbTheme::drawProgressLine(const GfxRenderer& renderer, const int y, const float percent, int x, int width) {
  if (width <= 0) {
    x = kCoverSide;
    width = renderer.getScreenWidth() - 2 * kCoverSide;
  }
  // How far in, at a glance: the Skerb diamond progress line, with the number beside it.
  const int value =
      RecentBookProgress::hasPercent(percent) ? static_cast<int>(std::clamp(percent, 0.0f, 100.0f) + 0.5f) : 0;
  char label[8];
  snprintf(label, sizeof(label), "%d%%", value);
  constexpr int kLabelGap = 10;
  const int labelW = renderer.getTextWidth(UI_10_FONT_ID, label, EpdFontFamily::BOLD);
  const int barW = std::max(1, width - labelW - kLabelGap);
  SkerbStyle::drawProgress(renderer, x, y, barW, value);
  const int textH = renderer.getTextHeight(UI_10_FONT_ID);
  renderer.drawText(UI_10_FONT_ID, x + barW + kLabelGap, y + SkerbStyle::kProgressHeight / 2 - textH / 2, label, true,
                    EpdFontFamily::BOLD);
}

void SkerbTheme::drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                                     int /*selectorIndex*/, bool& coverRendered, bool& coverBufferStored,
                                     bool& /*bufferRestored*/, const std::function<bool()>& storeCoverBuffer,
                                     const BookReadingStats* /*stats*/, float /*progressPercent*/,
                                     const GlobalReadingStats* /*globalStats*/, const char* currentChapterTitle) const {
  if (recentBooks.empty()) {
    // Home with no book: the full-screen sigil is already behind the header (HomeActivity draws it first).
    drawIconRow(renderer);
    return;
  }

  // One book: the whole cover, scaled to fit, with four riveted corners, and only the diamond progress line under
  // it (Skerb: no title, author or chapter on Home). The cover opens the book.
  const RecentBook& book = recentBooks[0];
  constexpr int kCornerRoom = 6;  // SkerbStyle::drawCoverCorners reaches 5 px outside the cover
  const int labelH = renderer.getLineHeight(UI_10_FONT_ID);
  const bool showProgress = SETTINGS.skerbHomeShowProgress != 0;
  const bool showInfo = SETTINGS.skerbHomeShowInfo != 0;
  const int progressH =
      (showProgress ? std::max(SkerbStyle::kProgressHeight, labelH) : 0) + (showInfo ? labelH + kMarksGap : 0);
  const int boxX = rect.x + kCoverSide;
  const int boxW = rect.width - 2 * kCoverSide;
  const int boxY = rect.y + kCornerRoom + 8;
  const int boxH = renderer.getScreenHeight() - kIconRowHeight - kMarksGap - progressH - kCornerRoom - 8 - boxY;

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
            renderer.drawRect(x, y, w, h, 1, true);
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
    // Edge circuits (Dec 21 spec): quiet Conduit traces in the side margins only, never behind the cover.
    SkerbStyle::drawConduitEdges(renderer, rect.y, renderer.getScreenHeight() - kIconRowHeight, kCoverSide - 4);
    int lineY = coverBottom + kCornerRoom + kMarksGap;
    if (showInfo) {
      // Title and author on one line, only when Skerb turns it on (Settings > Display > Home title and author).
      std::string info = book.title.empty() ? book.path.substr(book.path.find_last_of('/') + 1) : book.title;
      if (!book.author.empty()) info.append("  ·  ").append(book.author);
      const std::string visible = renderer.truncatedText(UI_10_FONT_ID, info.c_str(), boxW);
      renderer.drawText(UI_10_FONT_ID, boxX + (boxW - renderer.getTextWidth(UI_10_FONT_ID, visible.c_str())) / 2, lineY,
                        visible.c_str());
      lineY += labelH + kMarksGap;
    }
    const float progress = !showProgress                            ? -1.0f
                           : FsHelpers::hasEpubExtension(book.path) ? RecentBookProgress::loadCachedEpubPercent(book)
                                                                    : RecentBookProgress::loadPercent(book);
    if (showProgress && RecentBookProgress::hasPercent(progress)) drawProgressLine(renderer, lineY, progress);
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

void SkerbTheme::drawButtonMenu(GfxRenderer& renderer, const Rect rect, const int buttonCount, const int selectedIndex,
                                const std::function<const char*(int index)>& buttonLabel,
                                const std::function<UIIcon(int index)>& /*rowIcon*/) const {
  const auto& menuMetrics = UITheme::getInstance().getMetrics();
  constexpr int maxVisibleItems = 7;
  const int rowStep = menuMetrics.menuRowHeight + menuMetrics.menuSpacing;
  const int pageItems = std::clamp((rect.height + menuMetrics.menuSpacing) / rowStep, 1, maxVisibleItems);
  const int pageStartIndex = (std::max(0, selectedIndex) / pageItems) * pageItems;
  const int lineHeight = renderer.getLineHeight(UI_12_FONT_ID);
  for (int i = pageStartIndex; i < buttonCount && i < pageStartIndex + pageItems; ++i) {
    const int displayIndex = i - pageStartIndex;
    const Rect tile{rect.x + menuMetrics.contentSidePadding, rect.y + displayIndex * rowStep,
                    rect.width - menuMetrics.contentSidePadding * 2, menuMetrics.menuRowHeight};
    TouchRegistry::getInstance().add(buttonMenuTouchTarget(tile, rect, i == buttonCount - 1, menuMetrics.menuSpacing),
                                     i, TouchRegistry::Item);
    drawPixelButton(renderer, tile.x, tile.y, tile.width, tile.height, false);
    // The chosen row (button navigation) gets a second, inner outline instead of a heavy black fill.
    if (i == selectedIndex) renderer.drawRect(tile.x + 4, tile.y + 4, tile.width - 8, tile.height - 8, 1, true);
    const char* label = buttonLabel != nullptr ? buttonLabel(i) : "";
    if (!label) label = "";
    renderer.drawText(UI_12_FONT_ID, tile.x + 20, tile.y + (tile.height - lineHeight) / 2, label, true);
  }
}

void SkerbTheme::drawTabBar(const GfxRenderer& renderer, const Rect rect, const std::vector<TabInfo>& tabs,
                            const bool selected) const {
  // Must match LyraTheme::drawTabBar / tabIndexFromPoint spacing (8 px padding each side of a label).
  constexpr int kPad = 8;
  int currentX = rect.x + SkerbMetrics::values.contentSidePadding;
  const int textY = rect.y + (rect.height - renderer.getLineHeight(UI_10_FONT_ID)) / 2;
  for (size_t i = 0; i < tabs.size(); ++i) {
    const auto& tab = tabs[i];
    const int textWidth = renderer.getTextWidth(UI_10_FONT_ID, tab.label, EpdFontFamily::REGULAR);
    TouchRegistry::getInstance().add(
        Rect{currentX, rect.y, textWidth + SkerbMetrics::values.tabSpacing + 2 * kPad, rect.height},
        static_cast<int>(i), TouchRegistry::Tab);
    const auto style = tab.selected ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR;
    const int drawnWidth = renderer.getTextWidth(UI_10_FONT_ID, tab.label, style);
    renderer.drawText(UI_10_FONT_ID, currentX + kPad, textY, tab.label, true, style);
    if (tab.selected) {
      // Thicker when the tab row itself has button focus, so it still reads as selected.
      renderer.fillRect(currentX + kPad, rect.y + rect.height - 5, drawnWidth, selected ? 3 : 2, true);
    }
    currentX += textWidth + SkerbMetrics::values.tabSpacing + 2 * kPad;
  }
  SkerbStyle::drawDivider(renderer, rect.x, rect.y + rect.height - 1, rect.width);
}
