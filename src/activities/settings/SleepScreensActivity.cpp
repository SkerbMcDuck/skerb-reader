#include "SleepScreensActivity.h"

#include <Bitmap.h>
#include <FsHelpers.h>
#include <GfxRenderer.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Logging.h>
#include <Memory.h>

#include <algorithm>
#include <cstdio>
#include <utility>

#include "CrossPointSettings.h"
#include "CrossPointState.h"
#include "MappedInputManager.h"
#include "activities/ActivityManager.h"
#include "activities/util/ConfirmationActivity.h"
#include "components/TouchHeaderBackButton.h"
#include "components/UITheme.h"
#include "fontIds.h"

namespace {
constexpr int kSide = 16;
constexpr int kGap = 10;
constexpr int kControlsH = 38;
constexpr int kLabelH = 22;
constexpr int kBarH = 40;
constexpr unsigned long kHoldMs = 700;

std::string joinPath(const std::string& dir, const std::string& name) {
  std::string path = dir;
  if (path.empty() || path.back() != '/') path.push_back('/');
  path += name;
  return path;
}

void drawButton(const GfxRenderer& renderer, int x, int y, int w, int h, const char* label, bool filled) {
  if (filled) {
    renderer.fillRect(x, y, w, h, true);
  } else {
    renderer.drawRect(x, y, w, h, 2, true);
  }
  const int font = UI_10_FONT_ID;
  const int tw = renderer.getTextWidth(font, label, EpdFontFamily::BOLD);
  renderer.drawText(font, x + (w - tw) / 2, y + (h - renderer.getLineHeight(font)) / 2, label, !filled,
                    EpdFontFamily::BOLD);
}
}  // namespace

SleepScreensActivity::SleepScreensActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : Activity("SleepScreens", renderer, mappedInput) {}

void SleepScreensActivity::onEnter() {
  Activity::onEnter();
  reload();
  selected = 0;
  requestUpdate(true);
}

void SleepScreensActivity::reload() {
  if (!SleepQueue::resolveFolder(folder)) {
    LOG_ERR("SLPUI", "No sleep folder");
    entries.clear();
    return;
  }
  SleepQueue::load(folder, entries, mode);
  if (selected >= static_cast<int>(entries.size())) selected = std::max(0, static_cast<int>(entries.size()) - 1);
}

void SleepScreensActivity::persist() {
  if (!SleepQueue::save(folder, entries, mode)) LOG_ERR("SLPUI", "Could not save sleep queue");
}

// Any change on this page means "use my images": switch a non-image sleep mode to Wallpaper and drop a single
// pinned image, which would otherwise override the queue.
void SleepScreensActivity::markSleepImagesInUse() {
  const auto current = static_cast<CrossPointSettings::SLEEP_SCREEN_MODE>(SETTINGS.sleepScreen);
  if (current != CrossPointSettings::CUSTOM && current != CrossPointSettings::COVER_CUSTOM &&
      current != CrossPointSettings::OVERLAY) {
    SETTINGS.sleepScreen = CrossPointSettings::CUSTOM;
    SETTINGS.saveToFile();
  }
  if (!APP_STATE.favoriteSleepImagePath.empty()) {
    APP_STATE.favoriteSleepImagePath.clear();
    APP_STATE.saveToFile();
  }
}

void SleepScreensActivity::select(const int index) {
  if (entries.empty()) return;
  const int clamped = std::clamp(index, 0, static_cast<int>(entries.size()) - 1);
  if (clamped == selected) return;
  selected = clamped;
  requestUpdate();
}

void SleepScreensActivity::toggleSelected() {
  if (entries.empty()) return;
  if (!SleepQueue::setOn(folder, entries[selected], !entries[selected].on)) return;
  markSleepImagesInUse();
  // Keep the image where it is on screen (now hatched) so several can be toggled in a row; the saved queue only
  // lists on images, and the next visit shows off images after the on ones.
  persist();
  requestUpdate();
}

void SleepScreensActivity::moveSelected(const int delta) {
  if (entries.empty() || !entries[selected].on) return;
  const int target = selected + delta;
  if (target < 0 || target >= static_cast<int>(entries.size()) || !entries[target].on) return;
  std::swap(entries[selected], entries[target]);
  selected = target;
  markSleepImagesInUse();
  persist();
  requestUpdate();
}

void SleepScreensActivity::confirmDeleteSelected() {
  if (entries.empty()) return;
  const std::string name = entries[selected].name;
  startActivityForResult(
      makeUniqueNoThrow<ConfirmationActivity>(renderer, mappedInput, tr(STR_DELETE), name),
      [this](const ActivityResult& result) {
        if (!result.isCancelled && !entries.empty() && SleepQueue::remove(folder, entries[selected])) {
          entries.erase(entries.begin() + selected);
          persist();
          if (selected >= static_cast<int>(entries.size())) selected = std::max(0, selected - 1);
        }
        requestUpdate();
      });
}

void SleepScreensActivity::openActions() {
  if (entries.empty()) return;
  const auto& entry = entries[selected];
  const char* options[4] = {entry.on ? tr(STR_SLEEP_TURN_OFF) : tr(STR_SLEEP_TURN_ON), tr(STR_SLEEP_MOVE_EARLIER),
                            tr(STR_SLEEP_MOVE_LATER), tr(STR_DELETE)};
  // Off images are not in the queue, so they cannot move.
  const int count = entry.on ? 4 : 2;
  if (!entry.on) options[1] = tr(STR_DELETE);
  actionPopup.show(entry.name.c_str(), options, count, 0, [this, on = entry.on](const int choice) {
    if (choice == 0) {
      toggleSelected();
    } else if (!on || choice == 3) {
      confirmDeleteSelected();
    } else {
      moveSelected(choice == 1 ? -1 : 1);
    }
  });
  requestUpdate();
}

void SleepScreensActivity::setMode(const SleepQueue::Mode newMode) {
  if (mode == newMode) return;
  mode = newMode;
  markSleepImagesInUse();
  persist();
  requestUpdate();
}

void SleepScreensActivity::shuffleQueue() {
  SleepQueue::shuffle(entries);
  markSleepImagesInUse();
  persist();
  requestUpdate();
}

void SleepScreensActivity::openAdd() {
  // Adding uses the file browser: open any BMP and choose Add to Sleep Screens. Screenshots are the usual source.
  activityManager.goToFileBrowser(Storage.exists("/screenshots") ? "/screenshots" : "/");
}

SleepScreensActivity::Layout SleepScreensActivity::computeLayout() const {
  Layout l;
  const int screenW = renderer.getScreenWidth();
  const int screenH = renderer.getScreenHeight();
  l.top = TouchHeaderBackButton::contentTop(renderer, mappedInput);
  l.controlsY = l.top + 8;
  l.controlsH = kControlsH;
  l.sideX = kSide;
  const int innerW = screenW - 2 * kSide;
  l.addW = 76;
  l.shuffleW = 96;
  const int segW = innerW - l.addW - l.shuffleW - 2 * 8;
  l.randomX = kSide;
  l.randomW = segW / 2;
  l.orderX = l.randomX + l.randomW;
  l.orderW = segW - l.randomW;
  l.shuffleX = l.orderX + l.orderW + 8;
  l.addX = l.shuffleX + l.shuffleW + 8;
  l.gap = kGap;
  l.gridY = l.controlsY + l.controlsH + 12;
  l.thumbW = (innerW - (COLUMNS - 1) * kGap) / COLUMNS;
  const int hintsH = 44;
  l.barY = screenH - hintsH - kBarH - 8;
  const int gridH = l.barY - 8 - l.gridY;
  l.thumbH = (gridH - (ROWS - 1) * kGap) / ROWS - kLabelH;
  return l;
}

void SleepScreensActivity::drawThumb(const int index, const int x, const int y, const int w, const int h) const {
  const auto& entry = entries[index];
  bool drawn = false;
  if (FsHelpers::hasBmpExtension(entry.name)) {
    const std::string path = joinPath(entry.on ? folder : SleepQueue::offFolder(folder), entry.name);
    HalFile file;
    if (Storage.openFileForRead("SLPUI", path, file)) {
      Bitmap bitmap(file);
      if (bitmap.parseHeaders() == BmpReaderError::Ok) {
        // Fit inside the tile, centered; sleep images are usually screen-shaped so this fills it.
        const float scale =
            std::min(static_cast<float>(w) / bitmap.getWidth(), static_cast<float>(h) / bitmap.getHeight());
        const int dw = std::max(1, static_cast<int>(bitmap.getWidth() * scale));
        const int dh = std::max(1, static_cast<int>(bitmap.getHeight() * scale));
        renderer.drawBitmap(bitmap, x + (w - dw) / 2, y + (h - dh) / 2, dw, dh);
        drawn = true;
      }
      file.close();
    }
  }
  if (!drawn) {
    const char* label = FsHelpers::hasPngExtension(entry.name) ? "PNG" : "?";
    const int tw = renderer.getTextWidth(UI_10_FONT_ID, label, EpdFontFamily::BOLD);
    renderer.drawText(UI_10_FONT_ID, x + (w - tw) / 2, y + h / 2 - 8, label, true, EpdFontFamily::BOLD);
  }
  if (!entry.on) {
    // Hatch the tile so off images read as "out" at a glance, with an OFF label on a white chip.
    for (int d = -h; d < w; d += 8) {
      const int x0 = x + std::max(0, d);
      const int y0 = y + std::max(0, -d);
      const int len = std::min(w - std::max(0, d), h - std::max(0, -d));
      for (int i = 0; i < len; ++i) renderer.drawPixel(x0 + i, y0 + i, true);
    }
    const char* off = tr(STR_SLEEP_OFF);
    const int tw = renderer.getTextWidth(UI_10_FONT_ID, off, EpdFontFamily::BOLD);
    const int chipW = tw + 16;
    const int chipH = renderer.getLineHeight(UI_10_FONT_ID) + 6;
    const int cx = x + (w - chipW) / 2;
    const int cy = y + (h - chipH) / 2;
    renderer.fillRect(cx, cy, chipW, chipH, false);
    renderer.drawRect(cx, cy, chipW, chipH, 2, true);
    renderer.drawText(UI_10_FONT_ID, cx + 8, cy + 3, off, true, EpdFontFamily::BOLD);
  }
}

void SleepScreensActivity::render(RenderLock&&) {
  if (actionPopup.processRender(renderer, mappedInput)) return;
  renderer.clearScreen();

  const int onCount =
      static_cast<int>(std::count_if(entries.begin(), entries.end(), [](const SleepQueue::Entry& e) { return e.on; }));
  char subtitle[40];
  snprintf(subtitle, sizeof(subtitle), tr(STR_SLEEP_ON_COUNT_FORMAT), onCount, static_cast<int>(entries.size()));
  const auto header = TouchHeaderBackButton::headerRect(renderer, mappedInput);
  if (mappedInput.hasTouchHardware()) {
    TouchHeaderBackButton::draw(renderer, header, tr(STR_SLEEP_SCREENS), false, 0, subtitle);
  } else {
    GUI.drawHeader(renderer, header, tr(STR_SLEEP_SCREENS), subtitle);
  }

  const Layout l = computeLayout();
  drawButton(renderer, l.randomX, l.controlsY, l.randomW, l.controlsH, tr(STR_SLEEP_RANDOM),
             mode == SleepQueue::Mode::Random);
  drawButton(renderer, l.orderX, l.controlsY, l.orderW, l.controlsH, tr(STR_SLEEP_IN_ORDER),
             mode == SleepQueue::Mode::InOrder);
  drawButton(renderer, l.shuffleX, l.controlsY, l.shuffleW, l.controlsH, tr(STR_SLEEP_SHUFFLE), false);
  drawButton(renderer, l.addX, l.controlsY, l.addW, l.controlsH, tr(STR_SLEEP_ADD), false);

  if (entries.empty()) {
    const auto lines =
        renderer.wrappedText(UI_10_FONT_ID, tr(STR_SLEEP_EMPTY), renderer.getScreenWidth() - 2 * kSide, 4);
    int y = l.gridY + 40;
    for (const auto& line : lines) {
      renderer.drawText(UI_10_FONT_ID, kSide, y, line.c_str(), true);
      y += renderer.getLineHeight(UI_10_FONT_ID);
    }
  } else {
    const int pageStart = (selected / PAGE_SIZE) * PAGE_SIZE;
    for (int slot = 0; slot < PAGE_SIZE && pageStart + slot < static_cast<int>(entries.size()); ++slot) {
      const int index = pageStart + slot;
      const int col = slot % COLUMNS;
      const int row = slot / COLUMNS;
      const int x = l.sideX + col * (l.thumbW + l.gap);
      const int y = l.gridY + row * (l.thumbH + kLabelH + l.gap);
      drawThumb(index, x, y, l.thumbW, l.thumbH);
      const bool isSelected = index == selected;
      renderer.drawRect(x, y, l.thumbW, l.thumbH + kLabelH, isSelected ? 5 : 2, true);
      // Label strip: queue position for on images, a hollow dot for off ones.
      renderer.drawLine(x, y + l.thumbH, x + l.thumbW - 1, y + l.thumbH, true);
      char label[24];
      if (entries[index].on) {
        snprintf(label, sizeof(label), "#%d", index + 1);
      } else {
        snprintf(label, sizeof(label), "-");
      }
      renderer.drawText(SMALL_FONT_ID, x + 6, y + l.thumbH + (kLabelH - renderer.getLineHeight(SMALL_FONT_ID)) / 2,
                        label, true);
    }
    // Selected image name and state.
    const auto& entry = entries[selected];
    renderer.drawRect(l.sideX, l.barY, renderer.getScreenWidth() - 2 * kSide, kBarH, 2, true);
    const char* state = entry.on ? tr(STR_SLEEP_STATE_ON) : tr(STR_SLEEP_STATE_OFF);
    const int stateW = renderer.getTextWidth(UI_10_FONT_ID, state, EpdFontFamily::BOLD);
    const int textY = l.barY + (kBarH - renderer.getLineHeight(UI_10_FONT_ID)) / 2;
    const auto name =
        renderer.truncatedText(UI_10_FONT_ID, entry.name.c_str(), renderer.getScreenWidth() - 2 * kSide - stateW - 36);
    renderer.drawText(UI_10_FONT_ID, l.sideX + 10, textY, name.c_str(), true);
    renderer.drawText(UI_10_FONT_ID, renderer.getScreenWidth() - kSide - 10 - stateW, textY, state, true,
                      EpdFontFamily::BOLD);
  }

  const auto labels =
      mappedInput.mapLabels(mappedInput.withBackArrow(tr(STR_BACK)), entries.empty() ? "" : tr(STR_SLEEP_TOGGLE),
                            tr(STR_DIR_LEFT), tr(STR_DIR_RIGHT));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  renderer.displayBuffer();
}

void SleepScreensActivity::loop() {
  using Button = MappedInputManager::Button;
  if (actionPopup.handleInput(mappedInput, [this] { requestUpdate(); })) return;

  if (mappedInput.wasReleased(Button::Back) || TouchHeaderBackButton::wasTapped(mappedInput, renderer)) {
    finish();
    return;
  }

  // Hold Confirm for the Move / Delete menu; a short press toggles on/off.
  if (mappedInput.isPressed(Button::Confirm) && !confirmHoldHandled && mappedInput.getHeldTime() >= kHoldMs) {
    confirmHoldHandled = true;
    openActions();
    return;
  }
  if (mappedInput.wasReleased(Button::Confirm)) {
    if (confirmHoldHandled) {
      confirmHoldHandled = false;
    } else {
      toggleSelected();
    }
    return;
  }

  const Layout l = computeLayout();
  if (mappedInput.wasTapInRect(l.randomX, l.controlsY, l.randomW, l.controlsH)) {
    setMode(SleepQueue::Mode::Random);
    return;
  }
  if (mappedInput.wasTapInRect(l.orderX, l.controlsY, l.orderW, l.controlsH)) {
    setMode(SleepQueue::Mode::InOrder);
    return;
  }
  if (mappedInput.wasTapInRect(l.shuffleX, l.controlsY, l.shuffleW, l.controlsH)) {
    shuffleQueue();
    return;
  }
  if (mappedInput.wasTapInRect(l.addX, l.controlsY, l.addW, l.controlsH)) {
    openAdd();
    return;
  }
  const int pageStart = (selected / PAGE_SIZE) * PAGE_SIZE;
  for (int slot = 0; slot < PAGE_SIZE && pageStart + slot < static_cast<int>(entries.size()); ++slot) {
    const int x = l.sideX + (slot % COLUMNS) * (l.thumbW + l.gap);
    const int y = l.gridY + (slot / COLUMNS) * (l.thumbH + kLabelH + l.gap);
    if (mappedInput.wasTapInRect(x, y, l.thumbW, l.thumbH + kLabelH)) {
      selected = pageStart + slot;
      openActions();
      return;
    }
  }
  // Swipes page through the grid.
  const auto swipe = mappedInput.wasSwipe();
  if (swipe == MappedInputManager::SwipeDir::Left) {
    select(pageStart + PAGE_SIZE);
    return;
  }
  if (swipe == MappedInputManager::SwipeDir::Right) {
    select(pageStart - PAGE_SIZE);
    return;
  }

  if (mappedInput.wasReleased(Button::Left)) select(selected - 1);
  if (mappedInput.wasReleased(Button::Right)) select(selected + 1);
  if (mappedInput.wasReleased(Button::Up)) select(selected - COLUMNS);
  if (mappedInput.wasReleased(Button::Down)) select(selected + COLUMNS);
}
