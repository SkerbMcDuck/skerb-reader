#include "QuoteSleepActivity.h"

#include <Arduino.h>
#include <GfxRenderer.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Logging.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>

#include "ImageFolderIndex.h"
#include "MappedInputManager.h"
#include "SleepQueue.h"
#include "components/UITheme.h"
#include "fontIds.h"
#include "images/SkerbEye40.h"
#include "util/ScreenshotUtil.h"

namespace {
constexpr int kCardMargin = 40;
constexpr int kCardPadding = 24;
constexpr int kCardBorder = 3;
constexpr int kMaxQuoteLines = 14;
constexpr int kEyeSize = 40;
constexpr float kPi = 3.14159265f;

// Small deterministic generator so one seed always gives the same picture (a re-roll is a new seed).
struct Rng {
  uint32_t state;
  uint32_t next() {
    state ^= state << 13;
    state ^= state >> 17;
    state ^= state << 5;
    return state;
  }
  float range(const float lo, const float hi) { return lo + (hi - lo) * static_cast<float>(next() % 10000) / 10000.0f; }
};

enum class Pattern : uint8_t { Ripples, LiquidStripes, Moire, Vortex, Melt, LensChecker, Count };

// One procedural op-art field. Each pattern returns black/white for a pixel; parameters come from the seed so
// every quote gets its own variation.
struct Field {
  Pattern pattern;
  float cx, cy, cx2, cy2;
  float period, amp, freq, twist, arms, lens;

  explicit Field(Rng& rng, const int w, const int h) {
    pattern = static_cast<Pattern>(rng.next() % static_cast<uint32_t>(Pattern::Count));
    cx = rng.range(0.2f, 0.8f) * w;
    cy = rng.range(0.15f, 0.85f) * h;
    cx2 = rng.range(0.2f, 0.8f) * w;
    cy2 = rng.range(0.15f, 0.85f) * h;
    period = rng.range(9.0f, 18.0f);
    amp = rng.range(12.0f, 40.0f);
    freq = rng.range(28.0f, 70.0f);
    twist = rng.range(30.0f, 80.0f);
    arms = static_cast<float>(4 + rng.next() % 9);
    lens = rng.range(0.6f, 1.6f);
  }

  bool black(const int x, const int y) const {
    const float fx = static_cast<float>(x);
    const float fy = static_cast<float>(y);
    switch (pattern) {
      case Pattern::Ripples: {
        const float d = std::sqrt((fx - cx) * (fx - cx) + (fy - cy) * (fy - cy));
        const float wobble = amp * 0.25f * std::sin(std::atan2(fy - cy, fx - cx) * arms);
        return (static_cast<int>((d + wobble) / period) & 1) != 0;
      }
      case Pattern::LiquidStripes: {
        const float v = fx + amp * std::sin(fy / freq) + amp * 0.5f * std::sin((fx + fy) / (freq * 1.7f));
        return (static_cast<int>(std::floor(v / period)) & 1) != 0;
      }
      case Pattern::Moire: {
        const float d1 = std::sqrt((fx - cx) * (fx - cx) + (fy - cy) * (fy - cy));
        const float d2 = std::sqrt((fx - cx2) * (fx - cx2) + (fy - cy2) * (fy - cy2));
        const bool a = (static_cast<int>(d1 / (period * 0.7f)) & 1) != 0;
        const bool b = (static_cast<int>(d2 / (period * 0.7f)) & 1) != 0;
        return a != b;
      }
      case Pattern::Vortex: {
        const float dx = fx - cx;
        const float dy = fy - cy;
        const float d = std::sqrt(dx * dx + dy * dy);
        const float angle = std::atan2(dy, dx) + d / twist;
        return (static_cast<int>(std::floor((angle + kPi) * arms / kPi)) & 1) != 0;
      }
      case Pattern::Melt: {
        const float v = std::sin(fx / freq) + std::sin(fy / (freq * 1.3f)) + std::sin((fx + fy) / (freq * 0.9f)) +
                        std::sin(std::sqrt((fx - cx) * (fx - cx) + (fy - cy) * (fy - cy)) / (freq * 0.6f));
        return (static_cast<int>(std::floor(v * 3.0f)) & 1) != 0;
      }
      case Pattern::LensChecker:
      case Pattern::Count:
      default: {
        const float dx = fx - cx;
        const float dy = fy - cy;
        const float d = std::sqrt(dx * dx + dy * dy);
        // Bulge: squares grow near the lens centre and shrink towards the edges.
        const float k = 1.0f / (1.0f + lens * std::exp(-d / (twist * 3.0f)));
        const int u = static_cast<int>(std::floor(dx * k / (period * 1.6f)));
        const int v = static_cast<int>(std::floor(dy * k / (period * 1.6f)));
        return ((u + v) & 1) != 0;
      }
    }
  }
};

void drawBackground(const GfxRenderer& renderer, Rng& rng) {
  const int w = renderer.getScreenWidth();
  const int h = renderer.getScreenHeight();
  const Field field(rng, w, h);
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      if (field.black(x, y)) renderer.drawPixel(x, y, true);
    }
  }
}

// White box with a black border: the plain card the text sits on.
void drawCard(const GfxRenderer& renderer, const int x, const int y, const int w, const int h) {
  renderer.fillRect(x, y, w, h, false);
  renderer.drawRect(x, y, w, h, kCardBorder, true);
}

bool pickPath(std::string& path) {
  std::string folder;
  if (!SleepQueue::resolveFolder(folder)) return false;
  char name[48];
  const unsigned long stamp = static_cast<unsigned long>(millis() % 1000000UL);
  for (unsigned int n = 0; n < 1000; ++n) {
    if (n == 0) {
      snprintf(name, sizeof(name), "/quote-%lu.bmp", stamp);
    } else {
      snprintf(name, sizeof(name), "/quote-%lu-%u.bmp", stamp, n);
    }
    path = folder + name;
    if (!Storage.exists(path.c_str())) return true;
  }
  return false;
}
}  // namespace

void QuoteSleepActivity::drawQuoteScreen(const GfxRenderer& renderer, const std::string& quote,
                                         const std::string& title, const std::string& author, const uint32_t seed) {
  Rng rng{seed ? seed : 0x5EEDu};
  renderer.clearScreen();
  drawBackground(renderer, rng);

  const int w = renderer.getScreenWidth();
  const int h = renderer.getScreenHeight();
  const int cardW = w - 2 * kCardMargin;
  const int textW = cardW - 2 * kCardPadding;

  // Long quotes drop to the smaller UI font before they get cut.
  int quoteFont = UI_12_FONT_ID;
  std::string decorated = "\xE2\x80\x9C" + quote + "\xE2\x80\x9D";
  auto lines = renderer.wrappedText(quoteFont, decorated.c_str(), textW, kMaxQuoteLines);
  if (lines.size() >= static_cast<size_t>(kMaxQuoteLines) - 2) {
    quoteFont = UI_10_FONT_ID;
    lines = renderer.wrappedText(quoteFont, decorated.c_str(), textW, kMaxQuoteLines + 4);
  }
  const int quoteLineH = renderer.getLineHeight(quoteFont) + 4;
  const int titleLineH = renderer.getLineHeight(UI_12_FONT_ID);
  const int authorLineH = renderer.getLineHeight(UI_10_FONT_ID);

  const std::string titleLine = title.empty() ? std::string() : "\xE2\x80\x94 " + title;
  const std::string titleText = renderer.truncatedText(UI_12_FONT_ID, titleLine.c_str(), textW, EpdFontFamily::BOLD);
  const std::string authorText = renderer.truncatedText(UI_10_FONT_ID, author.c_str(), textW);

  int cardH = 2 * kCardPadding + static_cast<int>(lines.size()) * quoteLineH;
  if (!titleText.empty()) cardH += 16 + titleLineH;
  if (!authorText.empty()) cardH += 4 + authorLineH;
  const int cardX = kCardMargin;
  const int cardY = std::max(kCardMargin, (h - cardH) / 2 - 20);
  drawCard(renderer, cardX, cardY, cardW, cardH);

  int y = cardY + kCardPadding;
  for (const auto& line : lines) {
    renderer.drawText(quoteFont, cardX + kCardPadding, y, line.c_str(), true);
    y += quoteLineH;
  }
  if (!titleText.empty()) {
    y += 16;
    renderer.drawText(UI_12_FONT_ID, cardX + kCardPadding, y, titleText.c_str(), true, EpdFontFamily::BOLD);
    y += titleLineH;
  }
  if (!authorText.empty()) {
    y += 4;
    renderer.drawText(UI_10_FONT_ID, cardX + kCardPadding, y, authorText.c_str(), true);
  }

  // Badge in the bottom-right corner: "SKERB" then the eyeball.
  const char* badge = "SKERB";
  const int badgeTextW = renderer.getTextWidth(SKERB_TITLE_FONT_ID, badge, EpdFontFamily::BOLD);
  const int badgePad = 8;
  const int badgeW = badgePad + badgeTextW + 6 + kEyeSize + badgePad;
  const int badgeH = kEyeSize + 2 * 6;
  const int badgeX = w - badgeW - 18;
  const int badgeY = h - badgeH - 18;
  renderer.fillRect(badgeX, badgeY, badgeW, badgeH, false);
  renderer.drawRect(badgeX, badgeY, badgeW, badgeH, 2, true);
  const int textY = badgeY + (badgeH - renderer.getLineHeight(SKERB_TITLE_FONT_ID)) / 2;
  renderer.drawText(SKERB_TITLE_FONT_ID, badgeX + badgePad, textY, badge, true, EpdFontFamily::BOLD);
  renderer.drawImage(SkerbEye40, badgeX + badgePad + badgeTextW + 6, badgeY + 6, kEyeSize, kEyeSize);
}

QuoteSleepActivity::QuoteSleepActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::string quote,
                                       std::string title, std::string author)
    : Activity("QuoteSleep", renderer, mappedInput),
      quote(std::move(quote)),
      title(std::move(title)),
      author(std::move(author)) {}

void QuoteSleepActivity::onEnter() {
  Activity::onEnter();
  seed = static_cast<uint32_t>(random(0x7FFFFFFFL)) ^ static_cast<uint32_t>(millis());
  needsSave = true;
  saved = false;
  if (!pickPath(path)) {
    LOG_ERR("QUOTE", "No sleep folder for quote screen");
    path.clear();
  }
  requestUpdate(true);
}

void QuoteSleepActivity::loop() {
  using Button = MappedInputManager::Button;
  if (mappedInput.wasReleased(Button::Back)) {
    finish();
    return;
  }
  if (mappedInput.wasReleased(Button::Confirm) || mappedInput.wasTapInRect(0, 0, renderer.getScreenWidth(),
                                                                           renderer.getScreenHeight() - 60)) {
    seed = seed * 1664525u + 1013904223u;
    needsSave = true;
    requestUpdate();
  }
}

void QuoteSleepActivity::render(RenderLock&&) {
  // Sleep images are portrait; draw and save in portrait whatever the reader was using.
  const auto savedOrientation = renderer.getOrientation();
  renderer.setOrientation(GfxRenderer::Orientation::Portrait);

  drawQuoteScreen(renderer, quote, title, author, seed);

  if (needsSave && !path.empty()) {
    // A new look replaces the picture saved a moment ago; publishing will not overwrite an existing file.
    if (saved) Storage.remove(path.c_str());
    saved = ScreenshotUtil::saveFramebufferAsBmp(path.c_str(), renderer.getFrameBuffer(), renderer.getDisplayWidth(),
                                                 renderer.getDisplayHeight());
    if (saved) {
      ImageFolderIndex::invalidateForPath(path.c_str());
      LOG_INF("QUOTE", "Saved quote sleep screen %s", path.c_str());
    } else {
      LOG_ERR("QUOTE", "Failed to save quote sleep screen %s", path.c_str());
    }
    needsSave = false;
  }

  // Status strip on top, drawn after saving so it never ends up in the image.
  const char* status = saved ? tr(STR_QUOTE_SAVED) : tr(STR_ERROR_GENERAL_FAILURE);
  const int stripH = renderer.getLineHeight(UI_10_FONT_ID) + 16;
  renderer.fillRect(0, 0, renderer.getScreenWidth(), stripH, true);
  renderer.drawCenteredText(UI_10_FONT_ID, 8, status, false);

  const auto labels = mappedInput.mapLabels(tr(STR_DONE), tr(STR_QUOTE_NEW_PATTERN), "", "");
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);

  renderer.displayBuffer(HalDisplay::RefreshMode::HALF_REFRESH);
  renderer.setOrientation(savedOrientation);
}
