#include "SkerbStyle.h"

#include <GfxRenderer.h>

#include <algorithm>

namespace SkerbStyle {

void drawIcon(const GfxRenderer& renderer, const skerb_style::Icon& icon, const int x, const int y,
              const bool whiteInk) {
  skerb_style::draw(renderer, icon, x, y, whiteInk);
}

void drawDivider(const GfxRenderer& renderer, const int x, const int y, const int width, const bool black) {
  renderer.drawLine(x, y, x + width - 1, y, black);
}

void drawDiamondRow(const GfxRenderer& renderer, const int centerX, const int y, const int count, const int current) {
  if (count <= 0) return;
  const int total = count * kDiamondSize + (count - 1) * kDiamondGap;
  int x = centerX - total / 2;
  for (int i = 0; i < count; ++i) {
    drawIcon(renderer, i == current ? skerb_style::Current : skerb_style::Diamond, x, y);
    x += kDiamondSize + kDiamondGap;
  }
}

void drawProgress(const GfxRenderer& renderer, const int x, const int y, const int width, const int percent) {
  if (width <= kDiamondSize) return;
  const int value = std::clamp(percent, 0, 100);
  const int mid = y + kProgressHeight / 2;
  // Keep the diamond inside the bar at 0% and 100%.
  const int travel = width - kDiamondSize;
  const int markerX = x + travel * value / 100;
  renderer.drawLine(x, mid, x + width - 1, mid, true);
  if (markerX > x) renderer.fillRect(x, mid - 1, markerX - x + kDiamondSize / 2, 3, true);
  // Clear behind the marker so the track does not show through its hollow middle.
  renderer.fillRect(markerX, y, kDiamondSize, kDiamondSize, false);
  drawIcon(renderer, skerb_style::Current, markerX, y);
}

void drawCoverCorners(const GfxRenderer& renderer, const int x, const int y, const int width, const int height) {
  constexpr int kSize = 16;
  constexpr int kOut = 5;  // how far the brackets sit outside the cover
  drawIcon(renderer, skerb_style::CoverCorner, x - kOut, y - kOut);
  drawIcon(renderer, skerb_style::CoverCornerTR, x + width - kSize + kOut, y - kOut);
  drawIcon(renderer, skerb_style::CoverCornerBL, x - kOut, y + height - kSize + kOut);
  drawIcon(renderer, skerb_style::CoverCornerBR, x + width - kSize + kOut, y + height - kSize + kOut);
}

}  // namespace SkerbStyle
