#include "SkerbPanels.h"

#include <CrossInkHalFrontlight.h>
#include <Epub.h>
#include <GfxRenderer.h>
#include <HalPowerManager.h>
#include <I18n.h>
#include <Logging.h>
#include <WiFi.h>

#if defined(CONFIG_BT_ENABLED) && CONFIG_BT_ENABLED && !defined(SIMULATOR) && __has_include(<esp_bt.h>)
#include <esp_bt.h>
#endif

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>

#include "CrossPointSettings.h"
#include "MappedInputManager.h"
#include "activities/ActivityManager.h"
#include "activities/ActivityResult.h"
#include "components/icons/SkerbieArt.h"
#include "components/themes/skerb/SkerbStyle.h"
#include "components/themes/skerb/SkerbTheme.h"
#include "fontIds.h"
#include "util/SkerbRadios.h"

namespace {
using SkerbPanels::Button;

constexpr int kSide = 16;
constexpr int kButtonH = 52;
constexpr int kTileH = 88;  // the in-book grid: icon over a short label

constexpr int kGap = 10;
constexpr int kLightStep = 1;
// The sun button brings the light back where it was. Below this it would look like nothing happened, so use kLightOn.
constexpr int kLightVisible = 5;
constexpr int kLightOn = 30;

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
  savedBrightness = Frontlight.brightness();
  beforeMaxWarmth = Frontlight.warmth() >= 100 ? 50 : Frontlight.warmth();
  requestUpdate();
}

void ReaderCockpitActivity::onExit() {
  if (settingsChanged) activityManager.persistGlobalSettings();
  Activity::onExit();
}

void ReaderCockpitActivity::close(const SkerbPanelAction action) { finishWith(*this, action); }

void ReaderCockpitActivity::setBrightness(const int value) {
  const auto level = static_cast<uint8_t>(std::clamp(value, 0, 100));
  if (Frontlight.isOn() == (level > 0) && (level == 0 || Frontlight.brightness() == level)) return;
  if (level > 0) {
    savedBrightness = level;
    Frontlight.setBrightness(level);
  }
  Frontlight.setOn(level > 0);
  SETTINGS.frontlightBrightness = savedBrightness;
  SETTINGS.frontlightOn = level > 0 ? 1 : 0;
  settingsChanged = true;
  requestUpdate();
}

void ReaderCockpitActivity::setWarmth(const int value) {
  const auto level = static_cast<uint8_t>(std::clamp(value, 0, 100));
  if (Frontlight.warmth() == level) return;

  Frontlight.setWarmth(level);
  SETTINGS.frontlightWarmth = level;
  settingsChanged = true;
  requestUpdate();
}

void ReaderCockpitActivity::stepLight(const int id, const int step) {
  const int brightness = Frontlight.isOn() ? Frontlight.brightness() : 0;
  if (id == kBrightnessDown) setBrightness(brightness - step);
  if (id == kBrightnessUp) setBrightness(brightness + step);
  if (id == kWarmthDown) setWarmth(Frontlight.warmth() - step);
  if (id == kWarmthUp) setWarmth(Frontlight.warmth() + step);
}

void ReaderCockpitActivity::loop() {
  if (mappedInput.wasReleased(MappedInputManager::Button::Back) ||
      mappedInput.wasSwipe() == MappedInputManager::SwipeDir::Up) {
    close();
    return;
  }
  // Holding the Home key locks Home from its button panel too, so the hold always means the same thing there.
  if (info.atHome && !info.displayOnly && mappedInput.wasReaderMenuHold()) {
    close(SkerbPanelAction::LockHome);
    return;
  }
  int x = 0;
  int y = 0;
  const bool held = mappedInput.isScreenTouchHeld(x, y);
  const int heldButton = held ? hit(buttons, x, y) : 0;
  if (heldButton >= kBrightnessDown && heldButton <= kWarmthUp) {
    const unsigned long now = millis();
    if (heldLightButton != heldButton) {
      heldLightButton = heldButton;
      lightHoldStart = lastLightRepeat = now;
      repeatedLight = false;
    } else if (now - lightHoldStart >= 400 && now - lastLightRepeat >= (now - lightHoldStart >= 2000   ? 100UL
                                                                        : now - lightHoldStart >= 1000 ? 120UL
                                                                                                       : 150UL)) {
      const unsigned long duration = now - lightHoldStart;
      const int step = duration >= 2000 ? 5 : duration >= 1000 ? 3 : 2;
      stepLight(heldButton, step);
      lastLightRepeat = now;
      repeatedLight = true;
    }
    return;
  }
  const bool consumedTap = repeatedLight;
  heldLightButton = 0;
  repeatedLight = false;
  // Drag along the light bar to set the light.
  if (Frontlight.present() && mappedInput.isScreenTouchHeld(x, y) && contains(lightBar, x, y)) {
    const int value = railValue(lightBar, y);
    if (std::abs(value - Frontlight.brightness()) >= 5) setBrightness(value);
    return;
  }
  if (warmthSupported && mappedInput.isScreenTouchHeld(x, y) && contains(warmBar, x, y)) {
    const int value = railValue(warmBar, y);
    if (std::abs(value - Frontlight.warmth()) >= 5) setWarmth(value);
    return;
  }
  if (!mappedInput.wasScreenTapped(x, y) || consumedTap) return;
  if (y < panelTop || y >= panelBottom) {
    close();
    return;
  }
  if (Frontlight.present() && contains(lightBar, x, y)) {
    setBrightness(railValue(lightBar, y));
    return;
  }
  if (warmthSupported && contains(warmBar, x, y)) {
    setWarmth(railValue(warmBar, y));
    return;
  }
  switch (hit(buttons, x, y)) {
    case kBrightnessDown:
    case kBrightnessUp:
    case kWarmthDown:
    case kWarmthUp:
      stepLight(hit(buttons, x, y), kLightStep);
      return;
    case kBackToPage:
      close(SkerbPanelAction::BackToPage);
      return;
    case kSearch:
      close(SkerbPanelAction::Search);
      return;
    case kSort:
      close(SkerbPanelAction::Sort);
      return;

    case kBook:
      close(SkerbPanelAction::BookSettings);
      return;
    case kUpdates:
      close(SkerbPanelAction::Updates);
      return;
    case kLock:
      close(SkerbPanelAction::LockHome);
      return;
    case kWarmToggle:
      setWarmth(Frontlight.warmth() >= 50 ? 0 : 100);

      return;
    case kFrontlight: {
      // Light off, or back on where it was. A light that is on but too dim to see counts as off.
      const bool lit = Frontlight.isOn() && Frontlight.brightness() >= kLightVisible;
      setBrightness(lit ? 0 : savedBrightness >= kLightVisible ? savedBrightness : kLightOn);
      return;
    }
    case kDarkMode:
      SETTINGS.screenInverted = !SETTINGS.screenInverted;
      settingsChanged = true;
      requestUpdate();
      return;
    case kFlame:
      if (Frontlight.warmth() >= 100) {
        setWarmth(beforeMaxWarmth);
      } else {
        beforeMaxWarmth = Frontlight.warmth();
        setWarmth(100);
      }
      return;
    case kRotate:
      close(SkerbPanelAction::Rotate);
      return;
    case kRadios:
      // A real switch, saved with the settings: on, Wi-Fi stops now and stays off (every Wi-Fi screen asks first).
      SETTINGS.skerbRadiosOff = SETTINGS.skerbRadiosOff ? 0 : 1;
      if (SETTINGS.skerbRadiosOff) SkerbRadios::stopWifi();
      LOG_INF("WIFI", "Radios off = %u", static_cast<unsigned>(SETTINGS.skerbRadiosOff));
      settingsChanged = true;
      requestUpdate();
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
    case kTransfer:
      activityManager.goToFileTransfer();
      return;
    case kDictionary:
      close(SkerbPanelAction::Dictionary);
      return;
    case kJump:
      close(SkerbPanelAction::Jump);
      return;
    case kBookInfo:
      close(SkerbPanelAction::BookInfo);
      return;
    case kClips:
      close(SkerbPanelAction::Marks);
      return;
    default:
      return;
  }
}

int ReaderCockpitActivity::railValue(const Rect& rail, const int y) const {
  const int fromBottom = rail.y + rail.height - 1 - y;
  return std::clamp(fromBottom * 100 / std::max(1, rail.height - 1), 0, 100);
}

// Pull-down tray (Dec 21 spec): two vertical rails, Brightness on the left and Warmth on the right, each with its
// label and %, a button on top (sun: light on / off, flame: warmest, then back), + above and - below with accelerating
// hold. The middle stacks equal tiles: Dark mode, and Rotate over a book. Radios off is only a small line under them,
// because Wi-Fi is already off unless something is using it.
void ReaderCockpitActivity::renderTray() {
  const int w = renderer.getScreenWidth();
  constexpr int statusH = 40;
  constexpr int colW = 100;
  constexpr int btnH = 44;
  constexpr int railH = 176;
  buttons.clear();
  lightBar = {};
  warmBar = {};
  const bool lightPresent = Frontlight.present();
  const int lineH10 = renderer.getLineHeight(UI_10_FONT_ID);
  constexpr int topBtnH = 60;  // sun / flame carry the 48 px Art 01 icons
  const int columnH = lineH10 * 2 + 8 + topBtnH + kGap + btnH + kGap + railH + kGap + btnH;
  panelTop = 0;
  panelBottom = statusH + columnH + 28;
  renderer.fillRect(0, 0, w, panelBottom, false);

  char battery[8];
  snprintf(battery, sizeof(battery), "%u%%", static_cast<unsigned>(powerManager.getBatteryPercentage()));
  drawSmallCentered(renderer, 12, battery);
  if (WiFi.getMode() != WIFI_MODE_NULL) SkerbStyle::drawIcon(renderer, skerb_style::Wifi, kSide, 8);

  const int top = statusH;
  const auto drawColumn = [&](const int x, const char* label, const int value, const skerb_style::Icon& topIcon,
                              const Id topId, Rect& rail, const Id downId, const Id upId, const bool topOn) {
    int y = top;
    // The rail label may be a little wider than its column; keep it whole and inside the screen.
    const int nameW = renderer.getTextWidth(UI_10_FONT_ID, label);
    const int nameX = std::clamp(x + (colW - nameW) / 2, 2, w - 2 - nameW);
    renderer.drawText(UI_10_FONT_ID, nameX, y, label);
    y += lineH10;
    char percent[8];
    snprintf(percent, sizeof(percent), "%d%%", value);
    renderer.drawText(UI_10_FONT_ID, x + (colW - renderer.getTextWidth(UI_10_FONT_ID, percent)) / 2, y, percent);
    y += lineH10 + 8;
    const auto iconButton = [&](const Rect& r, const skerb_style::Icon& icon, const bool on, const int id) {
      SkerbTheme::drawPixelButton(renderer, r.x, r.y, r.width, r.height, on);
      SkerbStyle::drawIcon(renderer, icon, r.x + (r.width - icon.w) / 2, r.y + (r.height - icon.h) / 2, on);
      buttons.push_back({r, id});
    };
    iconButton(Rect{x + (colW - 72) / 2, y, 72, topBtnH}, topIcon, topOn, topId);
    y += topBtnH + kGap;
    iconButton(Rect{x + (colW - 64) / 2, y, 64, btnH}, skerb_style::Plus, false, upId);
    y += btnH + kGap;
    // The rail: a framed track filled from the bottom to the value, with a bar thumb. The touch zone is the whole
    // column width so a thumb can drag it.
    rail = Rect{x, y, colW, railH};
    constexpr int trackW = 14;
    const int trackX = x + (colW - trackW) / 2;
    renderer.drawRect(trackX, y, trackW, railH, true);
    const int fillH = (railH - 4) * std::clamp(value, 0, 100) / 100;
    if (fillH > 0) renderer.fillRect(trackX + 2, y + railH - 2 - fillH, trackW - 4, fillH, true);
    const int thumbY = std::clamp(y + railH - 2 - fillH - 4, y, y + railH - 8);
    renderer.fillRect(trackX - 10, thumbY, trackW + 20, 8, true);
    renderer.fillRect(trackX - 8, thumbY + 2, trackW + 16, 4, false);
    y += railH + kGap;
    iconButton(Rect{x + (colW - 64) / 2, y, 64, btnH}, skerb_style::Minus, false, downId);
  };

  int gridLeft = kSide;
  int gridRight = w - kSide;
  // cppcheck-suppress knownConditionTrueFalse
  if (lightPresent) {
    const int brightness = Frontlight.isOn() ? Frontlight.brightness() : 0;
    drawColumn(kSide, tr(STR_BRIGHTNESS), brightness, skerbie_art::Sun48, kFrontlight, lightBar, kBrightnessDown,
               kBrightnessUp, brightness > 0);
    gridLeft = kSide + colW + kGap;
  }
  if (warmthSupported) {
    drawColumn(w - kSide - colW, tr(STR_WARMTH), Frontlight.warmth(), skerbie_art::Flame48, kFlame, warmBar,
               kWarmthDown, kWarmthUp, Frontlight.warmth() >= 100);
    gridRight = w - kSide - colW - kGap;
  }

  struct Tile {
    const skerb_style::Icon* icon;
    const char* label;
    Id id;
    bool on;
  };
  Tile tiles[2];
  int count = 0;
  // Dark mode flips the whole screen, so a filled "on" tile would flip back and look the same in both modes. It is
  // never filled: its picture and name say which mode a tap goes to, and the tile flips along with the screen.
  if (SETTINGS.screenInverted) {
    tiles[count++] = {&skerbie_art::Light48, tr(STR_SKERB_TRAY_LIGHT_MODE), kDarkMode, false};
  } else {
    tiles[count++] = {&skerbie_art::Dark48, tr(STR_SKERB_TRAY_DARK_MODE), kDarkMode, false};
  }
  if (info.canRotate) tiles[count++] = {&skerbie_art::Rotate48, tr(STR_SKERB_TRAY_ROTATE), kRotate, false};
  const int gridW = gridRight - gridLeft;
  // Two tiles fill the height from the top of the sun and flame buttons to the bottom of the rails. A single one keeps
  // the same size and sits in the middle of it.
  const int areaTop = top + lineH10 * 2 + 8;
  const int areaH = top + columnH - btnH - kGap - areaTop;
  const int tileH = (areaH - kGap) / 2;
  const int gridTop = areaTop + (areaH - count * tileH - (count - 1) * kGap) / 2;
  for (int i = 0; i < count; ++i) {
    const Rect r{gridLeft, gridTop + i * (tileH + kGap), gridW, tileH};
    SkerbTheme::drawPixelButton(renderer, r.x, r.y, r.width, r.height, tiles[i].on);
    const auto& icon = *tiles[i].icon;
    const int contentH = icon.h + 6 + lineH10;
    const int iconY = r.y + (r.height - contentH) / 2;
    SkerbStyle::drawIcon(renderer, icon, r.x + (r.width - icon.w) / 2, iconY, tiles[i].on);
    const std::string label = renderer.truncatedText(UI_10_FONT_ID, tiles[i].label, r.width - 6);
    renderer.drawText(UI_10_FONT_ID, r.x + (r.width - renderer.getTextWidth(UI_10_FONT_ID, label.c_str())) / 2,
                      iconY + icon.h + 6, label.c_str(), !tiles[i].on);
    buttons.push_back({r, tiles[i].id});
  }

  // Radios off: small plain text level with the - buttons, with a diamond that is filled while it is set.
  const Rect radios{gridLeft, top + columnH - btnH, gridW, btnH};
  const char* radiosLabel = tr(STR_SKERB_TRAY_RADIOS);
  constexpr int markGap = 8;
  const int markW = SkerbStyle::kDiamondSize;
  const int radiosX =
      radios.x + (radios.width - markW - markGap - renderer.getTextWidth(UI_10_FONT_ID, radiosLabel)) / 2;
  SkerbStyle::drawIcon(renderer, SETTINGS.skerbRadiosOff ? skerb_style::Current : skerb_style::Diamond, radiosX,
                       radios.y + (radios.height - markW) / 2);
  renderer.drawText(UI_10_FONT_ID, radiosX + markW + markGap, radios.y + (radios.height - lineH10) / 2, radiosLabel);
  buttons.push_back({radios, kRadios});

  SkerbStyle::drawDivider(renderer, 0, panelBottom - 1, w);
  renderer.fillRect(w / 2 - 24, panelBottom - 12, 48, 4, true);
  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}

void ReaderCockpitActivity::render(RenderLock&&) {
  if (info.displayOnly) {
    renderTray();
    return;
  }
  const int w = renderer.getScreenWidth();
  const int innerW = w - 2 * kSide;
  const bool lightPresent = info.displayOnly && Frontlight.present();
  const bool showWarmth = info.displayOnly && warmthSupported;
  constexpr int statusH = 40;
  constexpr int lightRowH = 80;
  constexpr int progressH = 64;
  buttons.clear();
  lightBar = {};
  warmBar = {};
  panelBottom = statusH + 20 + kButtonH;
  if (info.displayOnly)
    // cppcheck-suppress knownConditionTrueFalse
    panelBottom += 14 + (lightPresent ? lightRowH : 0) + (showWarmth ? lightRowH : 0);
  else if (info.inBook || info.atHome)
    panelBottom += (info.inBook ? progressH : 0) + 2 * kTileH + kGap - kButtonH;  // the 2x3 grid, not button rows
  if (!info.displayOnly && info.library) panelBottom += kButtonH + kGap;
  panelTop = info.displayOnly ? 0 : std::max(0, static_cast<int>(renderer.getScreenHeight()) - panelBottom);
  renderer.fillRect(0, panelTop, w, panelBottom, false);
  panelBottom += panelTop;

  char battery[8];
  snprintf(battery, sizeof(battery), "%u%%", static_cast<unsigned>(powerManager.getBatteryPercentage()));
  drawSmallCentered(renderer, panelTop + 12, battery);
  int radioX = kSide;
  if (WiFi.getMode() != WIFI_MODE_NULL) {
    SkerbStyle::drawIcon(renderer, skerb_style::Wifi, radioX, panelTop + 8);
    radioX += 30;
  }
#if defined(CONFIG_BT_ENABLED) && CONFIG_BT_ENABLED && !defined(SIMULATOR) && __has_include(<esp_bt.h>)
  if (esp_bt_controller_get_status() == ESP_BT_CONTROLLER_STATUS_ENABLED) {
    SkerbStyle::drawIcon(renderer, skerb_style::Bluetooth, radioX, panelTop + 8);
  }
#else
  (void)radioX;
#endif

  int y = panelTop + statusH;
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
    const auto drawStep = [&](const Rect& bounds, const bool plus) {
      SkerbTheme::drawPixelButton(renderer, bounds.x, bounds.y, bounds.width, bounds.height, false);
      const skerb_style::Icon& icon = plus ? skerb_style::Plus : skerb_style::Minus;
      SkerbStyle::drawIcon(renderer, icon, bounds.x + (bounds.width - icon.w) / 2,
                           bounds.y + (bounds.height - icon.h) / 2);
    };
    drawStep(down, false);
    drawStep(up, true);
    buttons.push_back({down, downId});
    buttons.push_back({up, upId});
    // Skerb Style slider: a fine track, filled to the value, with a diamond thumb. The touch zone stays the full
    // 44 px bar.
    SkerbStyle::drawProgress(renderer, bar.x + 4, bar.y + (bar.height - SkerbStyle::kProgressHeight) / 2, bar.width - 8,
                             value);
    y += lightRowH;
  };
  // cppcheck-suppress knownConditionTrueFalse
  if (lightPresent) {
    drawLightRow(tr(STR_BRIGHTNESS), Frontlight.isOn() ? Frontlight.brightness() : 0, lightBar, kBrightnessDown,
                 kBrightnessUp);
  }
  if (showWarmth) {
    drawLightRow(tr(STR_WARMTH), Frontlight.warmth(), warmBar, kWarmthDown, kWarmthUp);
  }

  const auto drawRow = [&](const char* first, const Id firstId, const char* second, const Id secondId,
                           const bool firstOn = false, const bool secondOn = false) {
    const int halfW = (innerW - kGap) / 2;
    const Rect left{kSide, y, halfW, kButtonH};
    const Rect right{kSide + halfW + kGap, y, halfW, kButtonH};
    if (first) {
      drawButton(renderer, left, first, firstOn);
      buttons.push_back({left, firstId});
    }
    if (second) {
      drawButton(renderer, right, second, secondOn);
      buttons.push_back({right, secondId});
    }
    y += kButtonH + kGap;
  };
  // Six labeled icon tiles, 2 rows of 3.
  struct GridTile {
    const skerb_style::Icon* icon;
    const char* label;
    Id id;
  };
  const auto drawGrid = [&](const GridTile(&tiles)[6]) {
    constexpr int kCols = 3;
    const int tileW = (innerW - (kCols - 1) * kGap) / kCols;
    for (int i = 0; i < 6; ++i) {
      const int col = i % kCols;
      const int row = i / kCols;
      const Rect r{kSide + col * (tileW + kGap), y + row * (kTileH + kGap), tileW, kTileH};
      SkerbTheme::drawPixelButton(renderer, r.x, r.y, r.width, r.height, false);
      const auto& icon = *tiles[i].icon;
      const int lineH = renderer.getLineHeight(UI_10_FONT_ID);
      const int contentH = icon.h + 6 + lineH;
      const int iconY = r.y + (r.height - contentH) / 2;
      SkerbStyle::drawIcon(renderer, icon, r.x + (r.width - icon.w) / 2, iconY);
      const std::string label = renderer.truncatedText(UI_10_FONT_ID, tiles[i].label, r.width - 8);
      const int labelW = renderer.getTextWidth(UI_10_FONT_ID, label.c_str());
      renderer.drawText(UI_10_FONT_ID, r.x + (r.width - labelW) / 2, iconY + icon.h + 6, label.c_str());
      buttons.push_back({r, tiles[i].id});
    }
    y += 2 * kTileH + kGap;
  };
  if (info.displayOnly) {
    // Three symbol toggles, no words: backlight, warmth and dark mode in Skerb's pixel icons. A control that is on
    // shows white on a black pixel-corner tile; off is the plain icon. The whole cell stays tappable.
    const int count = warmthSupported ? 3 : 2;
    const int iconW = (innerW - (count - 1) * kGap) / count;
    int x = kSide;
    const auto drawIconButton = [&](const skerb_style::Icon& icon, const bool on, const Id id) {
      const Rect r{x, y, iconW, kButtonH};
      constexpr int kTile = 44;
      const int tileX = r.x + (r.width - kTile) / 2;
      const int tileY = r.y + (r.height - kTile) / 2;
      if (on) SkerbTheme::drawPixelButton(renderer, tileX, tileY, kTile, kTile, true);
      SkerbStyle::drawIcon(renderer, icon, r.x + (r.width - icon.w) / 2, r.y + (r.height - icon.h) / 2, on);
      buttons.push_back({r, id});
      x += iconW + kGap;
    };
    drawIconButton(skerb_style::Backlight, Frontlight.isOn(), kFrontlight);
    if (warmthSupported) drawIconButton(skerb_style::Warmth, Frontlight.warmth() >= 50, kWarmToggle);
    drawIconButton(skerb_style::DarkMode, SETTINGS.screenInverted, kDarkMode);
    y += kButtonH + kGap;
  } else if (info.inBook) {
    if (info.percent >= 0.0f) SkerbTheme::drawProgressLine(renderer, y + 8, info.percent, kSide, innerW);
    if (info.pagesLeftInChapter >= 0) {
      char left[48];
      snprintf(left, sizeof(left), tr(STR_PAGES_LEFT_IN_CHAPTER_FORMAT), info.pagesLeftInChapter);
      renderer.drawText(UI_10_FONT_ID, kSide, y + 28, left);
    }
    y += progressH;
    // Skerb panel (Dec 21, style C): a fixed 2x3 grid of labeled icons in reading order. Page (reading settings),
    // Seek (chapters, go to a point, back to the page before a jump), Book Info, then Quotes, Books and Home.
    const GridTile tiles[] = {
        {&skerbie_art::Page48, tr(STR_SKERB_PANEL_PAGE), kBook},
        {&skerbie_art::Seek48, tr(STR_SKERB_PANEL_SEEK), kJump},
        {&skerbie_art::Info48, tr(STR_SKERB_PANEL_BOOK_INFO), kBookInfo},
        {&skerbie_art::Quotes48, tr(STR_SKERB_PANEL_QUOTES), kClips},
        {&skerbie_art::Books48, tr(STR_SKERB_PANEL_BOOKS), kLibrary},
        {&skerbie_art::Home48, tr(STR_HOME), kHome},
    };
    drawGrid(tiles);
  } else if (info.atHome) {
    // The Home key on an unlocked Home pops these out: the same six-tile grid as in a book.
    const GridTile tiles[] = {
        {&skerbie_art::Books48, tr(STR_SKERB_PANEL_BOOKS), kLibrary},
        {&skerbie_art::Quotes48, tr(STR_SKERB_PANEL_QUOTES), kClips},
        {&skerbie_art::Connections48, tr(STR_SKERB_CONNECTIONS), kTransfer},
        {&skerbie_art::Rotate48, tr(STR_SKERB_SETTINGS_UPDATES), kUpdates},
        {&skerbie_art::Settings48, tr(STR_SETTINGS_TITLE), kSettings},
        {&skerbie_art::Home48, tr(STR_SKERB_HOME_LOCK), kLock},
    };
    drawGrid(tiles);
  } else if (info.library) {
    drawRow("Search", kSearch, "Sort", kSort);
    drawRow("Home", kHome, "Settings", kSettings);
  } else {
    drawRow(tr(STR_LIBRARY), kLibrary, tr(STR_HOME), kHome);
  }

  // Skerb Style: a thin divider between the panel and the page.
  SkerbStyle::drawDivider(renderer, 0, info.displayOnly ? panelBottom - 1 : panelTop, w);
  if (info.displayOnly) renderer.fillRect(w / 2 - 24, panelBottom - 12, 48, 4, true);
  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}

// ---------------------------------------------------------------------------------------------------------------
// Jump: chapters + scrubber
// ---------------------------------------------------------------------------------------------------------------

JumpActivity::JumpActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::shared_ptr<Epub> epub,
                           const int currentTocIndex, const float currentPercent, const bool canReturnToPage)
    : Activity("Jump", renderer, mappedInput),
      epub(std::move(epub)),
      canReturnToPage(canReturnToPage),
      currentTocIndex(currentTocIndex),
      targetPercent(std::clamp(currentPercent, 0.0f, 100.0f)) {}

void JumpActivity::onEnter() {
  Activity::onEnter();
  tocCount = epub ? epub->getTocItemsCount() : 0;
  topIndex = std::max(0, currentTocIndex - 2);
  // A back-of-book Notes chapter (notes keyed by section number, no links in the text) gets its own button.
  for (int i = tocCount - 1; i >= 0; --i) {
    const auto item = epub->getTocItem(i);
    std::string title;
    for (const char c : item.title) {
      if (c != ' ') title.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
    if (item.spineIndex >= 0 && (title == "notes" || title == "endnotes")) {
      notesTocIndex = i;
      break;
    }
  }
  if (notesTocIndex >= 0 && currentTocIndex >= 0 && currentTocIndex < tocCount) {
    // First number in the current chapter title: "Book 4", "Book 1: Debts and Lessons".
    const auto title = epub->getTocItem(currentTocIndex).title;
    for (size_t i = 0; i < title.size(); ++i) {
      if (title[i] >= '0' && title[i] <= '9') {
        bookNumber = std::atoi(title.c_str() + i);
        break;
      }
    }
    if (bookNumber < 0 || bookNumber > 999) bookNumber = 0;
  }
  LOG_DBG("JMP", "toc %d notes %d book %d", currentTocIndex, notesTocIndex, bookNumber);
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
  } else if (id == kBack && canReturnToPage) {
    finishWith(*this, SkerbPanelAction::BackToPage);
  } else if (id == kNotes && notesTocIndex >= 0) {
    finishWith(*this, SkerbPanelAction::Notes, static_cast<float>(bookNumber), notesTocIndex);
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
  renderer.drawText(UI_12_FONT_ID, kSide, 24, tr(STR_SKERB_PANEL_SEEK), true, EpdFontFamily::BOLD);
  const Rect closeRect{w - kSide - 90, 12, 90, 44};
  drawButton(renderer, closeRect, tr(STR_DONE));
  buttons.push_back({closeRect, kClose});
  int headerX = closeRect.x;
  if (notesTocIndex >= 0) {
    const Rect notesRect{headerX - 12 - 100, 12, 100, 44};
    drawButton(renderer, notesRect, tr(STR_SKERB_BOOK_NOTES));
    buttons.push_back({notesRect, kNotes});
    headerX = notesRect.x;
  }
  if (canReturnToPage) {
    // Back to the page before the first jump (one saved spot). Tapping it returns there and forgets it.
    const Rect backRect{headerX - 12 - 100, 12, 100, 44};
    drawButton(renderer, backRect, tr(STR_SKERB_BACK_SHORT));
    buttons.push_back({backRect, kBack});
  }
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

// ---------------------------------------------------------------------------------------------------------------
// Book Info
// ---------------------------------------------------------------------------------------------------------------

void BookInfoActivity::onEnter() {
  Activity::onEnter();
  requestUpdate();
}

void BookInfoActivity::loop() {
  int x = 0;
  int y = 0;
  if (mappedInput.wasReleased(MappedInputManager::Button::Back) || mappedInput.wasScreenTapped(x, y)) {
    finishWith(*this, SkerbPanelAction::None);
  }
}

void BookInfoActivity::render(RenderLock&&) {
  const int w = renderer.getScreenWidth();
  const int innerW = w - 2 * kSide;
  renderer.clearScreen();
  renderer.drawText(UI_12_FONT_ID, kSide, 24, tr(STR_SKERB_PANEL_BOOK_INFO), true, EpdFontFamily::BOLD);
  renderer.fillRect(kSide, 66, innerW, 2, true);
  int y = 90;
  const auto field = [&](const char* label, const std::string& value) {
    if (value.empty()) return;
    renderer.drawText(UI_10_FONT_ID, kSide, y, label);
    y += renderer.getLineHeight(UI_10_FONT_ID) + 4;
    const auto lines = renderer.wrappedText(UI_12_FONT_ID, value.c_str(), innerW, 3, EpdFontFamily::BOLD);
    for (const auto& line : lines) {
      renderer.drawText(UI_12_FONT_ID, kSide, y, line.c_str(), true, EpdFontFamily::BOLD);
      y += renderer.getLineHeight(UI_12_FONT_ID);
    }
    y += 18;
  };
  field(tr(STR_SKERB_INFO_TITLE), title);
  field(tr(STR_SKERB_INFO_AUTHOR), author);
  field(tr(STR_SKERB_INFO_CHAPTER), chapter);
  if (percent >= 0.0f) {
    renderer.drawText(UI_10_FONT_ID, kSide, y, tr(STR_SKERB_INFO_PROGRESS));
    y += renderer.getLineHeight(UI_10_FONT_ID) + 8;
    SkerbTheme::drawProgressLine(renderer, y, percent, kSide, innerW);
    y += 40;
  }
  if (pagesLeftInChapter >= 0) {
    char left[48];
    snprintf(left, sizeof(left), tr(STR_PAGES_LEFT_IN_CHAPTER_FORMAT), pagesLeftInChapter);
    renderer.drawText(UI_10_FONT_ID, kSide, y, left);
  }
  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}
