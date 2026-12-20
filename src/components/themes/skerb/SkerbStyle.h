#pragma once

#include "components/icons/SkerbAssets.h"

class GfxRenderer;

// Skerb Style v1 building blocks shared by every Skerb screen: diamond markers, thin dividers, the diamond progress
// line and the riveted cover corners. Each draws straight into the frame buffer: no allocation, no SD access and no
// refresh of its own, so callers keep their existing refresh scheduling. Never used inside the reading area.
namespace SkerbStyle {
// Height of drawProgress(): the Current diamond is the tallest part.
constexpr int kProgressHeight = 9;
constexpr int kDiamondSize = 9;
constexpr int kDiamondGap = 7;

// One of Skerb's pixel icons at its native size. whiteInk for icons on a black surface.
void drawIcon(const GfxRenderer& renderer, const skerb_style::Icon& icon, int x, int y, bool whiteInk = false);
// A 1 px rule.
void drawDivider(const GfxRenderer& renderer, int x, int y, int width, bool black = true);
// A row of diamonds centred on centerX: filled for `current`, outlined for the rest.
void drawDiamondRow(const GfxRenderer& renderer, int centerX, int y, int count, int current);
// Progress: a 1 px track, a 3 px filled run up to `percent` (0..100) and a filled diamond marking the spot.
void drawProgress(const GfxRenderer& renderer, int x, int y, int width, int percent);
// Four small riveted brackets just outside a cover's corners (Home only; the Library stays clean).
void drawCoverCorners(const GfxRenderer& renderer, int x, int y, int width, int height);
// A finished 480x800 1-bit picture stored in the panel's portrait byte layout (byte = (479 - x) * 100 + (y >> 3),
// mask 0x80 >> (y & 7), set = white). Portrait on the 800x480 panel is one 48 KB copy from flash; any other
// orientation draws pixel by pixel, centred. Covers the whole screen.
void drawFullScreenArt(const GfxRenderer& renderer, const uint8_t* art);
}  // namespace SkerbStyle
