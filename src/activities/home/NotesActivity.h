#pragma once

#include <string>
#include <vector>

#include "activities/Activity.h"
#include "components/themes/BaseTheme.h"

// Skerb Reader notepad. Plain .txt notes in /notes on the SD card, so they show up on the PC too.
// The list: New note, then each note (tap to read, hold to delete). A note: its text, a page at a time, with Add
// (type more with the on-screen keyboard; it is added to the end) and Done.
class NotesActivity final : public Activity {
 public:
  NotesActivity(GfxRenderer& renderer, MappedInputManager& mappedInput) : Activity("Notes", renderer, mappedInput) {}
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;
  bool allowFrontlightPanelGesture() const override { return false; }

 private:
  struct Button {
    Rect rect;
    int id;
  };
  enum Id : int { kDone = 1, kNew, kAdd, kPrev, kNext, kRowBase = 100 };

  void loadList();
  void openNote(const std::string& name);
  void closeNote();
  void layoutNote();
  void newNote();
  void addToNote();
  void deleteNote(const std::string& name);
  int hit(int x, int y) const;

  std::vector<std::string> names;  // note file names, newest first
  int listTop = 0;
  int listRows = 1;

  std::string openName;  // empty: showing the list
  std::string noteText;
  std::vector<std::string> lines;
  int linesPerPage = 1;
  int page = 0;

  std::vector<Button> buttons;
};
