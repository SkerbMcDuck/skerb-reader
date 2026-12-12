#pragma once

#include "components/themes/lyra/LyraTheme.h"

class GfxRenderer;

// Skerb Reader Home: the current book's cover large and centered, then its title, chapter and progress, then a
// Continue Reading button. Everything else (lists, menus, settings) keeps the Lyra look.
namespace SkerbMetrics {
constexpr ThemeMetrics values = [] {
  ThemeMetrics v = LyraMetrics::values;
  v.homeCoverHeight = 280;
  v.homeCoverTileHeight = 424;
  v.homeMenuTopOffset = 10;
  // Shorter rows so Library, Sleep Screens, Reading Stats, File Transfer and Settings fit on one page.
  v.menuRowHeight = 48;
  v.menuSpacing = 4;
  return v;
}();
}  // namespace SkerbMetrics

class SkerbTheme : public LyraTheme {
 public:
  // Skerb buttons: square with stepped "pixel" corners. Filled is black with white text; otherwise a 2px outline.
  static void drawPixelButton(const GfxRenderer& renderer, int x, int y, int width, int height, bool filled);

 public:
  void drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                           int selectorIndex, bool& coverRendered, bool& coverBufferStored, bool& bufferRestored,
                           const std::function<bool()>& storeCoverBuffer, const BookReadingStats* stats = nullptr,
                           float progressPercent = -1.0f, const GlobalReadingStats* globalStats = nullptr,
                           const char* currentChapterTitle = nullptr) const override;
};
