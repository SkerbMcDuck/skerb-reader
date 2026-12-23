#include "SkerbPanels.h"

#include <CrossInkHalFrontlight.h>
#include <Epub.h>
#include <GfxRenderer.h>
#include <HalPowerManager.h>
#include <I18n.h>
#include <Logging.h>
#include <WiFi.h>

#include "SkerbLightKeys.h"

#if defined(CONFIG_BT_ENABLED) && CONFIG_BT_ENABLED && !defined(SIMULATOR) && __has_include(<esp_bt.h>)
#include <esp_bt.h>
#endif

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <string>
#include <utility>

#include "CrossPointSettings.h"
#include "MappedInputManager.h"
#include "activities/ActivityManager.h"
#include "activities/ActivityResult.h"
#include "components/icons/SkerbieArt.h"
#include "components/icons/SkerbieControls.h"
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
constexpr unsigned long kHoldMs = 400;  // sun, flame and Return: a hold instead of a tap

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
  lightMid = SkerbLightKeys::remember(Frontlight.brightness(), SETTINGS.skerbLightMid);
  warmMid = SkerbLightKeys::remember(Frontlight.warmth(), SETTINGS.skerbWarmMid);
  requestUpdate();
}

void ReaderCockpitActivity::onExit() {
  if (settingsChanged) {
    // One write when the tray closes, however long a key was held.
    SETTINGS.skerbLightMid = static_cast<uint8_t>(lightMid);
    SETTINGS.skerbWarmMid = static_cast<uint8_t>(warmMid);
    activityManager.persistGlobalSettings();
  }
  Activity::onExit();
}

void ReaderCockpitActivity::close(const SkerbPanelAction action) { finishWith(*this, action); }

void ReaderCockpitActivity::setBrightness(const int value) {
  const auto level = static_cast<uint8_t>(std::clamp(value, 0, 100));
  if (Frontlight.isOn() == (level > 0) && (level == 0 || Frontlight.brightness() == level)) return;
  if (level > 0) {
    Frontlight.setBrightness(level);
    SETTINGS.frontlightBrightness = level;
  }
  Frontlight.setOn(level > 0);
  lightMid = SkerbLightKeys::remember(level, lightMid);
  SETTINGS.frontlightOn = level > 0 ? 1 : 0;
  settingsChanged = true;
  requestUpdate();
}

void ReaderCockpitActivity::setWarmth(const int value) {
  const auto level = static_cast<uint8_t>(std::clamp(value, 0, 100));
  if (Frontlight.warmth() == level) return;
  Frontlight.setWarmth(level);
  warmMid = SkerbLightKeys::remember(level, warmMid);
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
  if (heldButton == kFrontlight || heldButton == kFlame) {
    // Sun and flame: a hold goes to full and back. It acts once, and its release is not a tap.
    if (heldLightButton != heldButton) {
      heldLightButton = heldButton;
      lightHoldStart = millis();
      repeatedLight = false;
    } else if (!repeatedLight && millis() - lightHoldStart >= kHoldMs) {
      repeatedLight = true;
      if (heldButton == kFrontlight) {
        setBrightness(SkerbLightKeys::afterHold(Frontlight.isOn() ? Frontlight.brightness() : 0, lightMid));
      } else {
        setWarmth(SkerbLightKeys::afterHold(Frontlight.warmth(), warmMid));
      }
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
    case kFrontlight:
      setBrightness(SkerbLightKeys::afterTap(Frontlight.isOn() ? Frontlight.brightness() : 0, lightMid));
      return;
    case kDarkMode:
      // Over a book this turns the pages dark or light, anywhere else the menus.
      activityManager.toggleDarkTheme();
      settingsChanged = true;
      requestUpdate();
      return;
    case kFlame:
      setWarmth(SkerbLightKeys::afterTap(Frontlight.warmth(), warmMid));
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

// Pull-down tray (Dec 23 design): the light on the left, warmth on the right. Each side is a column with its picture
// (tap: off and back, hold: full and back), a + key, a rail to drag and a - key. Between the rails sit the theme,
// Rotate over a book, and the radios, all without words.
void ReaderCockpitActivity::renderTray() {
  const int w = renderer.getScreenWidth();
  constexpr int kTopRow = 36;  // battery and Wi-Fi
  constexpr int kIconH = 56;
  constexpr int kColumnW = 128;  // hit area; the keys are 80 px
  constexpr int kRailH = 156;
  const int lineH = renderer.getLineHeight(UI_10_FONT_ID);
  const int keyH = skerbie03::Plus.h;
  const int plusY = kTopRow + kIconH + lineH + 6;
  const int railY = plusY + keyH + 10;
  const int minusY = railY + kRailH + 10;
  buttons.clear();
  lightBar = {};
  warmBar = {};
  panelTop = 0;
  panelBottom = minusY + keyH + 28;
  renderer.fillRect(0, 0, w, panelBottom, false);

  char text[8];
  snprintf(text, sizeof(text), "%u%%", static_cast<unsigned>(powerManager.getBatteryPercentage()));
  drawSmallCentered(renderer, 12, text);
  if (WiFi.getMode() != WIFI_MODE_NULL) SkerbStyle::drawIcon(renderer, skerb_style::Wifi, w / 2 + 40, 8);

  const auto drawColumn = [&](const int x, const skerb_style::Icon& icon, const int value, const Id iconId, Rect& rail,
                              const Id upId, const Id downId) {
    const int mid = x + kColumnW / 2;
    const auto centered = [&](const skerb_style::Icon& picture, const int y) {
      SkerbStyle::drawIcon(renderer, picture, mid - picture.w / 2, y);
    };
    centered(icon, kTopRow + (kIconH - icon.h) / 2);
    char percent[8];
    snprintf(percent, sizeof(percent), "%d%%", value);
    renderer.drawText(UI_10_FONT_ID, mid - renderer.getTextWidth(UI_10_FONT_ID, percent) / 2, kTopRow + kIconH,
                      percent);
    buttons.push_back({Rect{x, 0, kColumnW, plusY}, iconId});
    centered(skerbie03::Plus, plusY);
    buttons.push_back({Rect{x, plusY, kColumnW, keyH + 5}, upId});
    // A fine rail, thick from the bottom up to the value, under a T-shaped thumb.
    rail = Rect{x, railY, kColumnW, kRailH};
    const int filled = (kRailH - 10) * std::clamp(value, 0, 100) / 100;
    const int thumbY = railY + kRailH - 10 - filled;
    renderer.fillRect(mid - 1, railY, 2, kRailH, true);
    renderer.fillRect(mid - 4, thumbY, 8, railY + kRailH - thumbY, true);
    renderer.fillRect(mid - 13, thumbY, 26, 10, true);
    centered(skerbie03::Minus, minusY);
    buttons.push_back({Rect{x, minusY - 5, kColumnW, keyH + 15}, downId});
  };
  if (Frontlight.present()) {
    drawColumn(0, skerbie05::Sun48, Frontlight.isOn() ? Frontlight.brightness() : 0, kFrontlight, lightBar,
               kBrightnessUp, kBrightnessDown);
  }
  if (warmthSupported) {
    drawColumn(w - kColumnW, skerbie_art::Flame48, Frontlight.warmth(), kFlame, warmBar, kWarmthUp, kWarmthDown);
  }

  // The middle row keeps its places: theme, Rotate (only over a book), radios.
  const int middleX = kColumnW;
  const int middleW = w - 2 * kColumnW;
  const auto drawMiddle = [&](const int slot, const skerb_style::Icon& icon, const Id id) {
    const Rect cell{middleX + middleW * slot / 3, railY, middleW / 3, kRailH};
    SkerbStyle::drawIcon(renderer, icon, cell.x + (cell.width - icon.w) / 2, cell.y + (cell.height - icon.h) / 2);
    buttons.push_back({cell, id});
  };
  // The theme picture shows the look a tap switches to.
  drawMiddle(0, activityManager.isDarkTheme() ? skerbie_art::Light48 : skerbie_art::Dark48, kDarkMode);
  if (info.canRotate) drawMiddle(1, skerbie_art::Rotate48, kRotate);
  drawMiddle(2, SETTINGS.skerbRadiosOff ? skerbie05::RadiosOff48 : skerbie_art::Connections48, kRadios);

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
  constexpr int statusH = 40;
  constexpr int progressH = 64;
  buttons.clear();
  lightBar = {};
  warmBar = {};
  panelBottom = statusH + 20 + kButtonH;
  if (info.inBook || info.atHome)
    panelBottom += (info.inBook ? progressH : 0) + 2 * kTileH + kGap - kButtonH;  // the 2x3 grid, not button rows
  if (info.library) panelBottom += kButtonH + kGap;
  panelTop = std::max(0, static_cast<int>(renderer.getScreenHeight()) - panelBottom);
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
  // Labeled icons in two rows; a second row with fewer is centred.
  struct GridTile {
    const skerb_style::Icon* icon;
    const char* label;
    Id id;
  };
  const auto drawGrid = [&](const GridTile* tiles, const int count) {
    constexpr int kCols = 3;
    const int tileW = (innerW - (kCols - 1) * kGap) / kCols;
    const int lineH = renderer.getLineHeight(UI_10_FONT_ID);
    for (int i = 0; i < count; ++i) {
      const int row = i / kCols;
      const int inRow = std::min(kCols, count - row * kCols);
      const int rowX = kSide + (innerW - inRow * tileW - (inRow - 1) * kGap) / 2;
      const Rect r{rowX + (i % kCols) * (tileW + kGap), y + row * (kTileH + kGap), tileW, kTileH};
      const auto& icon = *tiles[i].icon;
      const int iconY = r.y + (r.height - icon.h - 6 - lineH) / 2;
      SkerbStyle::drawIcon(renderer, icon, r.x + (r.width - icon.w) / 2, iconY);
      const std::string label = renderer.truncatedText(UI_10_FONT_ID, tiles[i].label, r.width - 8);
      const int labelW = renderer.getTextWidth(UI_10_FONT_ID, label.c_str());
      renderer.drawText(UI_10_FONT_ID, r.x + (r.width - labelW) / 2, iconY + icon.h + 6, label.c_str());
      buttons.push_back({r, tiles[i].id});
    }
    y += 2 * kTileH + kGap;
  };
  if (info.inBook) {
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
        {&skerbie05::Seek48, tr(STR_SKERB_PANEL_SEEK), kJump},
        {&skerbie_art::Info48, tr(STR_SKERB_PANEL_BOOK_INFO), kBookInfo},
        {&skerbie_art::Quotes48, tr(STR_SKERB_PANEL_QUOTES), kClips},
        {&skerbie_art::Books48, tr(STR_SKERB_PANEL_BOOKS), kLibrary},
        {&skerbie_art::Home48, tr(STR_HOME), kHome},
    };
    drawGrid(tiles, static_cast<int>(std::size(tiles)));
  } else if (info.atHome) {
    // The Home key on an unlocked Home pops these out, laid out like the book's panel.
    const GridTile tiles[] = {
        {&skerbie_art::Books48, tr(STR_SKERB_PANEL_BOOKS), kLibrary},
        {&skerbie_art::Connections48, tr(STR_SKERB_CONNECTIONS), kTransfer},
        {&skerbie_art::Rotate48, tr(STR_SKERB_SETTINGS_UPDATES), kUpdates},
        {&skerbie_art::Settings48, tr(STR_SETTINGS_TITLE), kSettings},
        {&skerbie_art::Home48, tr(STR_SKERB_HOME_LOCK), kLock},
    };
    drawGrid(tiles, static_cast<int>(std::size(tiles)));
  } else if (info.library) {
    drawRow("Search", kSearch, "Sort", kSort);
    drawRow("Home", kHome, "Settings", kSettings);
  } else {
    drawRow(tr(STR_LIBRARY), kLibrary, tr(STR_HOME), kHome);
  }

  // Skerb Style: a thin divider between the panel and the page.
  SkerbStyle::drawDivider(renderer, 0, panelTop, w);
  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}

// ---------------------------------------------------------------------------------------------------------------
// Jump: chapters + scrubber
// ---------------------------------------------------------------------------------------------------------------

JumpActivity::JumpActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, std::shared_ptr<Epub> epub,
                           const int currentTocIndex, const float currentPercent, SeekInfo seek, MarkHandler onMark)
    : Activity("Jump", renderer, mappedInput),
      epub(std::move(epub)),
      seek(std::move(seek)),
      onMark(std::move(onMark)),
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
  int x = 0;
  int y = 0;
  // Holding Return goes to the bookmark; its release is not a tap.
  if (mappedInput.isScreenTouchLongPress(x, y, kHoldMs) && hit(buttons, x, y) == kReturn) {
    if (!returnHeld && !seek.mark.empty()) {
      mappedInput.suppressCurrentTouchContact();
      finishWith(*this, SkerbPanelAction::GoToMark);
      return;
    }
    returnHeld = true;
    return;
  }
  if (returnHeld) {
    if (mappedInput.isScreenTouchHeld(x, y)) return;
    returnHeld = false;
    if (mappedInput.wasScreenTapped(x, y)) return;
  }
  const auto swipe = mappedInput.wasSwipe();
  if (swipe == MappedInputManager::SwipeDir::Up || swipe == MappedInputManager::SwipeDir::Down) {
    const int step = std::max(1, visibleRows - 1);
    const int maxTop = std::max(0, tocCount - visibleRows);
    topIndex = std::clamp(topIndex + (swipe == MappedInputManager::SwipeDir::Up ? step : -step), 0, maxTop);
    requestUpdate();
    return;
  }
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
  if (markMenuOpen && id != kMoveMark && id != kRemoveMark) {
    markMenuOpen = false;
    requestUpdate();
    return;
  }
  if (id == kMark) {
    if (seek.mark.empty()) {
      changeMark(MarkAction::Place);
    } else {
      markMenuOpen = true;
      requestUpdate();
    }
  } else if (id == kMoveMark) {
    changeMark(MarkAction::Place);
  } else if (id == kRemoveMark) {
    changeMark(MarkAction::Remove);
  } else if (id == kClose) {
    finishWith(*this, SkerbPanelAction::None);
  } else if (id == kReturn && !seek.returnTo.empty()) {
    finishWith(*this, SkerbPanelAction::BackToPage);
  } else if (id == kNotes && notesTocIndex >= 0) {
    finishWith(*this, SkerbPanelAction::Notes, static_cast<float>(bookNumber), notesTocIndex);
  } else if (id == kGo) {
    finishWith(*this, SkerbPanelAction::Percent, targetPercent);
  } else if (id >= kRowBase) {
    finishWith(*this, SkerbPanelAction::Chapter, -1.0f, id - kRowBase);
  }
}

void JumpActivity::changeMark(const MarkAction action) {
  markMenuOpen = false;
  if (onMark) seek = onMark(action);
  requestUpdate();
}

// Keys along the top: Back, then Return with where it leads beside it, and the bookmark. Returns the y below them.
int JumpActivity::drawHeader() {
  constexpr int kTop = 12;
  const int w = renderer.getScreenWidth();
  const auto key = [&](const skerb_style::Icon& icon, const int x, const Id id) {
    SkerbStyle::drawIcon(renderer, icon, x, kTop);
    buttons.push_back({Rect{x - 8, 0, icon.w + 16, kTop + icon.h + 8}, id});
  };
  const int markX = w - kSide - skerbie03::Mark.w;
  key(skerbie03::Back, kSide, kClose);
  key(seek.mark.empty() ? skerbie03::Mark : skerbie03::Marked, markX, kMark);
  const int bottom = kTop + skerbie03::Back.h + 10;
  if (!seek.returnTo.empty() || !seek.mark.empty()) {
    const int returnX = kSide + skerbie03::Back.w + kGap;
    const int textX = returnX + skerbie03::Return.w + 8;
    const int textW = markX - kGap - textX;
    const int lineH = renderer.getLineHeight(UI_10_FONT_ID);
    SkerbStyle::drawIcon(renderer, skerbie03::Return, returnX, kTop);
    buttons.push_back({Rect{returnX, 0, markX - kGap - returnX, bottom}, kReturn});
    // First line: a tap. Second line: a hold, when a bookmark is placed.
    std::string lines[2];
    int count = 0;
    if (!seek.returnTo.empty()) lines[count++] = seek.returnTo;
    if (!seek.mark.empty()) lines[count++] = std::string(tr(STR_SKERB_SEEK_HOLD)) + " " + seek.mark;
    int y = kTop + (skerbie03::Return.h - count * lineH) / 2;
    for (int i = 0; i < count; ++i, y += lineH) {
      renderer.drawText(UI_10_FONT_ID, textX, y,
                        renderer.truncatedText(UI_10_FONT_ID, lines[i].c_str(), textW).c_str());
    }
  }
  renderer.fillRect(kSide, bottom, w - 2 * kSide, 2, true);
  return bottom + 2;
}

void JumpActivity::render(RenderLock&&) {
  const int w = renderer.getScreenWidth();
  const int h = renderer.getScreenHeight();
  const int innerW = w - 2 * kSide;
  buttons.clear();
  renderer.clearScreen();
  const int headerBottom = drawHeader();

  // Scrubber at the bottom: tap or drag anywhere on the bar, then Go.
  const int goH = kButtonH;
  const int goY = h - kSide - goH;
  const int barY = goY - 64;
  scrubber = Rect{kSide, barY - 12, innerW, 56};
  renderer.drawRect(kSide, barY, innerW, 32, 2, true);
  renderer.fillRect(kSide + 4, barY + 4, static_cast<int>((innerW - 8) * targetPercent / 100.0f), 24, true);
  char go[32];
  snprintf(go, sizeof(go), tr(STR_GO_TO_PERCENT_FORMAT), static_cast<int>(targetPercent + 0.5f));
  Rect goRect{kSide, goY, innerW, goH};
  if (notesTocIndex >= 0) {
    const Rect notesRect{kSide, goY, 110, goH};
    drawButton(renderer, notesRect, tr(STR_SKERB_BOOK_NOTES));
    buttons.push_back({notesRect, kNotes});
    goRect.x += notesRect.width + kGap;
    goRect.width -= notesRect.width + kGap;
  }
  drawButton(renderer, goRect, go, true);
  buttons.push_back({goRect, kGo});

  // Chapters between the header and the scrubber.
  constexpr int kRowH = 48;
  const int listTop = headerBottom + 8;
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
  if (markMenuOpen) {
    // Under the bookmark key: move it to the page being read, or take it away.
    constexpr int kMenuW = 220;
    const Rect menu{w - kSide - kMenuW, headerBottom - 2, kMenuW, 2 * kButtonH + 3 * kGap};
    renderer.fillRect(menu.x, menu.y, menu.width, menu.height, false);
    renderer.drawRect(menu.x, menu.y, menu.width, menu.height, 2, true);
    const Rect move{menu.x + kGap, menu.y + kGap, menu.width - 2 * kGap, kButtonH};
    const Rect remove{move.x, move.y + kButtonH + kGap, move.width, kButtonH};
    drawButton(renderer, move, tr(STR_SKERB_SEEK_MOVE_HERE));
    drawButton(renderer, remove, tr(STR_SKERB_SEEK_REMOVE));
    // In front of the rows underneath.
    buttons.insert(buttons.begin(), {{move, kMoveMark}, {remove, kRemoveMark}});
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
    y += renderer.getLineHeight(UI_10_FONT_ID) + 18;
  }
  // The description the book file carries, as much as fits.
  const int lineH = renderer.getLineHeight(UI_10_FONT_ID);
  int room = (renderer.getScreenHeight() - kSide - y) / lineH;
  for (size_t start = 0; start < description.size() && room > 0;) {
    const size_t end = std::min(description.find('\n', start), description.size());
    const auto lines =
        renderer.wrappedText(UI_10_FONT_ID, description.substr(start, end - start).c_str(), innerW, room);
    for (const auto& line : lines) {
      renderer.drawText(UI_10_FONT_ID, kSide, y, line.c_str());
      y += lineH;
    }
    room -= static_cast<int>(lines.size()) + 1;
    y += lineH / 2;
    start = end + 1;
  }
  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}
