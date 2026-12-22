#pragma once

#include <memory>

class Activity;
class GfxRenderer;
class MappedInputManager;

// Radios off (pull-down tray). While SETTINGS.skerbRadiosOff is set, every screen that needs Wi-Fi asks first.
namespace SkerbRadios {

// Shuts Wi-Fi down now if it is up. Does not change the setting.
void stopWifi();
// Clears Radios off and saves it.
void turnOn();
// "Radios are off. Turn Wi-Fi back on?" Cancelled = keep them off. Null when out of memory.
std::unique_ptr<Activity> makeTurnOnPrompt(GfxRenderer& renderer, MappedInputManager& mappedInput);

}  // namespace SkerbRadios
