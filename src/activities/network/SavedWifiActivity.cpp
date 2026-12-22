#include "SavedWifiActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>
#include <Logging.h>

#include <algorithm>

#include "MappedInputManager.h"
#include "components/TouchHeaderBackButton.h"
#include "components/UITheme.h"
#include "components/icons/SkerbieRadios.h"
#include "components/themes/skerb/SkerbStyle.h"
#include "components/themes/skerb/SkerbTheme.h"
#include "fontIds.h"

namespace {
constexpr int kSide = 16;
constexpr int kGap = 10;
constexpr int kRowH = 68;  // all 8 rows fit an 800 px tall screen
}  // namespace

SavedWifiActivity::SavedWifiActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, const bool canJoin)
    : Activity("SavedWifi", renderer, mappedInput), canJoin(canJoin) {}

void SavedWifiActivity::onEnter() {
  Activity::onEnter();
  reload();
  requestUpdate();
}

void SavedWifiActivity::reload() {
  RenderLock lock(*this);
  networks = WIFI_STORE.getCredentialSummaries();
  selected = std::clamp(selected, 0, std::max(0, static_cast<int>(networks.size()) - 1));
}

void SavedWifiActivity::cancel() {
  ActivityResult result;
  result.isCancelled = true;
  setResult(std::move(result));
  finish();
}

Rect SavedWifiActivity::rowRect(const int index) const {
  const Rect safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);
  const int top = TouchHeaderBackButton::contentTop(renderer, mappedInput) + kGap;
  return Rect{safe.x + kSide, top + index * (kRowH + kGap), safe.width - 2 * kSide, kRowH};
}

void SavedWifiActivity::openOptions(const int index) {
  if (index < 0 || index >= static_cast<int>(networks.size())) return;
  selected = index;
  const std::string ssid = networks[index].ssid;
  enum class Choice : uint8_t { Join, JoinFirst, Forget, Cancel };
  Choice choices[3];
  const char* labels[3];
  int count = 0;
  if (canJoin) {
    choices[count] = Choice::Join;
    labels[count++] = tr(STR_SKERB_SAVED_WIFI_JOIN);
  } else if (!networks[index].isLastConnected) {
    choices[count] = Choice::JoinFirst;
    labels[count++] = tr(STR_SKERB_SAVED_WIFI_JOIN_FIRST);
  }
  choices[count] = Choice::Forget;
  labels[count++] = tr(STR_FORGET_BUTTON);
  choices[count] = Choice::Cancel;
  labels[count++] = tr(STR_CANCEL);
  const Choice c0 = choices[0];
  const Choice c1 = choices[1];
  popup.show(ssid.c_str(), labels, count, 0, [this, ssid, c0, c1](const int picked) {
    const Choice choice = picked == 0 ? c0 : picked == 1 ? c1 : Choice::Cancel;
    switch (choice) {
      case Choice::Join:
        setResult(WifiResult{false, ssid, {}});
        finish();
        return;
      case Choice::JoinFirst:
        WIFI_STORE.setLastConnectedSsid(ssid);
        break;
      case Choice::Forget:
        if (!WIFI_STORE.removeCredential(ssid)) LOG_ERR("WIFI", "Could not forget %s", ssid.c_str());
        break;
      case Choice::Cancel:
        break;
    }
    reload();
    requestUpdate();
  });
  requestUpdate();
}

void SavedWifiActivity::loop() {
  if (popup.isActive()) {
    popup.handleInput(mappedInput, [this] { requestUpdate(); });
    return;
  }
  if (TouchHeaderBackButton::wasTapped(mappedInput, renderer)) {
    cancel();
    return;
  }
  if (mappedInput.wasPressed(MappedInputManager::Button::Back)) {
    mappedInput.suppressNextBackRelease();
    cancel();
    return;
  }
  const int count = static_cast<int>(networks.size());
  if (count == 0) return;

  int x = 0;
  int y = 0;
  if (mappedInput.wasScreenTapped(x, y)) {
    for (int i = 0; i < count; ++i) {
      const Rect r = rowRect(i);
      if (x >= r.x && x < r.x + r.width && y >= r.y && y < r.y + r.height) {
        openOptions(i);
        return;
      }
    }
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    openOptions(selected);
    return;
  }
  const auto select = [this](const int index) {
    selected = index;
    requestUpdate();
  };
  buttonNavigator.onNext([&] { select(ButtonNavigator::nextIndex(selected, count)); });
  buttonNavigator.onPrevious([&] { select(ButtonNavigator::previousIndex(selected, count)); });
}

void SavedWifiActivity::render(RenderLock&&) {
  if (popup.processRender(renderer, mappedInput)) return;

  renderer.clearScreen();
  const Rect header = TouchHeaderBackButton::headerRect(renderer, mappedInput);
  if (mappedInput.hasTouchHardware()) {
    TouchHeaderBackButton::draw(renderer, header, tr(STR_SKERB_SAVED_WIFI), false);
  } else {
    GUI.drawHeader(renderer, header, tr(STR_SKERB_SAVED_WIFI));
  }

  if (networks.empty()) {
    const Rect safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);
    const auto& icon = skerbie_art::SavedWifi48;
    const int middle = safe.y + safe.height / 2;
    SkerbStyle::drawIcon(renderer, icon, safe.x + (safe.width - icon.w) / 2, middle - icon.h - 12);
    UITheme::drawCenteredText(renderer, safe, UI_12_FONT_ID, middle + 12, tr(STR_SKERB_SAVED_WIFI_NONE));
  }

  const bool showSelection = !mappedInput.hasTouchHardware();
  const int nameH = renderer.getLineHeight(UI_12_FONT_ID);
  const int noteH = renderer.getLineHeight(UI_10_FONT_ID);
  for (int i = 0; i < static_cast<int>(networks.size()); ++i) {
    const Rect r = rowRect(i);
    const bool filled = showSelection && i == selected;
    SkerbTheme::drawPixelButton(renderer, r.x, r.y, r.width, r.height, filled);
    // The one that is tried first says so; there is no point in repeating "saved" on the others.
    const bool first = networks[i].isLastConnected;
    const int contentH = nameH + (first ? noteH : 0);
    const int textY = r.y + (r.height - contentH) / 2;
    const std::string name =
        renderer.truncatedText(UI_12_FONT_ID, networks[i].ssid.c_str(), r.width - 40, EpdFontFamily::BOLD);
    renderer.drawText(UI_12_FONT_ID, r.x + 20, textY, name.c_str(), !filled, EpdFontFamily::BOLD);
    if (first) {
      renderer.drawText(UI_10_FONT_ID, r.x + 20, textY + nameH, tr(STR_SKERB_SAVED_WIFI_FIRST), !filled);
    }
  }

  const auto labels =
      mappedInput.mapLabels(mappedInput.withBackArrow(tr(STR_BACK)), tr(STR_SELECT), tr(STR_DIR_UP), tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  renderer.displayBuffer();
}
