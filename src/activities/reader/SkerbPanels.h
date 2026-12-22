#pragma once

#include <memory>
#include <string>
#include <vector>

#include "activities/Activity.h"
#include "components/themes/BaseTheme.h"

class Epub;

// Skerb Reader's own swipe panels, drawn in the 1-bit pixel-corner look over whatever is on screen:
//  - ReaderCockpitActivity: swipe DOWN or hold Home in an EPUB. Light, status, progress, Jump and Clips.
//  - JumpActivity: the book's chapters plus a scrubber to any point in the book.
// They return a MenuResult whose action is one of SkerbPanelAction; the reader carries the action out.

enum class SkerbPanelAction : int {
  None = 0,
  Jump = 1,
  Chapter = 3,
  Percent = 4,
  Marks = 5,
  Dictionary = 7,
  Rotate,
  Search,
  Sort,
  BookSettings,
  BackToPage,  // return to the page saved before the first jump, then forget it
  Notes,       // drawerValue = Notes TOC index, drawerPage / 100 = Book number to open at (0 = start)
  BookInfo,    // the book's title, author, chapter and progress
  Updates,     // Home: check for updates over Wi-Fi
  LockHome,    // Home: lock it behind the sigil
};

struct CockpitInfo {
  bool inBook = false;
  bool atHome = false;
  bool library = false;
  bool displayOnly = false;
  float percent = -1.0f;
  int pagesLeftInChapter = -1;
  bool canReturnToPage = false;  // a jump saved a page to go back to
  bool canRotate = false;        // pull-down tray over an open book: Rotate turns the book
};

namespace SkerbPanels {
struct Button {
  Rect rect;
  int id;
};
}  // namespace SkerbPanels

class ReaderCockpitActivity final : public Activity {
 public:
  ReaderCockpitActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, CockpitInfo info);
  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool allowFrontlightPanelGesture() const override { return false; }

  void dismissFromHomeKey() { close(); }

 private:
  enum Id : int {
    kBrightnessDown = 1,
    kBrightnessUp,
    kWarmthDown,
    kWarmthUp,
    kJump,
    kClips,
    kFrontlight,
    kDarkMode,
    kHome,
    kLibrary,
    kSettings,
    kTransfer,
    kDictionary,
    kWarmToggle,
    kSearch,
    kSort,
    kBook,
    kUpdates,
    kLock,
    kBackToPage,
    kBookInfo,
    kSun,
    kFlame,
    kRotate,
    kRadios
  };
  void renderTray();
  int railValue(const Rect& rail, int y) const;
  uint8_t beforeMaxBrightness = 0;  // sun: max, then back to this
  uint8_t beforeMaxWarmth = 0;      // flame: max, then back to this
  void stepLight(int id, int step);
  int heldLightButton = 0;
  unsigned long lightHoldStart = 0;
  unsigned long lastLightRepeat = 0;
  bool repeatedLight = false;
  uint8_t savedBrightness = 0;
  void close(SkerbPanelAction action = SkerbPanelAction::None);
  void setBrightness(int value);
  void setWarmth(int value);
  CockpitInfo info;
  std::vector<SkerbPanels::Button> buttons;
  Rect lightBar{};
  Rect warmBar{};
  bool warmthSupported = false;  // the light can change color
  int panelTop = 0;
  int panelBottom = 0;
  bool settingsChanged = false;
};

class JumpActivity final : public Activity {
 public:
  JumpActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::shared_ptr<Epub> epub, int currentTocIndex,
               float currentPercent, bool canReturnToPage = false);
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool isReaderActivity() const override { return true; }
  bool allowFrontlightPanelGesture() const override { return false; }

 private:
  enum Id : int { kClose = 1, kGo, kNotes, kBack, kRowBase = 100 };
  std::shared_ptr<Epub> epub;
  bool canReturnToPage = false;  // Seek offers "Back to page" while a jump saved one
  int currentTocIndex;
  int notesTocIndex = -1;  // the book's own Notes chapter, when it has one
  int bookNumber = 0;      // "Book 4" -> 4, so Notes can open at that Book's notes
  float targetPercent;
  int topIndex = 0;
  int visibleRows = 1;
  int tocCount = 0;
  Rect scrubber{};
  std::vector<SkerbPanels::Button> buttons;
};

// Book Info: the book's title, author, current chapter and how far in. Read only; any tap or Back closes it.
class BookInfoActivity final : public Activity {
 public:
  BookInfoActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::string title, std::string author,
                   std::string chapter, float percent, int pagesLeftInChapter)
      : Activity("BookInfo", renderer, mappedInput),
        title(std::move(title)),
        author(std::move(author)),
        chapter(std::move(chapter)),
        percent(percent),
        pagesLeftInChapter(pagesLeftInChapter) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool isReaderActivity() const override { return true; }
  bool allowFrontlightPanelGesture() const override { return false; }

 private:
  std::string title;
  std::string author;
  std::string chapter;
  float percent;
  int pagesLeftInChapter;
};
