#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "activities/Activity.h"
#include "components/themes/BaseTheme.h"

class Epub;

// Skerb Reader's own swipe panels, drawn in the 1-bit pixel-corner look over whatever is on screen:
//  - ReaderCockpitActivity: the Home key panel (book, Home, Books), or with displayOnly the pull-down light tray.
//  - JumpActivity: Seek. Chapters, a scrubber to any point in the book, one bookmark and the way back after a jump.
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
  BackToPage,  // retrace one jump
  Notes,       // drawerValue = Notes TOC index, drawerPage / 100 = Book number to open at (0 = start)
  BookInfo,    // the book's title, author, chapter and progress
  Updates,     // Home: check for updates over Wi-Fi
  LockHome,    // Home: lock it behind the sigil
  GoToMark,    // Seek: open the page with the bookmark
};

struct CockpitInfo {
  bool inBook = false;
  bool atHome = false;
  bool library = false;
  bool displayOnly = false;
  float percent = -1.0f;
  int pagesLeftInChapter = -1;
  bool canRotate = false;  // pull-down tray over an open book: Rotate turns the book
};

// What Seek knows about the way back and the bookmark.
struct SeekInfo {
  std::string returnTo;  // where one tap on Return goes; empty without a jump to retrace
  std::string mark;      // where the bookmark is; empty when none is placed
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
    kSearch,
    kSort,
    kBook,
    kUpdates,
    kLock,
    kBookInfo,
    kFlame,
    kRotate,
    kRadios
  };
  void renderTray();
  int railValue(const Rect& rail, int y) const;
  // The last levels between off and full (1..99), kept apart for light and warmth and saved with the settings.
  int lightMid = 0;
  int warmMid = 0;
  void stepLight(int id, int step);
  int heldLightButton = 0;
  unsigned long lightHoldStart = 0;
  unsigned long lastLightRepeat = 0;
  bool repeatedLight = false;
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
  enum class MarkAction { Place, Remove };
  // Carries out a bookmark change and returns what Seek shows afterwards.
  using MarkHandler = std::function<SeekInfo(MarkAction)>;

  JumpActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::shared_ptr<Epub> epub, int currentTocIndex,
               float currentPercent, SeekInfo seek, MarkHandler onMark);
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool isReaderActivity() const override { return true; }
  bool allowFrontlightPanelGesture() const override { return false; }

 private:
  enum Id : int { kClose = 1, kGo, kNotes, kReturn, kMark, kMoveMark, kRemoveMark, kRowBase = 100 };
  int drawHeader();
  void changeMark(MarkAction action);
  std::shared_ptr<Epub> epub;
  SeekInfo seek;
  MarkHandler onMark;
  bool markMenuOpen = false;  // Move here / Remove, under a placed bookmark
  bool returnHeld = false;    // the Return key was held; its release is not a tap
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

// Book Info: the book's title, author, current chapter, how far in and its own description. Read only; any tap or Back
// closes it.
class BookInfoActivity final : public Activity {
 public:
  BookInfoActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::string title, std::string author,
                   std::string chapter, std::string description, float percent, int pagesLeftInChapter)
      : Activity("BookInfo", renderer, mappedInput),
        title(std::move(title)),
        author(std::move(author)),
        chapter(std::move(chapter)),
        description(std::move(description)),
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
  std::string description;
  float percent;
  int pagesLeftInChapter;
};
