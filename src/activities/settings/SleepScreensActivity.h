#pragma once

#include <string>
#include <vector>

#include "activities/Activity.h"
#include "activities/boot_sleep/SleepQueue.h"
#include "components/OptionPopup.h"

// Skerb Reader: one page to manage sleep images on the device. Shows every image in the sleep folder as a
// thumbnail, with Random / In order, Shuffle and Add. Confirm turns the selected image on or off (off images move to
// the folder's "off" subfolder and stay there). Hold Confirm, or tap a thumbnail, for Move and Delete.
class SleepScreensActivity final : public Activity {
 public:
  SleepScreensActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);

  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  static constexpr int COLUMNS = 3;
  static constexpr int ROWS = 2;
  static constexpr int PAGE_SIZE = COLUMNS * ROWS;

  struct Layout {
    int top = 0;
    int controlsY = 0;
    int controlsH = 0;
    int randomX = 0, randomW = 0;
    int orderX = 0, orderW = 0;
    int shuffleX = 0, shuffleW = 0;
    int addX = 0, addW = 0;
    int gridY = 0;
    int thumbW = 0;
    int thumbH = 0;
    int gap = 0;
    int sideX = 0;
    int barY = 0;
  };

  void reload();
  void persist();
  void markSleepImagesInUse();
  void toggleSelected();
  void moveSelected(int delta);
  void confirmDeleteSelected();
  void openActions();
  void setMode(SleepQueue::Mode mode);
  void shuffleQueue();
  void openAdd();
  void select(int index);
  Layout computeLayout() const;
  void drawThumb(int index, int x, int y, int w, int h) const;

  std::string folder;
  std::vector<SleepQueue::Entry> entries;
  SleepQueue::Mode mode = SleepQueue::Mode::Random;
  int selected = 0;
  bool confirmHoldHandled = false;
  OptionPopup actionPopup;
};
