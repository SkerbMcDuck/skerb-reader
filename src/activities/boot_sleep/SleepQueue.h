#pragma once

#include <string>

// Skerb Reader sleep folder. Quote sleep screens and screenshots are saved here; the sleep screen picks from it the
// usual way (random, or the pinned favorite).
namespace SleepQueue {

// The folder sleep images are read from: the preferred folder, else /.sleep or /sleep. Creates /sleep when no sleep
// folder exists yet.
bool resolveFolder(std::string& folder);

}  // namespace SleepQueue
