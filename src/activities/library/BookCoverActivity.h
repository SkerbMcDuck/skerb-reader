#pragma once

#include <string>

#include "RecentBooksStore.h"
#include "activities/Activity.h"

// Skerb Reader: the page between the Library list and the book. Shows the cover full screen with the title, how
// far in you are, and Continue / Start from first page. Back returns to the list; a left swipe reads.
class BookCoverActivity final : public Activity {
 public:
  BookCoverActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, RecentBook book);

  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  enum class Choice : uint8_t { Continue = 0, StartOver = 1 };

  void prepareCover();
  void drawCover() const;
  void open(Choice choice);
  int choiceCount() const { return hasProgress ? 2 : 1; }

  RecentBook book;
  std::string thumbPath;  // Screen-height cover thumbnail; empty when the book has no usable cover.
  float progressPercent = -1.0f;
  bool hasProgress = false;
  int selected = 0;
  // Button rects from the last render, for touch hit tests.
  int buttonY[2] = {0, 0};
  int buttonX = 0;
  int buttonW = 0;
  int buttonH = 0;
};
