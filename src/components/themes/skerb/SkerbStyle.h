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
// Art 02 full screens and the shelf strip along the top (480x108). The art is drawn for the dark theme and the panel
// inverts the whole frame in dark mode, so the frame holds its negative: dark shows the art as drawn, light shows it
// inverted. Portrait on the 800x480 panel is one 48 KB copy from flash; any other orientation draws pixel by pixel.
void drawHomeArt(const GfxRenderer& renderer);
void drawShelfArt(const GfxRenderer& renderer);
constexpr int kShelfArtHeight = 108;
// Boot: the dormant relic. powerBootArt() then wakes the crystal and the lettering on top of it, in place.
void drawBootArt(const GfxRenderer& renderer);
void powerBootArt(const GfxRenderer& renderer);
// The same boot picture, awake, with the eye and an empty progress bar under the version: shown while Tools is
// prepared. setBootProgress() fills the bar. Both refresh the panel.
void showBootPreparing(const GfxRenderer& renderer);
void setBootProgress(const GfxRenderer& renderer, int percent);
// Books without a cover: the largest Art 02 cover that fits, centred in the box, with the book's title on it. Keeps
// its own colors in both themes, like a real cover. Returns false when the box is too small.
bool drawFallbackCover(const GfxRenderer& renderer, int x, int y, int w, int h, const char* title);
// Clears the screen and draws a 64 px Art 01 eye (Preparing, or an error pupil) centred just above where the
// theme's next popup sits. Call it right before GUI.drawPopup(), which then shows both in one refresh.
void drawEyeAbovePopup(const GfxRenderer& renderer, const skerb_style::Icon& eye);
}  // namespace SkerbStyle
