#include "ShelvesActivity.h"

#include <Arduino.h>
#include <GfxRenderer.h>
#include <I18n.h>
#include <LibraryBuilder.h>
#include <LibraryIndexFile.h>
#include <LibraryText.h>
#include <Logging.h>
#include <Memory.h>

#include <algorithm>
#include <cstdio>
#include <utility>

#include "MappedInputManager.h"
#include "activities/library/LibraryActivity.h"
#include "components/TouchHeaderBackButton.h"
#include "components/UITheme.h"
#include "components/UIThemeTokens.h"
#include "components/UiAppHelpers.h"
#include "fontIds.h"

namespace fui = freeink::ui;

ShelvesActivity::ShelvesActivity(GfxRenderer& renderer, MappedInputManager& mappedInput)
    : Activity("Shelves", renderer, mappedInput), uiTarget(makeUiTarget(renderer)), app(uiTarget, uiTarget.deviceContext()) {}

void ShelvesActivity::onEnter() {
  Activity::onEnter();
  renderer.setOrientation(GfxRenderer::Orientation::Portrait);
  app.setDevice(uiTarget.deviceContext());
  applySharedUiTheme(app, uiTarget);
  app.on(ACTION_ROW, &ShelvesActivity::onRowEvent, this);
  app.setScreen(&ShelvesActivity::shelvesScreen, this);
  showMode(Mode::Top, topSelection);
}

void ShelvesActivity::onExit() {
  uiItems.clear();
  groups.clear();
  groups.shrink_to_fit();
  Activity::onExit();
}

int ShelvesActivity::rowCountForMode() const {
  return mode == Mode::Top ? TOP_ROW_COUNT : static_cast<int>(groups.size());
}

const char* ShelvesActivity::titleForMode() const {
  switch (mode) {
    case Mode::Top:
      return tr(STR_SHELVES);
    case Mode::Authors:
      return tr(STR_SHELF_AUTHORS);
    case Mode::Series:
      return tr(STR_SHELF_SERIES);
  }
  return tr(STR_SHELVES);
}

// Distinct authors or series, in the index's own author or series order. The
// permutation keeps equal keys adjacent, so one streaming pass with a single
// "previous" value finds every group without sorting in RAM.
bool ShelvesActivity::loadGroups(const Mode groupMode) {
  groups.clear();
  library::LibraryIndexFile index;
  if (!index.open(library::libraryIndexPath())) {
    LOG_ERR("SHELF", "Library index unavailable (%s)", library::clixValidityName(index.validity()));
    return false;
  }
  const bool authors = groupMode == Mode::Authors;
  const auto order = authors ? library::SortOrder::AuthorAsc : library::SortOrder::SeriesAsc;
  const uint16_t total = index.bookCount();
  std::string value;
  std::string folded;
  std::string previousFolded;
  value.reserve(UINT8_MAX);
  groups.reserve(64);
  bool hasPrevious = false;
  uint16_t runCount = 0;
  const auto closeRun = [&]() {
    if (!hasPrevious || groups.empty()) return;
    snprintf(groups.back().count, sizeof(groups.back().count), tr(STR_SHELF_BOOK_COUNT_FORMAT),
             static_cast<unsigned>(runCount));
  };
  for (uint16_t row = 0; row < total; ++row) {
    if ((row & 31) == 31) delay(1);
    const uint16_t ordinal = index.ordinalForRow(order, row);
    library::ClixRecord record{};
    if (ordinal == UINT16_MAX || !index.readRecord(ordinal, record) ||
        !(authors ? index.readAuthor(record, value) : index.readSeries(record, value))) {
      LOG_ERR("SHELF", "Cannot read Library row %u", static_cast<unsigned>(row));
      index.close();
      return false;
    }
    // Books outside any series do not form a "series" of their own.
    if (!authors && value.empty()) continue;
    library::foldInto(value, folded);
    if (hasPrevious && folded == previousFolded) {
      runCount++;
      continue;
    }
    closeRun();
    if (groups.size() >= MAX_GROUPS) {
      LOG_INF("SHELF", "Group list capped at %u", static_cast<unsigned>(MAX_GROUPS));
      hasPrevious = false;
      break;
    }
    Group group;
    group.name = value;
    group.count[0] = '\0';
    groups.push_back(std::move(group));
    previousFolded = folded;
    hasPrevious = true;
    runCount = 1;
  }
  closeRun();
  index.close();
  return true;
}

void ShelvesActivity::rebuildItems() {
  uiItems.clear();
  if (mode == Mode::Top) {
    static constexpr StrId labels[TOP_ROW_COUNT] = {StrId::STR_SHELF_READING, StrId::STR_SHELF_UNREAD,
                                                    StrId::STR_SHELF_FINISHED, StrId::STR_SHELF_AUTHORS,
                                                    StrId::STR_SHELF_SERIES, StrId::STR_SHELF_ALL_BOOKS};
    uiItems.reserve(TOP_ROW_COUNT);
    for (int16_t i = 0; i < TOP_ROW_COUNT; ++i) {
      fui::ListItem item;
      item.label = I18N.get(labels[i]);
      item.actionValue = i;
      item.value = (i == RowAuthors || i == RowSeries) ? ">" : nullptr;
      uiItems.push_back(item);
    }
    return;
  }
  uiItems.reserve(groups.size());
  for (size_t i = 0; i < groups.size(); ++i) {
    fui::ListItem item;
    item.label = groups[i].name.empty() ? tr(STR_SHELF_UNKNOWN_AUTHOR) : groups[i].name.c_str();
    item.value = groups[i].count;
    item.actionValue = static_cast<int16_t>(i);
    uiItems.push_back(item);
  }
}

void ShelvesActivity::showMode(const Mode next, const int selected) {
  mode = next;
  showEmpty = false;
  if (mode != Mode::Top) {
    if (!loadGroups(mode)) {
      // No usable index yet: All Books builds it, then the shelf works next time.
      mode = Mode::Top;
      openAllBooks();
      return;
    }
    showEmpty = groups.empty();
  } else {
    groups.clear();
  }
  rebuildItems();
  const int count = rowCountForMode();
  selectedIndex = count > 0 ? std::min(std::max(selected, 0), count - 1) : 0;
  topIndex = 0;
  uiReady = false;
  requestUpdate();
}

void ShelvesActivity::openScope(LibraryScope scope) {
  auto library = makeUniqueNoThrow<LibraryActivity>(renderer, mappedInput, std::move(scope));
  if (!library) {
    LOG_ERR("SHELF", "Cannot allocate shelf Library");
    return;
  }
  startActivityForResult(std::move(library), [](const ActivityResult&) {});
}

void ShelvesActivity::openAllBooks() { openScope(LibraryScope{}); }

void ShelvesActivity::activateRow(const int row) {
  if (row < 0 || row >= rowCountForMode()) return;
  if (mode == Mode::Top) {
    topSelection = row;
    LibraryScope scope;
    switch (row) {
      case RowReading:
        scope.kind = LibraryScope::Kind::Reading;
        scope.title = tr(STR_SHELF_READING);
        break;
      case RowUnread:
        scope.kind = LibraryScope::Kind::Unread;
        scope.title = tr(STR_SHELF_UNREAD);
        break;
      case RowFinished:
        scope.kind = LibraryScope::Kind::Finished;
        scope.title = tr(STR_SHELF_FINISHED);
        break;
      case RowAuthors:
        showMode(Mode::Authors);
        return;
      case RowSeries:
        showMode(Mode::Series);
        return;
      default:
        openAllBooks();
        return;
    }
    openScope(std::move(scope));
    return;
  }
  const Group& group = groups[static_cast<size_t>(row)];
  LibraryScope scope;
  scope.kind = mode == Mode::Authors ? LibraryScope::Kind::Author : LibraryScope::Kind::Series;
  scope.value = group.name;
  scope.title = group.name.empty() ? tr(STR_SHELF_UNKNOWN_AUTHOR) : group.name;
  selectedIndex = row;
  openScope(std::move(scope));
}

void ShelvesActivity::onRowEvent(const fui::ActionEvent& event, void* user) {
  auto* self = static_cast<ShelvesActivity*>(user);
  self->app.clearTapFlash();
  self->activateRow(event.value);
}

void ShelvesActivity::shelvesScreen(UiApp::ScreenType& screen, void* user) {
  static_cast<ShelvesActivity*>(user)->buildScreen(screen);
}

void ShelvesActivity::buildScreen(UiApp::ScreenType& screen) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  setUiContentMargin(
      screen, renderer,
      fui::Insets{
          static_cast<int16_t>(TouchHeaderBackButton::contentTop(renderer, mappedInput) + metrics.verticalSpacing), 0,
          static_cast<int16_t>(UITheme::getButtonHintsReserve(renderer) + metrics.verticalSpacing), 0});
  if (uiItems.empty()) return;
  fui::ListProps props;
  props.items = uiItems.data();
  props.count = static_cast<uint16_t>(uiItems.size());
  props.selectedIndex = mappedInput.hasTouchHardware() ? static_cast<int16_t>(-1) : static_cast<int16_t>(selectedIndex);
  props.action = ACTION_ROW;
  props.inputMask = fui::InputTouch;
  props.labelText = screen.theme().bodyText;
  props.labelText.maxLines = 1;
  const auto rows = configureUiList(props, screen.theme(), screen.body());
  visibleRows = rows > 0 ? rows : 1;
  topIndex = scrollListBy(topIndex, 0, visibleRows, static_cast<int>(uiItems.size()));
  props.topIndex = static_cast<uint16_t>(topIndex);
  screen.list(props);
}

void ShelvesActivity::loop() {
  const bool back = TouchHeaderBackButton::wasTapped(mappedInput, renderer) ||
                    mappedInput.wasReleased(MappedInputManager::Button::Back);
  if (back) {
    if (mode == Mode::Top) {
      onGoHome();
    } else {
      showMode(Mode::Top, topSelection);
    }
    return;
  }

  if (uiReady) {
    const fui::InputSnapshot snap = touchSnapshotFrom(mappedInput);
    if (snap.touchPressed || snap.touchReleased) {
      const auto event = app.route(snap);
      if (app.invalidated()) requestUpdate();
      if (event) return;
    }
  }

  const int count = rowCountForMode();
  const auto swipe = mappedInput.wasSwipe();
  if (swipe == MappedInputManager::SwipeDir::Up || swipe == MappedInputManager::SwipeDir::Down) {
    const int delta = swipe == MappedInputManager::SwipeDir::Up ? visibleRows : -visibleRows;
    const int next = scrollListBy(topIndex, delta, visibleRows, count);
    if (next != topIndex) {
      topIndex = next;
      requestUpdate();
    }
    return;
  }

  if (mappedInput.wasReleased(MappedInputManager::Button::Confirm)) {
    activateRow(selectedIndex);
    return;
  }
  const bool prev = mappedInput.wasReleased(MappedInputManager::Button::Up) ||
                    mappedInput.wasReleased(MappedInputManager::Button::Left);
  const bool next = mappedInput.wasReleased(MappedInputManager::Button::Down) ||
                    mappedInput.wasReleased(MappedInputManager::Button::Right);
  if (prev && selectedIndex > 0) {
    selectedIndex--;
    topIndex = followListSelection(selectedIndex, topIndex, visibleRows, count);
    requestUpdate();
  } else if (next && selectedIndex < count - 1) {
    selectedIndex++;
    topIndex = followListSelection(selectedIndex, topIndex, visibleRows, count);
    requestUpdate();
  }
}

void ShelvesActivity::render(RenderLock&&) {
  renderer.clearScreen();
  const Rect header = TouchHeaderBackButton::headerRect(renderer, mappedInput);
  if (mappedInput.hasTouchHardware()) {
    TouchHeaderBackButton::draw(renderer, uiTarget, header, titleForMode(), true);
  } else {
    GUI.drawHeader(renderer, header, titleForMode());
  }
  uiReady = false;
  renderUiApp(app, uiTarget);
  uiReady = true;
  if (showEmpty) {
    renderer.drawCenteredText(UI_10_FONT_ID, renderer.getScreenHeight() / 2, tr(STR_SHELF_EMPTY));
  }
  const auto labels = mappedInput.mapLabels(
      mappedInput.withBackArrow(mode == Mode::Top ? tr(STR_HOME) : tr(STR_BACK)), tr(STR_OPEN), tr(STR_DIR_UP),
      tr(STR_DIR_DOWN));
  GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}
