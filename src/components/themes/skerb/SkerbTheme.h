#pragma once

#include "components/themes/lyra/LyraTheme.h"

class GfxRenderer;

// Skerb Reader Home: the current book's cover large with its title, chapter, progress and Continue beside it, a
// shelf of recent covers below, and a swipe-up menu tab along the bottom. Lists, menus and settings keep the Lyra
// look.
namespace SkerbMetrics {
constexpr ThemeMetrics values = [] {
  ThemeMetrics v = LyraMetrics::values;
  // Home cover wall: covers sized to fill the screen width, 3 across. Home and the Library share this thumbnail.
  v.homeCoverHeight = 216;
  v.homeTopPadding = 30;
  v.homeCoverTileHeight = 680;
  v.homeMenuTopOffset = 10;
  // Shorter rows so Library, Sleep Screens, Reading Stats, File Transfer and Settings fit on one page.
  v.menuRowHeight = 48;
  v.menuSpacing = 4;
  return v;
}();
}  // namespace SkerbMetrics

class SkerbTheme : public LyraTheme {
 public:
  // Height of the white pull-tab strip along the bottom of Home (grab bar and page dots).
  static constexpr int kMenuTabHeight = 44;

  // Skerb buttons: square with stepped "pixel" corners. Filled is black with white text; otherwise a 2px outline.
  static void drawPixelButton(const GfxRenderer& renderer, int x, int y, int width, int height, bool filled);

 public:
  void drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                           int selectorIndex, bool& coverRendered, bool& coverBufferStored, bool& bufferRestored,
                           const std::function<bool()>& storeCoverBuffer, const BookReadingStats* stats = nullptr,
                           float progressPercent = -1.0f, const GlobalReadingStats* globalStats = nullptr,
                           const char* currentChapterTitle = nullptr) const override;
};
