#pragma once

#include <string>
#include <vector>

#include "WifiCredentialStore.h"
#include "activities/Activity.h"
#include "components/OptionPopup.h"
#include "components/themes/BaseTheme.h"
#include "util/ButtonNavigator.h"

// The networks the reader remembers. Tapping one offers to join it (or to try it first next time) and to forget it.
// Never turns Wi-Fi on itself: with canJoin, "Join" returns a WifiResult naming the network for the caller to join.
class SavedWifiActivity final : public Activity {
 public:
  SavedWifiActivity(GfxRenderer& renderer, MappedInputManager& mappedInput, bool canJoin);
  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  void reload();
  void openOptions(int index);
  void cancel();
  Rect rowRect(int index) const;

  const bool canJoin;
  std::vector<WifiCredentialSummary> networks;  // at most 8, the store's limit
  int selected = 0;
  OptionPopup popup;
  ButtonNavigator buttonNavigator;
};
