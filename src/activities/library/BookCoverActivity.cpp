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
#include "activities/home/BigCoverThumb.h"
#include "activities/home/BookActions.h"
#include "activities/home/FileBrowserActionActivity.h"
#include "activities/home/RecentBookProgress.h"
#include "components/UITheme.h"
#include "components/themes/skerb/SkerbTheme.h"
#include "fontIds.h"

BookCoverActivity::BookCoverActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, RecentBook book,
                                     const bool returnToLibrary)
    : Activity("BookCover", renderer, mappedInput), book(std::move(book)), returnToLibrary(returnToLibrary) {}

void BookCoverActivity::onEnter() {
  Activity::onEnter();
  progressPercent = RecentBookProgress::loadPercent(book);
  // A book opened once and closed on its first page still counts as started: there is a position to continue from.
  hasProgress = RecentBookProgress::hasPercent(progressPercent);
  holdHandled = false;
  prepareCover();
  requestUpdate(true);
}

void BookCoverActivity::prepareCover() { thumbPath = ensureBigCoverThumb(renderer, book.path); }

void BookCoverActivity::drawCover() const {
  const int screenW = renderer.getScreenWidth();
  const int screenH = renderer.getScreenHeight();
  if (!thumbPath.empty()) {
    HalFile file;
    if (Storage.openFileForRead("COVER", thumbPath, file)) {
      Bitmap bitmap(file);
      if (bitmap.parseHeaders() == BmpReaderError::Ok) {
        const float scale = std::min({1.0f, static_cast<float>(screenW) / bitmap.getWidth(),
                                      static_cast<float>(screenH - 18) / bitmap.getHeight()});
        const int width = std::max(1, static_cast<int>(bitmap.getWidth() * scale));
        const int height = std::max(1, static_cast<int>(bitmap.getHeight() * scale));
        renderer.drawBitmap(bitmap, (screenW - width) / 2, (screenH - 18 - height) / 2, width, height);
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
  // Just the cover, full screen. Where you are in the book shows as quarter marks along the bottom edge.
  renderer.clearScreen();
  drawCover();
  if (hasProgress) SkerbTheme::drawProgressLine(renderer, renderer.getScreenHeight() - 18, progressPercent);
  renderer.displayBuffer();
}

void BookCoverActivity::open() {
  activityManager.setReturnToLibraryOnBack(returnToLibrary);
  activityManager.goToReader(book.path);
}

void BookCoverActivity::showMenu() {
  auto menu = makeUniqueNoThrow<FileBrowserActionActivity>(renderer, mappedInput, book.title,
                                                           BookActions::buildShelfMenuItems(book.path));
  if (!menu) {
    LOG_ERR("COVER", "OOM: cover menu");
    return;
  }
  startActivityForResult(std::move(menu), [this](const ActivityResult& result) {
    const auto* action = std::get_if<FileBrowserActionResult>(&result.data);
    if (!result.isCancelled && action) {
      const auto chosen = static_cast<FileBrowserAction>(action->action);
      const char* message = nullptr;
      if (chosen == FileBrowserAction::ResetProgress) {
        message = BookActions::resetBookProgress(book.path, false) ? tr(STR_PROGRESS_RESET) : nullptr;
        progressPercent = RecentBookProgress::loadPercent(book);
        hasProgress = RecentBookProgress::hasPercent(progressPercent);
      } else {
        message = BookActions::applyShelfAction(chosen, book);
      }
      if (message) {
        {
          RenderLock lock(*this);
          BookActions::drawToast(renderer, message);
        }
        delay(800);
      }
    }
    requestUpdate();
  });
}

void BookCoverActivity::loop() {
  using Button = MappedInputManager::Button;

  // Swipe the cover away (right to left), tap it or press Confirm to read from where you left off (page one for a
  // new book). Swipe it back (left to right) or press Back to return. Hold it for the book's menu (Reset Progress).
  const auto swipe = mappedInput.wasSwipe();
  if (mappedInput.wasReleased(Button::Back) || swipe == MappedInputManager::SwipeDir::Right) {
    finish();
    return;
  }
  int x = 0;
  int y = 0;
  if (mappedInput.isScreenTouchLongPress(x, y, kHoldMs)) {
    if (!holdHandled) {
      holdHandled = true;
      showMenu();
    }
    return;
  }
  if (mappedInput.wasScreenTouchReleased() && holdHandled) {
    holdHandled = false;
    mappedInput.suppressNextTouchTap();
    return;
  }
  if (swipe == MappedInputManager::SwipeDir::Left || mappedInput.wasScreenTapped(x, y) ||
      mappedInput.wasReleased(Button::Confirm)) {
    open();
  }
}
