#include "LetterJumpActivity.h"

#include <GfxRenderer.h>
#include <I18n.h>

#include <algorithm>

#include "MappedInputManager.h"
#include "components/TouchHeaderBackButton.h"
#include "components/UIScale.h"
#include "components/UITheme.h"
#include "fontIds.h"

namespace {
constexpr int kColumns = 5;
constexpr int kRows = (LetterJumpActivity::CELL_COUNT + kColumns - 1) / kColumns;
constexpr int kGap = 8;
constexpr int kSide = 16;

char cellLabel(const int cell) { return cell == 0 ? '#' : static_cast<char>('A' + cell - 1); }
}  // namespace

LetterJumpActivity::LetterJumpActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, uint32_t* choice)
    : Activity("LetterJump", renderer, mappedInput), choice(choice) {}

void LetterJumpActivity::onEnter() {
  Activity::onEnter();
  requestUpdate(true);
}

bool LetterJumpActivity::cellRect(const int cell, int& x, int& y, int& w, int& h) const {
  if (cell < 0 || cell >= CELL_COUNT) return false;
  const int width = renderer.getScreenWidth() - 2 * kSide;
  const int bottom = renderer.getScreenHeight() - kSide -
                     (mappedInput.hasTouchHardware() ? 0 : UITheme::getInstance().getMetrics().buttonHintsHeight);
  w = (width - (kColumns - 1) * kGap) / kColumns;
  h = std::min(w, (bottom - gridTop - (kRows - 1) * kGap) / kRows);
  x = kSide + (cell % kColumns) * (w + kGap);
  y = gridTop + (cell / kColumns) * (h + kGap);
  return true;
}

void LetterJumpActivity::pick(const int cell) {
  if (choice) *choice = cell == 0 ? 0u : static_cast<uint32_t>('a' + cell - 1);
  finish();
}

void LetterJumpActivity::loop() {
  using Button = MappedInputManager::Button;
  if (mappedInput.wasReleased(Button::Back) || TouchHeaderBackButton::wasTapped(mappedInput, renderer)) {
    finish();
    return;
  }
  for (int cell = 0; cell < CELL_COUNT; ++cell) {
    int x, y, w, h;
    if (cellRect(cell, x, y, w, h) && mappedInput.wasTapInRect(x, y, w, h)) {
      pick(cell);
      return;
    }
  }
  if (mappedInput.wasReleased(Button::Confirm)) {
    pick(selected);
    return;
  }
  int next = selected;
  if (mappedInput.wasReleased(Button::Right)) next = selected + 1;
  if (mappedInput.wasReleased(Button::Left)) next = selected - 1;
  if (mappedInput.wasReleased(Button::Down)) next = selected + kColumns;
  if (mappedInput.wasReleased(Button::Up)) next = selected - kColumns;
  if (next != selected) {
    selected = (next % CELL_COUNT + CELL_COUNT) % CELL_COUNT;
    requestUpdate();
  }
}

void LetterJumpActivity::render(RenderLock&&) {
  renderer.clearScreen();
  const auto header = TouchHeaderBackButton::headerRect(renderer, mappedInput);
  if (mappedInput.hasTouchHardware()) {
    TouchHeaderBackButton::draw(renderer, header, tr(STR_LIBRARY_JUMP_TO_LETTER), false);
  } else {
    GUI.drawHeader(renderer, header, tr(STR_LIBRARY_JUMP_TO_LETTER));
  }
  gridTop = header.y + header.height + kGap * 2;

  const int font = uiScaleSpec().titleFontId;
  for (int cell = 0; cell < CELL_COUNT; ++cell) {
    int x, y, w, h;
    if (!cellRect(cell, x, y, w, h)) continue;
    const bool isSelected = cell == selected && !mappedInput.hasTouchHardware();
    if (isSelected) {
      renderer.fillRect(x, y, w, h, true);
    } else {
      renderer.drawRect(x, y, w, h, 2, true);
    }
    const char label[2] = {cellLabel(cell), '\0'};
    const int textW = renderer.getTextWidth(font, label, EpdFontFamily::BOLD);
    renderer.drawText(font, x + (w - textW) / 2, y + (h - renderer.getLineHeight(font)) / 2, label, !isSelected,
                      EpdFontFamily::BOLD);
  }

  if (!mappedInput.hasTouchHardware()) {
    const auto labels = mappedInput.mapLabels(tr(STR_BACK), tr(STR_SELECT), "", "");
    GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  }
  renderer.displayBuffer();
}
