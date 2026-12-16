#pragma once
#include <HalStorage.h>
#include <algorithm>
#include <cstring>
#include "FirmwareFlasher.h"

namespace skerb_image {
// Legacy builds share the Arduino project name. These product strings catch
// accidental swaps, not forged images. Never infer the role from a filename.
inline bool matches(HalFile& file, bool tools) {
  if (!file.seek(0)) return false;
  constexpr char readerId[] = "CrossInk X4 Pro";
  constexpr char toolsId[] = "[x4c] X4 Pro Controller";
  constexpr size_t overlap = sizeof(toolsId) - 2;
  char bytes[512 + overlap];
  size_t carry = 0;
  size_t left = file.fileSize();
  bool controller = false;
  while (left) {
    const size_t n = std::min<size_t>(left, 512);
    if (file.read(reinterpret_cast<uint8_t*>(bytes) + carry, n) != static_cast<int>(n)) return false;
    if (!carry && (n < 24 || bytes[23] != 1)) return false;
    auto end = bytes + carry + n;
    // Reader itself contains the controller marker as part of this check.
    if (std::search(bytes, end, readerId, readerId + sizeof(readerId) - 1) != end)
      return !tools && file.seek(0);
    if (std::search(bytes, end, toolsId, toolsId + sizeof(toolsId) - 1) != end) controller = true;
    carry = std::min<size_t>(carry + n, overlap);
    memmove(bytes, end - carry, carry);
    left -= n;
  }
  return tools && controller && file.seek(0);
}

inline firmware_flash::Result validate(const char* path, bool tools) {
  HalFile image;
  if (!Storage.openFileForRead("STAGE", path, image)) return firmware_flash::Result::OPEN_FAIL;
  const auto result = firmware_flash::validateOpenImageFile(image, 0x640000);
  if (result != firmware_flash::Result::OK) return result;
  return matches(image, tools) ? result : firmware_flash::Result::WRONG_BOARD;
}
}  // namespace skerb_image
