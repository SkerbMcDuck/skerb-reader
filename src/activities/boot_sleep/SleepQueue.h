#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Skerb Reader sleep-screen queue. Images live in the sleep folder (the preferred folder, else /sleep). Turning an
// image off moves it into the folder's "off" subfolder, which the sleep picker never scans, so it is kept but out of
// rotation. The queue order and the Random / In order choice are stored in "<folder>/.queue":
//
//   mode=random|order
//   pos=<next index for In order>
//   <file name, one per line, in queue order>
namespace SleepQueue {

enum class Mode : uint8_t { Random, InOrder };

struct Entry {
  std::string name;
  bool on = true;
};

// Hard cap so a huge folder cannot exhaust RAM on the C3. Extra files still rotate in Random mode.
constexpr size_t MAX_ENTRIES = 300;

// The folder sleep images are read from. Creates /sleep when no sleep folder exists yet.
bool resolveFolder(std::string& folder);
std::string offFolder(const std::string& folder);

// On images first in queue order, then off images by name.
bool load(const std::string& folder, std::vector<Entry>& entries, Mode& mode);
// Writes the order of the on images and the mode. Keeps the In order position when it is still in range.
bool save(const std::string& folder, const std::vector<Entry>& entries, Mode mode);

bool setOn(const std::string& folder, Entry& entry, bool on);
bool remove(const std::string& folder, const Entry& entry);
// Copies an image into the sleep folder (on). Picks a free name when one is taken.
bool addCopy(const std::string& sourcePath, std::string& addedName);

// Shuffles the on images in place.
void shuffle(std::vector<Entry>& entries);

// In order mode: the next on image the sleep screen should show, advancing the saved position. False when the
// folder is not in In order mode or has no usable image, so the caller falls back to its normal picker.
bool nextInOrder(bool allowPng, std::string& path);

bool isImageName(const std::string& name);

}  // namespace SleepQueue
