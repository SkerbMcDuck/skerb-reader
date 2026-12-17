#pragma once

#include <cstdint>

#include "activities/Activity.h"

// Skerb Reader: a one-tap A to Z grid for the Library. Picking a letter writes its lowercase codepoint (0 for '#',
// the numbers group) to *choice and finishes; Back finishes without touching it.
class LetterJumpActivity final : public Activity {
 public:
  LetterJumpActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, uint32_t* choice);

  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

  static constexpr int CELL_COUNT = 27;  // '#' then A to Z.

 private:
  void pick(int cell);
  bool cellRect(int cell, int& x, int& y, int& w, int& h) const;

  uint32_t* choice;
  int selected = 1;  // 'A'
  int gridTop = 0;
};
