#include "SkerbPanels.h"

#include <Bitmap.h>
#include <CrossInkHalFrontlight.h>
#include <Epub.h>
#include <GfxRenderer.h>
#include <HalPowerManager.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Logging.h>
#include <WiFi.h>
#if defined(CONFIG_BT_ENABLED) && CONFIG_BT_ENABLED && !defined(SIMULATOR) && __has_include(<esp_bt.h>)
#include <esp_bt.h>
#endif

#include <algorithm>
#include <cstdio>
#include <utility>

#include "CrossPointSettings.h"
#include "MappedInputManager.h"
#include "activities/ActivityManager.h"
#include "activities/ActivityResult.h"
#include "activities/home/BigCoverThumb.h"
#include "components/themes/skerb/SkerbTheme.h"
#include "fontIds.h"

namespace {
using SkerbPanels::Button;

constexpr int kSide = 16;
constexpr int kButtonH = 52;
constexpr int kGap = 10;
constexpr int kBorder = 3;
constexpr int kLightStep = 1;

bool contains(const Rect& r, const int x, const int y) {
  return x >= r.x && x < r.x + r.width && y >= r.y && y < r.y + r.height;
}

int hit(const std::vector<Button>& buttons, const int x, const int y) {
  const auto it =
      std::find_if(buttons.begin(), buttons.end(), [x, y](const Button& b) { return contains(b.rect, x, y); });
  return it == buttons.end() ? 0 : it->id;
}

// A pixel-corner button with its label centred, the same look as the rest of Skerb Reader.
void drawButton(const GfxRenderer& renderer, const Rect& r, const char* label, const bool filled = false) {
  SkerbTheme::drawPixelButton(renderer, r.x, r.y, r.width, r.height, filled);
  const std::string text = renderer.truncatedText(UI_12_FONT_ID, label, r.width - 24);
  const int w = renderer.getTextWidth(UI_12_FONT_ID, text.c_str());
  const int h = renderer.getTextHeight(UI_12_FONT_ID);
  renderer.drawText(UI_12_FONT_ID, r.x + (r.width - w) / 2, r.y + (r.height - h) / 2, text.c_str(), !filled);
}

void drawSmallCentered(const GfxRenderer& renderer, const int y, const char* text) {
  const int w = renderer.getTextWidth(UI_10_FONT_ID, text);
  renderer.drawText(UI_10_FONT_ID, (renderer.getScreenWidth() - w) / 2, y, text);
}

// The book cover fitted into a box, centred, with a thin frame. Returns false when there is no picture.
bool drawCoverFit(const GfxRenderer& renderer, const std::string& path, const Rect& box) {
  if (path.empty()) return false;
  HalFile file;
  if (!Storage.openFileForRead("SKPN", path, file)) return false;
  bool drawn = false;
  Bitmap bitmap(file);
  if (bitmap.parseHeaders() == BmpReaderError::Ok) {
    const float scale = std::min(1.0f, std::min(static_cast<float>(box.width) / bitmap.getWidth(),
                                                static_cast<float>(box.height) / bitmap.getHeight()));
    const int w = static_cast<int>(bitmap.getWidth() * scale);
    const int h = static_cast<int>(bitmap.getHeight() * scale);
    const int x = box.x + (box.width - w) / 2;
    const int y = box.y + (box.height - h) / 2;
    drawn = renderer.drawBitmap(bitmap, x, y, w, h);
    if (drawn) renderer.drawRect(x, y, w, h, 2, true);
  }
  file.close();
  return drawn;
}

void finishWith(Activity& activity, const SkerbPanelAction action, const float percent = -1.0f, const int value = -1) {
  ActivityResult result;
  result.isCancelled = action == SkerbPanelAction::None;
  MenuResult menu;
  menu.action = static_cast<int>(action);
  menu.drawerValue = static_cast<int16_t>(value);
  menu.drawerPage = percent >= 0.0f ? static_cast<uint32_t>(percent * 100.0f + 0.5f) : 0;
  result.data = menu;
  activity.setResult(std::move(result));
  activity.finish();
}
}  // namespace

// ---------------------------------------------------------------------------------------------------------------
// Cockpit (swipe down)
// ---------------------------------------------------------------------------------------------------------------

ReaderCockpitActivity::ReaderCockpitActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, CockpitInfo info)
    : Activity("ReaderCockpit", renderer, mappedInput), info(std::move(info)) {}

void ReaderCockpitActivity::onEnter() {
  Activity::onEnter();
  warmthSupported = Frontlight.present() && Frontlight.hasColorTemperature();
  requestUpdate();
}

void ReaderCockpitActivity::onExit() {
  if (lightChanged) activityManager.persistGlobalSettings();
  Activity::onExit();
}

void ReaderCockpitActivity::close(const SkerbPanelAction action) { finishWith(*this, action); }

void ReaderCockpitActivity::setBrightness(const int value) {
  const auto level = static_cast<uint8_t>(std::clamp(value, 0, 100));
  if (Frontlight.isOn() == (level > 0) && (level == 0 || Frontlight.brightness() == level)) return;
  Frontlight.setBrightness(level);
  Frontlight.setOn(level > 0);
  SETTINGS.frontlightBrightness = level;
  SETTINGS.frontlightOn = level > 0 ? 1 : 0;
  lightChanged = true;
  requestUpdate();
}

void ReaderCockpitActivity::setWarmth(const int value) {
  const auto level = static_cast<uint8_t>(std::clamp(value, 0, 100));
  if (Frontlight.warmth() == level) return;
  Frontlight.setWarmth(level);
  SETTINGS.frontlightWarmth = level;
  lightChanged = true;
  requestUpdate();
}

void ReaderCockpitActivity::loop() {
  if (mappedInput.wasReleased(MappedInputManager::Button::Back) ||
      mappedInput.wasSwipe() == MappedInputManager::SwipeDir::Up) {
    close();
    return;
  }
  int x = 0;
  int y = 0;
  // Drag along the light bar to set the light.
  if (Frontlight.present() && mappedInput.isScreenTouchHeld(x, y) && contains(lightBar, x, y)) {
    const int value = (x - lightBar.x) * 100 / std::max(1, lightBar.width - 1);
    if (std::abs(value - Frontlight.brightness()) >= 5) setBrightness(value);
    return;
  }
  if (warmthSupported && mappedInput.isScreenTouchHeld(x, y) && contains(warmBar, x, y)) {
    const int value = (x - warmBar.x) * 100 / std::max(1, warmBar.width - 1);
    if (std::abs(value - Frontlight.warmth()) >= 5) setWarmth(value);
    return;
  }
  if (!mappedInput.wasScreenTapped(x, y)) return;
  if (y >= panelBottom) {
    close();
    return;
  }
  if (Frontlight.present() && contains(lightBar, x, y)) {
    setBrightness((x - lightBar.x) * 100 / std::max(1, lightBar.width - 1));
    return;
  }
  if (warmthSupported && contains(warmBar, x, y)) {
    setWarmth((x - warmBar.x) * 100 / std::max(1, warmBar.width - 1));
    return;
  }
  switch (hit(buttons, x, y)) {
    case kBrightnessDown:
      setBrightness((Frontlight.isOn() ? Frontlight.brightness() : 0) - kLightStep);
      return;
    case kBrightnessUp:
      setBrightness((Frontlight.isOn() ? Frontlight.brightness() : 0) + kLightStep);
      return;
    case kWarmthDown:
      setWarmth(Frontlight.warmth() - kLightStep);
      return;
    case kWarmthUp:
      setWarmth(Frontlight.warmth() + kLightStep);
      return;
    case kJump:
      close(SkerbPanelAction::Jump);
      return;
    case kClips:
      close(SkerbPanelAction::Marks);
      return;
    default:
      return;
  }
}

void ReaderCockpitActivity::render(RenderLock&&) {
  const int w = renderer.getScreenWidth();
  const int innerW = w - 2 * kSide;
  const bool lightPresent = Frontlight.present();
  constexpr int statusH = 40;
  constexpr int lightRowH = 80;
  constexpr int progressH = 64;
  buttons.clear();
  lightBar = {};
  warmBar = {};
  panelBottom = statusH + (lightPresent ? lightRowH : 0) + (warmthSupported ? lightRowH : 0) +
                (info.inBook ? progressH + kButtonH : 0) + 20;
  renderer.fillRect(0, 0, w, panelBottom, false);

  char battery[8];
  snprintf(battery, sizeof(battery), "%u%%", static_cast<unsigned>(powerManager.getBatteryPercentage()));
  drawSmallCentered(renderer, 12, battery);
  int radioX = kSide;
  if (WiFi.getMode() != WIFI_MODE_NULL) {
    renderer.drawLine(radioX, 16, radioX + 8, 12, true);
    renderer.drawLine(radioX + 8, 12, radioX + 16, 16, true);
    renderer.drawLine(radioX + 4, 20, radioX + 8, 18, true);
    renderer.drawLine(radioX + 8, 18, radioX + 12, 20, true);
    renderer.fillRect(radioX + 7, 23, 3, 3, true);
    radioX += 28;
  }
#if defined(CONFIG_BT_ENABLED) && CONFIG_BT_ENABLED && !defined(SIMULATOR) && __has_include(<esp_bt.h>)
  if (esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_ENABLED) {
    renderer.drawLine(radioX + 6, 9, radioX + 6, 29, true);
    renderer.drawLine(radioX + 6, 9, radioX + 12, 14, true);
    renderer.drawLine(radioX + 12, 14, radioX, 24, true);
    renderer.drawLine(radioX, 14, radioX + 12, 24, true);
    renderer.drawLine(radioX + 12, 24, radioX + 6, 29, true);
  }
#else
  (void)radioX;
#endif

  int y = statusH;
  const auto drawLightRow = [&](const char* label, const int value, Rect& bar, const Id downId, const Id upId) {
    char percent[8];
    snprintf(percent, sizeof(percent), "%d%%", value);
    renderer.drawText(UI_12_FONT_ID, kSide, y, label);
    renderer.drawText(UI_10_FONT_ID, w - kSide - renderer.getTextWidth(UI_10_FONT_ID, percent), y + 2, percent);

    constexpr int stepW = 48;
    constexpr int controlH = 44;
    const Rect down{kSide, y + 24, stepW, controlH};
    const Rect up{w - kSide - stepW, y + 24, stepW, controlH};
    bar = Rect{down.x + stepW + kGap, y + 24, innerW - 2 * (stepW + kGap), controlH};
    drawButton(renderer, down, "-");
    drawButton(renderer, up, "+");
    buttons.push_back({down, downId});
    buttons.push_back({up, upId});
    renderer.drawRect(bar.x, bar.y, bar.width, bar.height, 2, true);
    renderer.fillRect(bar.x + 4, bar.y + 4, (bar.width - 8) * value / 100, bar.height - 8, true);
    y += lightRowH;
  };
  if (lightPresent) {
    drawLightRow(tr(STR_BRIGHTNESS), Frontlight.isOn() ? Frontlight.brightness() : 0, lightBar, kBrightnessDown,
                 kBrightnessUp);
  }
  if (warmthSupported) {
    drawLightRow(tr(STR_WARMTH), Frontlight.warmth(), warmBar, kWarmthDown, kWarmthUp);
  }

  if (info.inBook) {
    if (info.percent >= 0.0f) SkerbTheme::drawProgressLine(renderer, y + 8, info.percent, kSide, innerW);
    if (info.pagesLeftInChapter >= 0) {
      char left[48];
      snprintf(left, sizeof(left), tr(STR_PAGES_LEFT_IN_CHAPTER_FORMAT), info.pagesLeftInChapter);
      renderer.drawText(UI_10_FONT_ID, kSide, y + 28, left);
    }
    y += progressH;
    const int halfW = (innerW - kGap) / 2;
    const Rect jump{kSide, y, halfW, kButtonH};
    const Rect clips{kSide + halfW + kGap, y, halfW, kButtonH};
    drawButton(renderer, jump, tr(STR_JUMP));
    drawButton(renderer, clips, tr(STR_CLIPS));
    buttons.push_back({jump, kJump});
    buttons.push_back({clips, kClips});
  }

  renderer.fillRect(0, panelBottom - kBorder, w, kBorder, true);
  renderer.fillRect(w / 2 - 24, panelBottom - 12, 48, 4, true);
  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}

// ---------------------------------------------------------------------------------------------------------------
// Mini-Home (swipe up in a book)
// ---------------------------------------------------------------------------------------------------------------

MiniHomeActivity::MiniHomeActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::string bookPath,
                                   std::string title)
    : Activity("MiniHome", renderer, mappedInput), bookPath(std::move(bookPath)), title(std::move(title)) {}

void MiniHomeActivity::onEnter() {
  Activity::onEnter();
  thumbPath = ensureBigCoverThumb(renderer, bookPath);
  requestUpdate();
}

void MiniHomeActivity::loop() {
  if (mappedInput.wasReleased(MappedInputManager::Button::Back) ||
      mappedInput.wasSwipe() == MappedInputManager::SwipeDir::Down) {
    finishWith(*this, SkerbPanelAction::None);
    return;
  }
  int x = 0;
  int y = 0;
  if (!mappedInput.wasScreenTapped(x, y)) return;
  if (y < panelTop) {
    finishWith(*this, SkerbPanelAction::None);
    return;
  }
  switch (hit(buttons, x, y)) {
    case kCover:
      finishWith(*this, SkerbPanelAction::None);  // back to reading
      return;
    case kHome:
      activityManager.goHome();
      return;
    case kLibrary:
      activityManager.goToLibrary();
      return;
    case kSettings:
      activityManager.goToSettings();
      return;
    case kNotes:
      finishWith(*this, SkerbPanelAction::Notes);
      return;
    default:
      return;
  }
}

void MiniHomeActivity::render(RenderLock&&) {
  const int w = renderer.getScreenWidth();
  const int h = renderer.getScreenHeight();
  constexpr int kPanelH = 330;
  panelTop = h - kPanelH;
  buttons.clear();
  renderer.fillRect(0, panelTop, w, kPanelH, false);
  renderer.fillRect(0, panelTop, w, kBorder, true);
  renderer.fillRect(w / 2 - 24, panelTop + 10, 48, 4, true);

  // Left: the cover of the book you are in (tap it to keep reading). Right: where to go.
  const Rect cover{kSide, panelTop + 28, 170, kPanelH - 56};
  if (!drawCoverFit(renderer, thumbPath, cover)) {
    renderer.drawRect(cover.x, cover.y, cover.width, cover.height, 2, true);
    const std::string t = renderer.truncatedText(UI_10_FONT_ID, title.c_str(), cover.width - 16);
    renderer.drawText(UI_10_FONT_ID, cover.x + 8, cover.y + cover.height / 2, t.c_str());
  }
  buttons.push_back({cover, kCover});

  const int bx = cover.x + cover.width + 20;
  const int bw = w - kSide - bx;
  const int step = (cover.height - 4 * kButtonH) / 3;
  const Rect home{bx, cover.y, bw, kButtonH};
  const Rect library{bx, cover.y + kButtonH + step, bw, kButtonH};
  const Rect notes{bx, cover.y + 2 * (kButtonH + step), bw, kButtonH};
  const Rect settings{bx, cover.y + 3 * (kButtonH + step), bw, kButtonH};
  drawButton(renderer, home, tr(STR_HOME));
  drawButton(renderer, library, tr(STR_LIBRARY));
  drawButton(renderer, notes, tr(STR_NOTES));
  drawButton(renderer, settings, tr(STR_SETTINGS_TITLE));
  buttons.push_back({home, kHome});
  buttons.push_back({library, kLibrary});
  buttons.push_back({notes, kNotes});
  buttons.push_back({settings, kSettings});
  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}

// ---------------------------------------------------------------------------------------------------------------
// Jump: chapters + scrubber
// ---------------------------------------------------------------------------------------------------------------

JumpActivity::JumpActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::shared_ptr<Epub> epub,
                           const int currentTocIndex, const float currentPercent)
    : Activity("Jump", renderer, mappedInput),
      epub(std::move(epub)),
      currentTocIndex(currentTocIndex),
      targetPercent(std::clamp(currentPercent, 0.0f, 100.0f)) {}

void JumpActivity::onEnter() {
  Activity::onEnter();
  tocCount = epub ? epub->getTocItemsCount() : 0;
  topIndex = std::max(0, currentTocIndex - 2);
  requestUpdate();
}

void JumpActivity::loop() {
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    finishWith(*this, SkerbPanelAction::None);
    return;
  }
  const auto swipe = mappedInput.wasSwipe();
  if (swipe == MappedInputManager::SwipeDir::Up || swipe == MappedInputManager::SwipeDir::Down) {
    const int step = std::max(1, visibleRows - 1);
    const int maxTop = std::max(0, tocCount - visibleRows);
    topIndex = std::clamp(topIndex + (swipe == MappedInputManager::SwipeDir::Up ? step : -step), 0, maxTop);
    requestUpdate();
    return;
  }
  int x = 0;
  int y = 0;
  if (mappedInput.isScreenTouchHeld(x, y) && contains(scrubber, x, y)) {
    const float value = std::clamp(100.0f * (x - scrubber.x) / std::max(1, scrubber.width), 0.0f, 100.0f);
    if (std::abs(value - targetPercent) >= 1.0f) {
      targetPercent = value;
      requestUpdate();
    }
    return;
  }
  if (!mappedInput.wasScreenTapped(x, y)) return;
  if (contains(scrubber, x, y)) {
    targetPercent = std::clamp(100.0f * (x - scrubber.x) / std::max(1, scrubber.width), 0.0f, 100.0f);
    requestUpdate();
    return;
  }
  const int id = hit(buttons, x, y);
  if (id == kClose) {
    finishWith(*this, SkerbPanelAction::None);
  } else if (id == kGo) {
    finishWith(*this, SkerbPanelAction::Percent, targetPercent);
  } else if (id >= kRowBase) {
    finishWith(*this, SkerbPanelAction::Chapter, -1.0f, id - kRowBase);
  }
}

void JumpActivity::render(RenderLock&&) {
  const int w = renderer.getScreenWidth();
  const int h = renderer.getScreenHeight();
  const int innerW = w - 2 * kSide;
  buttons.clear();
  renderer.clearScreen();

  // Header: the title and a close button.
  renderer.drawText(UI_12_FONT_ID, kSide, 24, tr(STR_JUMP), true, EpdFontFamily::BOLD);
  const Rect closeRect{w - kSide - 90, 12, 90, 44};
  drawButton(renderer, closeRect, tr(STR_DONE));
  buttons.push_back({closeRect, kClose});
  renderer.fillRect(kSide, 66, innerW, 2, true);

  // Scrubber at the bottom: tap or drag anywhere on the bar, then Go.
  const int goH = kButtonH;
  const int goY = h - kSide - goH;
  const int barY = goY - 64;
  scrubber = Rect{kSide, barY - 12, innerW, 56};
  renderer.drawRect(kSide, barY, innerW, 32, 2, true);
  renderer.fillRect(kSide + 4, barY + 4, static_cast<int>((innerW - 8) * targetPercent / 100.0f), 24, true);
  char go[32];
  snprintf(go, sizeof(go), tr(STR_GO_TO_PERCENT_FORMAT), static_cast<int>(targetPercent + 0.5f));
  const Rect goRect{kSide, goY, innerW, goH};
  drawButton(renderer, goRect, go, true);
  buttons.push_back({goRect, kGo});

  // Chapters between the header and the scrubber.
  constexpr int kRowH = 48;
  const int listTop = 78;
  const int listBottom = barY - 24;
  visibleRows = std::max(1, (listBottom - listTop) / kRowH);
  if (tocCount == 0) {
    renderer.drawText(UI_10_FONT_ID, kSide, listTop + 12, tr(STR_NO_CHAPTERS));
  }
  for (int i = 0; i < visibleRows && topIndex + i < tocCount; ++i) {
    const int index = topIndex + i;
    const auto item = epub->getTocItem(index);
    const int rowY = listTop + i * kRowH;
    const int indent = item.level > 1 ? std::min(3, item.level - 1) * 16 : 0;
    const bool current = index == currentTocIndex;
    if (current) renderer.fillRect(kSide, rowY + 10, 8, kRowH - 20, true);
    const std::string label = renderer.truncatedText(UI_12_FONT_ID, item.title.c_str(), innerW - 24 - indent);
    renderer.drawText(UI_12_FONT_ID, kSide + 20 + indent, rowY + (kRowH - renderer.getTextHeight(UI_12_FONT_ID)) / 2,
                      label.c_str(), true, current ? EpdFontFamily::BOLD : EpdFontFamily::REGULAR);
    renderer.fillRect(kSide, rowY + kRowH - 1, innerW, 1, true);
    if (item.spineIndex >= 0) buttons.push_back({Rect{0, rowY, w, kRowH}, kRowBase + index});
  }
  if (tocCount > visibleRows) {
    char pos[24];
    snprintf(pos, sizeof(pos), "%d-%d / %d", topIndex + 1, std::min(tocCount, topIndex + visibleRows), tocCount);
    drawSmallCentered(renderer, listBottom, pos);
  }
  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}
