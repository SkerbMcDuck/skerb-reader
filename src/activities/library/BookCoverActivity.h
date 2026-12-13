#pragma once

#include <string>

#include "RecentBooksStore.h"
#include "activities/Activity.h"

// Skerb Reader: the page between the Library and the book. Just the cover, full screen, with quarter marks for how
// far in you are. A left swipe, a tap or Confirm reads from where you left off; Back or a right swipe returns; a
// hold opens the book's menu (Reset Progress, Pin, Remove from Home).
class BookCoverActivity final : public Activity {
 public:
  // returnToLibrary: Back from the book goes to the Library (opened from there) instead of Home.
  BookCoverActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, RecentBook book,
                    bool returnToLibrary = true);

  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  static constexpr unsigned long kHoldMs = 500;

  void prepareCover();
  void drawCover() const;
  void open();
  void showMenu();

  RecentBook book;
  bool returnToLibrary = true;
  std::string thumbPath;  // Screen-height cover thumbnail; empty when the book has no usable cover.
  float progressPercent = -1.0f;
  bool hasProgress = false;
  bool holdHandled = false;
};
