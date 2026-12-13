#pragma once

#include <memory>
#include <string>
#include <vector>

#include "activities/Activity.h"
#include "components/themes/BaseTheme.h"

class Epub;

// Skerb Reader's own swipe panels, drawn in the 1-bit pixel-corner look over whatever is on screen:
//  - ReaderCockpitActivity: swipe DOWN. Light, how far in, dictionary, Jump, Switch to Tools, Sleep now, Wi-Fi and
//    battery. Outside a book it shows only the light, Tools, Sleep and status rows.
//  - MiniHomeActivity: swipe UP in a book. The current cover plus Home, Library and Settings.
//  - JumpActivity: the book's chapters plus a scrubber to any point in the book.
// They return a MenuResult whose action is one of SkerbPanelAction; the reader carries the action out.

enum class SkerbPanelAction : int {
  None = 0,
  Jump = 1,
  Dictionary = 2,
  Chapter = 3,
  Percent = 4,
  Marks = 5,
  Notes = 6
};

struct CockpitInfo {
  bool inBook = false;
  float percent = -1.0f;
  int pagesLeftInChapter = -1;
  std::string dictionaryName;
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

 private:
  enum Id : int { kLightBar = 1, kLightToggle, kDictionary, kJump, kTools, kSleep };
  void close(SkerbPanelAction action = SkerbPanelAction::None);
  void setBrightness(int value);
  void setWarmth(int value);
  CockpitInfo info;
  std::vector<SkerbPanels::Button> buttons;
  Rect lightBar{};
  Rect warmBar{};
  bool warmthSupported = false;  // the light can change color
  int panelBottom = 0;
  bool lightChanged = false;
};

class MiniHomeActivity final : public Activity {
 public:
  MiniHomeActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::string bookPath, std::string title);
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool allowFrontlightPanelGesture() const override { return false; }

 private:
  enum Id : int { kCover = 1, kHome, kLibrary, kSettings, kNotes };
  std::string bookPath;
  std::string title;
  std::string thumbPath;
  std::vector<SkerbPanels::Button> buttons;
  int panelTop = 0;
};

class JumpActivity final : public Activity {
 public:
  JumpActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::shared_ptr<Epub> epub, int currentTocIndex,
               float currentPercent);
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool isReaderActivity() const override { return true; }
  bool allowFrontlightPanelGesture() const override { return false; }

 private:
  enum Id : int { kClose = 1, kGo, kMarks, kRowBase = 100 };
  std::shared_ptr<Epub> epub;
  int currentTocIndex;
  float targetPercent;
  int topIndex = 0;
  int visibleRows = 1;
  int tocCount = 0;
  Rect scrubber{};
  std::vector<SkerbPanels::Button> buttons;
};
