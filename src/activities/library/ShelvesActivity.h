#pragma once

// Skerb Reader shelves: the entry point that replaces the plain Library.
// Top level lists Reading, Unread, Finished, Authors, Series and All Books.
// Authors and Series open a second list built from the Library index; every
// leaf opens LibraryActivity with a LibraryScope.

#include <FreeInkApp.h>
#include <FreeInkUIGfxRenderer.h>

#include <cstdint>
#include <string>
#include <vector>

#include "LibraryScope.h"
#include "activities/Activity.h"

class ShelvesActivity final : public Activity {
 public:
  ShelvesActivity(GfxRenderer& renderer, MappedInputManager& mappedInput);

  void onEnter() override;
  void onExit() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  enum class Mode : uint8_t { Top, Authors, Series };
  enum TopRow : int16_t { RowReading, RowUnread, RowFinished, RowAuthors, RowSeries, RowAllBooks, TOP_ROW_COUNT };

  struct Group {
    std::string name;
    char count[8];
  };

  using UiApp = freeink::ui::FreeInkApp<24, 4>;
  static constexpr freeink::ui::ActionId ACTION_ROW = 1;
  // Bounds the group list on constrained devices; a library with more distinct
  // authors or series than this still browses them in All Books.
  static constexpr size_t MAX_GROUPS = 600;

  static void shelvesScreen(UiApp::ScreenType& screen, void* user);
  static void onRowEvent(const freeink::ui::ActionEvent& event, void* user);
  void buildScreen(UiApp::ScreenType& screen);
  void rebuildItems();
  bool loadGroups(Mode groupMode);
  void activateRow(int row);
  void openScope(LibraryScope scope);
  void openAllBooks();
  void showMode(Mode next, int selected = 0);
  int rowCountForMode() const;
  const char* titleForMode() const;

  Mode mode = Mode::Top;
  int topSelection = 0;
  std::vector<Group> groups;
  std::vector<freeink::ui::ListItem> uiItems;
  int selectedIndex = 0;
  int topIndex = 0;
  int visibleRows = 1;
  bool showEmpty = false;
  freeink::ui::GfxRendererTarget uiTarget;
  UiApp app;
  bool uiReady = false;
};
