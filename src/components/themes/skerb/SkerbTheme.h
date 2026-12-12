#pragma once

#include "components/themes/lyra/LyraTheme.h"

class GfxRenderer;

// Skerb Reader Home: the current book's cover large and centered, then its title, chapter and progress, then a
// Continue Reading button. Everything else (lists, menus, settings) keeps the Lyra look.
namespace SkerbMetrics {
constexpr ThemeMetrics values = [] {
  ThemeMetrics v = LyraMetrics::values;
  v.homeCoverHeight = 300;
  v.homeCoverTileHeight = 446;
  v.homeMenuTopOffset = 14;
  return v;
}();
}  // namespace SkerbMetrics

class SkerbTheme : public LyraTheme {
 public:
  void drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                           int selectorIndex, bool& coverRendered, bool& coverBufferStored, bool& bufferRestored,
                           const std::function<bool()>& storeCoverBuffer, const BookReadingStats* stats = nullptr,
                           float progressPercent = -1.0f, const GlobalReadingStats* globalStats = nullptr,
                           const char* currentChapterTitle = nullptr) const override;
};
