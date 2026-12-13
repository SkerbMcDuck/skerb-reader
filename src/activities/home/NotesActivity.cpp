#include "NotesActivity.h"

#include <GfxRenderer.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Logging.h>

#include <algorithm>
#include <cstdio>
#include <iterator>

#include "MappedInputManager.h"
#include "activities/ActivityResult.h"
#include "activities/util/ConfirmationActivity.h"
#include "activities/util/KeyboardEntryActivity.h"
#include "components/themes/skerb/SkerbTheme.h"
#include "fontIds.h"

namespace {
constexpr char kNotesDir[] = "/notes";
constexpr int kSide = 16;
constexpr int kButtonH = 52;
constexpr int kRowH = 56;
constexpr int kHeaderH = 68;
constexpr size_t kMaxNoteBytes = 16 * 1024;  // a jotting pad, not a word processor
constexpr unsigned long kHoldMs = 600;

bool inside(const Rect& r, const int x, const int y) {
  return x >= r.x && x < r.x + r.width && y >= r.y && y < r.y + r.height;
}

void drawButton(const GfxRenderer& renderer, const Rect& r, const char* label, const bool filled = false) {
  SkerbTheme::drawPixelButton(renderer, r.x, r.y, r.width, r.height, filled);
  const std::string text = renderer.truncatedText(UI_12_FONT_ID, label, r.width - 24);
  const int w = renderer.getTextWidth(UI_12_FONT_ID, text.c_str());
  const int h = renderer.getTextHeight(UI_12_FONT_ID);
  renderer.drawText(UI_12_FONT_ID, r.x + (r.width - w) / 2, r.y + (r.height - h) / 2, text.c_str(), !filled);
}

std::string notePath(const std::string& name) { return std::string(kNotesDir) + "/" + name; }

std::string displayName(const std::string& name) {
  const size_t dot = name.rfind('.');
  return dot == std::string::npos ? name : name.substr(0, dot);
}

// A file name from the first words of the note: letters, digits and spaces only.
std::string nameFromText(const std::string& text) {
  std::string out;
  for (const char c : text) {
    if (out.size() >= 28 || c == '\n') break;
    const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '-';
    if (ok && !(c == ' ' && (out.empty() || out.back() == ' '))) out.push_back(c);
  }
  while (!out.empty() && out.back() == ' ') out.pop_back();
  return out.empty() ? std::string("Note") : out;
}
}  // namespace

void NotesActivity::onEnter() {
  Activity::onEnter();
  Storage.ensureDirectoryExists(kNotesDir);
  loadList();
  requestUpdate();
}

void NotesActivity::loadList() {
  names.clear();
  for (const auto& file : Storage.listFiles(kNotesDir, 200)) {
    std::string name = file.c_str();
    const size_t slash = name.rfind('/');
    if (slash != std::string::npos) name = name.substr(slash + 1);
    if (name.empty() || name[0] == '.') continue;
    if (name.size() < 4 || name.compare(name.size() - 4, 4, ".txt") != 0) continue;
    names.push_back(std::move(name));
  }
  std::sort(names.begin(), names.end());
  listTop = 0;
}

void NotesActivity::openNote(const std::string& name) {
  openName = name;
  noteText.clear();
  if (!Storage.readFileToString("NOTE", notePath(name), kMaxNoteBytes, noteText)) noteText.clear();
  lines.clear();
  page = 0;
  requestUpdate();
}

void NotesActivity::closeNote() {
  openName.clear();
  noteText.clear();
  lines.clear();
  requestUpdate();
}

void NotesActivity::layoutNote() {
  lines.clear();
  const int maxWidth = renderer.getScreenWidth() - 2 * kSide;
  size_t start = 0;
  while (start <= noteText.size()) {
    size_t end = noteText.find('\n', start);
    if (end == std::string::npos) end = noteText.size();
    const std::string para = noteText.substr(start, end - start);
    if (para.empty()) {
      lines.emplace_back();
    } else {
      auto wrapped = renderer.wrappedText(UI_12_FONT_ID, para.c_str(), maxWidth, 400);
      lines.insert(lines.end(), std::make_move_iterator(wrapped.begin()), std::make_move_iterator(wrapped.end()));
    }
    start = end + 1;
  }
}

void NotesActivity::newNote() {
  auto keyboard = makeUniqueNoThrow<KeyboardEntryActivity>(renderer, mappedInput, tr(STR_NEW_NOTE), "", 1000);
  if (!keyboard) {
    LOG_ERR("NOTE", "OOM: keyboard");
    return;
  }
  startActivityForResult(std::move(keyboard), [this](const ActivityResult& result) {
    const auto* typed = std::get_if<KeyboardResult>(&result.data);
    if (result.isCancelled || !typed || typed->text.empty()) {
      requestUpdate();
      return;
    }
    const std::string base = nameFromText(typed->text);
    std::string name = base + ".txt";
    for (int n = 2; Storage.exists(notePath(name).c_str()) && n < 100; ++n) {
      name = base + " " + std::to_string(n) + ".txt";
    }
    if (!Storage.writeFile(notePath(name).c_str(), String((typed->text + "\n").c_str()))) {
      LOG_ERR("NOTE", "Could not save %s", name.c_str());
    }
    loadList();
    openNote(name);
  });
}

void NotesActivity::addToNote() {
  auto keyboard = makeUniqueNoThrow<KeyboardEntryActivity>(renderer, mappedInput, tr(STR_ADD_TO_NOTE), "", 1000);
  if (!keyboard) {
    LOG_ERR("NOTE", "OOM: keyboard");
    return;
  }
  startActivityForResult(std::move(keyboard), [this](const ActivityResult& result) {
    const auto* typed = std::get_if<KeyboardResult>(&result.data);
    if (!result.isCancelled && typed && !typed->text.empty() && noteText.size() < kMaxNoteBytes) {
      if (!noteText.empty() && noteText.back() != '\n') noteText.push_back('\n');
      noteText += typed->text;
      noteText.push_back('\n');
      if (!Storage.writeFile(notePath(openName).c_str(), String(noteText.c_str()))) {
        LOG_ERR("NOTE", "Could not save %s", openName.c_str());
      }
      lines.clear();
      page = 1 << 14;  // show the end, where the new text went
    }
    requestUpdate();
  });
}

void NotesActivity::deleteNote(const std::string& name) {
  startActivityForResult(
      std::make_unique<ConfirmationActivity>(renderer, mappedInput, tr(STR_DELETE_NOTE), displayName(name)),
      [this, name](const ActivityResult& result) {
        if (!result.isCancelled) {
          Storage.remove(notePath(name).c_str());
          loadList();
        }
        requestUpdate();
      });
}

int NotesActivity::hit(const int x, const int y) const {
  for (const auto& b : buttons) {
    // cppcheck-suppress useStlAlgorithm
    if (inside(b.rect, x, y)) return b.id;
  }
  return 0;
}

void NotesActivity::loop() {
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    if (openName.empty()) {
      finish();
    } else {
      closeNote();
    }
    return;
  }
  const auto swipe = mappedInput.wasSwipe();
  if (swipe == MappedInputManager::SwipeDir::Up || swipe == MappedInputManager::SwipeDir::Left) {
    if (openName.empty()) {
      if (listTop + listRows < static_cast<int>(names.size())) listTop += listRows;
    } else {
      ++page;
    }
    requestUpdate();
    return;
  }
  if (swipe == MappedInputManager::SwipeDir::Down || swipe == MappedInputManager::SwipeDir::Right) {
    if (openName.empty()) {
      listTop = std::max(0, listTop - listRows);
    } else {
      page = std::max(0, page - 1);
    }
    requestUpdate();
    return;
  }

  int x = 0;
  int y = 0;
  unsigned long heldMs = 0;
  if (!mappedInput.wasScreenTapped(x, y, heldMs)) return;
  const int id = hit(x, y);
  switch (id) {
    case kDone:
      if (openName.empty()) {
        finish();
      } else {
        closeNote();
      }
      return;
    case kNew:
      newNote();
      return;
    case kAdd:
      addToNote();
      return;
    case kPrev:
      page = std::max(0, page - 1);
      requestUpdate();
      return;
    case kNext:
      ++page;
      requestUpdate();
      return;
    default:
      break;
  }
  if (id >= kRowBase && id - kRowBase < static_cast<int>(names.size())) {
    const std::string name = names[id - kRowBase];
    if (heldMs >= kHoldMs) {
      deleteNote(name);
    } else {
      openNote(name);
    }
  }
}

void NotesActivity::render(RenderLock&&) {
  const int w = renderer.getScreenWidth();
  const int h = renderer.getScreenHeight();
  const int innerW = w - 2 * kSide;
  buttons.clear();
  renderer.clearScreen();

  const std::string title = openName.empty() ? std::string(tr(STR_NOTES)) : displayName(openName);
  renderer.drawText(UI_12_FONT_ID, kSide, 24,
                    renderer.truncatedText(UI_12_FONT_ID, title.c_str(), innerW - 120).c_str(), true,
                    EpdFontFamily::BOLD);
  const Rect done{w - kSide - 100, 12, 100, 44};
  drawButton(renderer, done, tr(STR_DONE));
  buttons.push_back({done, kDone});
  renderer.fillRect(kSide, kHeaderH - 2, innerW, 2, true);

  if (openName.empty()) {
    // The list: New note first, then every note.
    const Rect add{kSide, kHeaderH + 12, innerW, kButtonH};
    drawButton(renderer, add, tr(STR_NEW_NOTE), true);
    buttons.push_back({add, kNew});
    const int top = add.y + kButtonH + 16;
    listRows = std::max(1, (h - top - kSide) / kRowH);
    if (names.empty()) {
      const char* empty = tr(STR_NO_NOTES);
      renderer.drawText(UI_12_FONT_ID, (w - renderer.getTextWidth(UI_12_FONT_ID, empty)) / 2, top + 20, empty);
    }
    for (int i = 0; i < listRows && listTop + i < static_cast<int>(names.size()); ++i) {
      const int index = listTop + i;
      const Rect row{kSide, top + i * kRowH, innerW, kRowH};
      const std::string label = renderer.truncatedText(UI_12_FONT_ID, displayName(names[index]).c_str(), innerW - 16);
      renderer.drawText(UI_12_FONT_ID, row.x + 4, row.y + 14, label.c_str());
      renderer.fillRect(row.x, row.y + kRowH - 1, row.width, 1, true);
      buttons.push_back({row, kRowBase + index});
    }
  } else {
    // One note: its text a page at a time, Add at the bottom.
    if (lines.empty()) layoutNote();
    const int lineH = renderer.getLineHeight(UI_12_FONT_ID) + 4;
    const int bottomY = h - kSide - kButtonH;
    linesPerPage = std::max(1, (bottomY - kHeaderH - 24) / lineH);
    const int pages = std::max(1, (static_cast<int>(lines.size()) + linesPerPage - 1) / linesPerPage);
    page = std::clamp(page, 0, pages - 1);
    for (int i = 0; i < linesPerPage; ++i) {
      const int index = page * linesPerPage + i;
      if (index >= static_cast<int>(lines.size())) break;
      renderer.drawText(UI_12_FONT_ID, kSide, kHeaderH + 12 + i * lineH, lines[index].c_str());
    }
    const int third = (innerW - 2 * 10) / 3;
    const Rect prev{kSide, bottomY, third, kButtonH};
    const Rect add{kSide + third + 10, bottomY, third, kButtonH};
    const Rect next{kSide + 2 * (third + 10), bottomY, third, kButtonH};
    if (page > 0) {
      drawButton(renderer, prev, "<");
      buttons.push_back({prev, kPrev});
    }
    drawButton(renderer, add, tr(STR_ADD), true);
    buttons.push_back({add, kAdd});
    if (page < pages - 1) {
      drawButton(renderer, next, ">");
      buttons.push_back({next, kNext});
    }
  }
  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}
