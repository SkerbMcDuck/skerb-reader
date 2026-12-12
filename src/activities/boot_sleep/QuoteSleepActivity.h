#pragma once

#include <cstdint>
#include <string>

#include "activities/Activity.h"

// Skerb Reader: turns a saved clipping into a quote sleep screen. Draws a random psychedelic 1-bit background
// with the quote, title and author on a plain white card and a small SKERB badge, saves it as a BMP into the
// sleep folder, and shows it. Confirm rolls a new background (same file); Back is done.
class QuoteSleepActivity final : public Activity {
 public:
  QuoteSleepActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::string quote, std::string title,
                     std::string author);

  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

  // Draws the full quote screen into the framebuffer in the current (portrait) orientation.
  static void drawQuoteScreen(const GfxRenderer& renderer, const std::string& quote, const std::string& title,
                              const std::string& author, uint32_t seed);

 private:
  std::string quote;
  std::string title;
  std::string author;
  std::string path;  // Where the BMP goes; chosen once so a re-roll replaces it.
  uint32_t seed = 0;
  bool needsSave = true;
  bool saved = false;
};
