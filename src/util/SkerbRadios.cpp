#include "SkerbRadios.h"

#include <Arduino.h>
#include <I18n.h>
#include <Logging.h>
#include <Memory.h>
#include <WiFi.h>

#include "CrossPointSettings.h"
#include "activities/util/ConfirmationActivity.h"

namespace SkerbRadios {

void stopWifi() {
  if (WiFi.getMode() == WIFI_MODE_NULL) return;
  WiFi.disconnect(false);
  delay(30);
  WiFi.mode(WIFI_OFF);
}

void turnOn() {
  SETTINGS.skerbRadiosOff = 0;
  if (!SETTINGS.saveToFile()) LOG_ERR("WIFI", "Could not save Radios off = 0");
}

std::unique_ptr<Activity> makeTurnOnPrompt(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  auto ask = makeUniqueNoThrow<ConfirmationActivity>(renderer, mappedInput, tr(STR_SKERB_RADIOS_OFF_ASK), "");
  if (ask) ask->setOptionLabels(StrId::STR_SKERB_RADIOS_KEEP_OFF, StrId::STR_SKERB_RADIOS_TURN_ON);
  return ask;
}

}  // namespace SkerbRadios
