#include "BookCoverActivity.h"

#include <Epub.h>
#include <FsHelpers.h>
#include <GfxRenderer.h>
#include <HalStorage.h>
#include <I18n.h>
#include <Logging.h>

#include <algorithm>
#include <cstdio>
#include <utility>

#include "CrossPointSettings.h"
#include "MappedInputManager.h"
#include "activities/ActivityManager.h"
#include "activities/home/BookActions.h"
#include "activities/home/RecentBookProgress.h"
#include "components/UITheme.h"
#include "components/themes/skerb/SkerbTheme.h"
#include "fontIds.h"

namespace {
constexpr int kPanelMargin = 16;
constexpr int kPanelPadding = 16;
constexpr int kButtonHeight = 46;
constexpr int kButtonGap = 10;
}  // namespace

BookCoverActivity::BookCoverActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, RecentBook book,
                                     const bool returnToLibrary)
    : Activity("BookCover", renderer, mappedInput), book(std::move(book)), returnToLibrary(returnToLibrary) {}

void BookCoverActivity::onEnter() {
  Activity::onEnter();
  progressPercent = RecentBookProgress::loadPercent(book);
  // A book opened once and closed on its first page still counts as started: there is a position to continue from.
  hasProgress = RecentBookProgress::hasPercent(progressPercent);
  selected = 0;
  prepareCover();
  requestUpdate(true);
}

void BookCoverActivity::prepareCover() {
  thumbPath.clear();
  if (!FsHelpers::hasEpubExtension(book.path)) return;

  // A never-opened book has no book cache. Building one parses the whole spine and table of contents, which is
  // slow, so such books read only the package file to find the cover. Opened books already have the cache.
  Epub epub(book.path, "/.crosspoint");
  const int height = renderer.getScreenHeight();
  std::string path = epub.getThumbBmpPath(0, height);
  if (!Storage.exists(path.c_str())) {
    bool made = false;
    if (Epub::hasCache(book.path, "/.crosspoint")) {
      made = epub.load(false, true, Epub::XLocationLoadMode::Skip) && epub.hasCoverImage() &&
             epub.generateThumbBmp(0, height, &renderer, SETTINGS.getReaderFontId());
    } else {
      made = epub.generateThumbBmpFromSource(0, height, &renderer, SETTINGS.getReaderFontId());
    }
    if (!made || !Storage.exists(path.c_str())) {
      LOG_ERR("COVER", "No cover thumbnail for %s", book.path.c_str());
      return;
    }
  }
  thumbPath = std::move(path);
}

void BookCoverActivity::drawCover() const {
  const int screenW = renderer.getScreenWidth();
  const int screenH = renderer.getScreenHeight();
  if (!thumbPath.empty()) {
    HalFile file;
    if (Storage.openFileForRead("COVER", thumbPath, file)) {
      Bitmap bitmap(file);
      if (bitmap.parseHeaders() == BmpReaderError::Ok) {
        const int w = bitmap.getWidth();
        // The thumbnail is screen height; crop the sides evenly when it is wider than the screen.
        const float cropX = w > screenW ? 1.0f - static_cast<float>(screenW) / static_cast<float>(w) : 0.0f;
        const int x = w < screenW ? (screenW - w) / 2 : 0;
        renderer.drawBitmap(bitmap, x, 0, std::min(w, screenW), screenH, cropX);
        file.close();
        return;
      }
      file.close();
    }
  }
  // No cover: the title large on a plain page, so the screen is never empty.
  const int titleFont = renderer.filenameFontId(UI_12_FONT_ID);
  const auto title = renderer.truncatedText(titleFont, book.title.c_str(), screenW - 40, EpdFontFamily::BOLD);
  const int width = renderer.getTextWidth(titleFont, title.c_str(), EpdFontFamily::BOLD);
  renderer.drawText(titleFont, (screenW - width) / 2, screenH / 3, title.c_str(), true, EpdFontFamily::BOLD);
}

void BookCoverActivity::render(RenderLock&&) {
  renderer.clearScreen();
  drawCover();

  const int screenW = renderer.getScreenWidth();
  const int screenH = renderer.getScreenHeight();
  const int titleFont = renderer.filenameFontId(UI_12_FONT_ID);
  const int detailFont = renderer.filenameFontId(UI_10_FONT_ID);
  const int count = choiceCount();

  const int panelW = screenW - 2 * kPanelMargin;
  const int innerW = panelW - 2 * kPanelPadding;
  const int panelH = kPanelPadding + renderer.getLineHeight(titleFont) + renderer.getLineHeight(detailFont) + 12 +
                     count * kButtonHeight + (count - 1) * kButtonGap + kPanelPadding;
  const int panelX = kPanelMargin;
  const int panelY = screenH - kPanelMargin - panelH;

  renderer.fillRect(panelX, panelY, panelW, panelH, false);
  renderer.drawRect(panelX, panelY, panelW, panelH, 3, true);

  const int textX = panelX + kPanelPadding;
  int y = panelY + kPanelPadding;
  const auto title = renderer.truncatedText(titleFont, book.title.c_str(), innerW, EpdFontFamily::BOLD);
  renderer.drawText(titleFont, textX, y, title.c_str(), true, EpdFontFamily::BOLD);
  y += renderer.getLineHeight(titleFont);

  char detail[160];
  if (hasProgress) {
    char progress[48];
    snprintf(progress, sizeof(progress), tr(STR_COVER_PROGRESS_FORMAT),
             static_cast<int>(std::clamp(progressPercent, 0.0f, 100.0f) + 0.5f));
    snprintf(detail, sizeof(detail), "%s · %s", book.author.c_str(), progress);
  } else {
    snprintf(detail, sizeof(detail), "%s", book.author.c_str());
  }
  const auto detailText = renderer.truncatedText(detailFont, detail, innerW);
  renderer.drawText(detailFont, textX, y, detailText.c_str(), true);
  y += renderer.getLineHeight(detailFont) + 12;

  buttonX = textX;
  buttonW = innerW;
  buttonH = kButtonHeight;
  const int buttonFont = UI_12_FONT_ID;
  for (int i = 0; i < count; ++i) {
    buttonY[i] = y;
    const char* label = !hasProgress ? tr(STR_COVER_START_READING)
                        : i == 0     ? tr(STR_COVER_CONTINUE)
                                     : tr(STR_COVER_START_OVER);
    const bool isSelected = i == selected;
    if (isSelected) {
      SkerbTheme::drawPixelButton(renderer, buttonX, y, buttonW, buttonH, true);
    } else {
      SkerbTheme::drawPixelButton(renderer, buttonX, y, buttonW, buttonH, false);
    }
    const int labelW = renderer.getTextWidth(buttonFont, label, EpdFontFamily::BOLD);
    renderer.drawText(buttonFont, buttonX + (buttonW - labelW) / 2,
                      y + (buttonH - renderer.getLineHeight(buttonFont)) / 2, label, !isSelected, EpdFontFamily::BOLD);
    y += buttonH + kButtonGap;
  }
  renderer.displayBuffer();
}

void BookCoverActivity::open(const Choice choice) {
  if (choice == Choice::StartOver && hasProgress && !BookActions::resetBookProgress(book.path, false)) {
    LOG_ERR("COVER", "Could not reset progress for %s", book.path.c_str());
  }
  activityManager.setReturnToLibraryOnBack(returnToLibrary);
  activityManager.goToReader(book.path);
}

void BookCoverActivity::loop() {
  using Button = MappedInputManager::Button;

  // Swiping the cover away (right to left) reads, like turning the first page; swiping it back (left to right)
  // returns to the covers, like Back. The page keys are not used here: on the X4 Pro they are the same side
  // buttons as Up/Down, which move between the two choices.
  const auto swipe = mappedInput.wasSwipe();
  if (mappedInput.wasReleased(Button::Back) || swipe == MappedInputManager::SwipeDir::Right) {
    finish();
    return;
  }
  if (swipe == MappedInputManager::SwipeDir::Left) {
    open(Choice::Continue);
    return;
  }
  for (int i = 0; i < choiceCount(); ++i) {
    if (buttonW > 0 && mappedInput.wasTapInRect(buttonX, buttonY[i], buttonW, buttonH)) {
      open(static_cast<Choice>(i));
      return;
    }
  }
  if (mappedInput.wasReleased(Button::Confirm)) {
    open(static_cast<Choice>(selected));
    return;
  }
  if (choiceCount() > 1 && (mappedInput.wasReleased(Button::Up) || mappedInput.wasReleased(Button::Down) ||
                            mappedInput.wasReleased(Button::Left) || mappedInput.wasReleased(Button::Right))) {
    selected = 1 - selected;
    requestUpdate();
  }
}
