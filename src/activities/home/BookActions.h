#pragma once

#include <memory>
#include <string>
#include <vector>

#include "FileBrowserActionActivity.h"
#include "PendingOverlayResume.h"

class GfxRenderer;
class MappedInputManager;
class Activity;
struct RecentBook;

namespace BookActions {

// Skerb Reader long-press menu for a book cover: Reset Progress, Pin to Home or Unpin, and Remove from Home when
// the book is on Home. Remove from Home uses FileBrowserAction::RemoveFromRecents.
std::vector<FileBrowserActionActivity::MenuItem> buildShelfMenuItems(const std::string& fullPath);

// Runs a shelf menu pin/unpin/remove action. Returns the toast to show, or nullptr when the action is not one of
// those (Reset Progress is the caller's, because it asks for confirmation first).
const char* applyShelfAction(FileBrowserAction action, const RecentBook& book);

std::vector<FileBrowserActionActivity::MenuItem> buildBookActionItems(const std::string& fullPath,
                                                                      bool includeRemoveFromRecents,
                                                                      bool includeProgressReset = false);
// EPUB: reboot into progress sync for this book. XTC: send its stats in place.
void syncProgress(GfxRenderer& renderer, MappedInputManager& mappedInput, const std::string& fullPath,
                  PendingOverlayResume returnResume);
bool hasClearableBookCache(const std::string& path);
bool canSendNearby(const std::string& path);
void clearFileMetadata(const std::string& fullPath);
bool clearBookCache(const std::string& fullPath);
bool deleteBookStats(const std::string& fullPath);
std::unique_ptr<Activity> createReadingStatsActivity(GfxRenderer& renderer, MappedInputManager& mappedInput,
                                                     const std::string& fullPath, const std::string& title);
bool resetBookReaderSettings(const std::string& fullPath);
std::vector<std::string> epubRenderModeOptions();
uint8_t epubRenderModeDisplayIndex(uint8_t renderMode);
uint8_t epubRenderModeForDisplayIndex(uint8_t displayIndex);
std::string confirmationHeading(StrId actionLabelId);
bool isBookCompleted(const std::string& fullPath);
// Read-only, log-quiet variant for list rows: never migrates cache folders or
// stats files, and skips books that have no cache folder.
bool isBookCompletedForList(const std::string& fullPath);
bool isBookStatsTrackingEnabled(const std::string& fullPath);
bool toggleBookStatsTracking(const std::string& fullPath, bool& enabled);
// Skerb Reader: forget the saved reading position (the book reopens at the
// start). With clearFinished, also clear the finished mark so the book returns
// to the Unread shelf.
bool resetBookProgress(const std::string& fullPath, bool clearFinished);
bool toggleBookCompleted(const std::string& fullPath, const std::string& displayName, bool& completed);
void drawToast(const GfxRenderer& renderer, const char* msg, const char* detail = nullptr);
enum class TouchscreenToggleSource { Button, FrontlightDrawer };
// Only drawer toggles need the Picco recovery hint and longer reading time.
void showTouchscreenToast(const GfxRenderer& renderer, bool readerContext, TouchscreenToggleSource source);

}  // namespace BookActions
