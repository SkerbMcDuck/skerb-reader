#pragma once
#include "activities/Activity.h"

class BootActivity final : public Activity {
 public:
  explicit BootActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
      : Activity("Boot", renderer, mappedInput) {}
  void onEnter() override;
  // Startup is done: wakes the relic on the boot picture. Does nothing over a custom boot image or a wake from sleep.
  static void powerUp(const GfxRenderer& renderer);
};
