#pragma once

#include <string>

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
  v.tabBarAppearance = ThemeTabBarAppearance::Underline;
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
  // Height of the icon row along the bottom of Home (Library, Settings, Reading Stats).
  static constexpr int kMenuTabHeight = 72;
  // Touch ids of the Home icons, in order.
  static constexpr int kHomeIconLibrary = 10;
  static constexpr int kHomeIconSettings = 11;
  static constexpr int kHomeIconGetBooks = 12;
  static constexpr int kHomeIconTools = 13;

  // The screen-height cover thumbnail of the book Home shows; empty draws the small thumbnail instead.
  static void setHomeCoverThumb(std::string path);
  // Whether Home draws its icon row this frame (shown after a Home key press).
  static void setHomeIconsShown(bool shown);
  // Four segments across: one filled per quarter of the book read (25, 50, 75, 100%). Full width when width is 0.
  static void drawProgressLine(const GfxRenderer& renderer, int y, float percent, int x = 0, int width = 0);

  // Skerb buttons: square with stepped "pixel" corners. Filled is black with white text; otherwise a 2px outline.
  static void drawPixelButton(const GfxRenderer& renderer, int x, int y, int width, int height, bool filled);

 public:
  void drawRecentBookCover(GfxRenderer& renderer, Rect rect, const std::vector<RecentBook>& recentBooks,
                           int selectorIndex, bool& coverRendered, bool& coverBufferStored, bool& bufferRestored,
                           const std::function<bool()>& storeCoverBuffer, const BookReadingStats* stats = nullptr,
                           float progressPercent = -1.0f, const GlobalReadingStats* globalStats = nullptr,
                           const char* currentChapterTitle = nullptr) const override;
  // Settings tabs, Skerb Style: plain labels, the active one bold with a fine underline. Same geometry and touch
  // targets as Lyra so tab hit-testing is unchanged.
  void drawTabBar(const GfxRenderer& renderer, Rect rect, const std::vector<TabInfo>& tabs,
                  bool selected) const override;
  // Menus (the Home menu and other button lists) in the Skerb look: pixel-corner rows, plain text, no icons.
  void drawButtonMenu(GfxRenderer& renderer, Rect rect, int buttonCount, int selectedIndex,
                      const std::function<const char*(int index)>& buttonLabel,
                      const std::function<UIIcon(int index)>& rowIcon) const override;
};
