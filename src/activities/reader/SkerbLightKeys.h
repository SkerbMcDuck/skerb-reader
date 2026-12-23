#pragma once

#include <cstdint>

// The sun and flame keys of the pull-down tray. Each rail has two ends (0 and 100) and remembers the last level in
// between (1..99), so going to an end never loses it.
//   tap:  off -> remembered level, anything else -> off
//   hold: full -> remembered level, anything else -> full
namespace SkerbLightKeys {
constexpr int kFull = 100;

constexpr bool isBetween(const int level) { return level > 0 && level < kFull; }
constexpr int remember(const int level, const int remembered) { return isBetween(level) ? level : remembered; }
constexpr int afterTap(const int level, const int remembered) { return level > 0 ? 0 : remembered; }
constexpr int afterHold(const int level, const int remembered) { return level >= kFull ? remembered : kFull; }
}  // namespace SkerbLightKeys
