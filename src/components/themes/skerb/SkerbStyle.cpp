#include "SkerbStyle.h"

#include <GfxRenderer.h>

#include <algorithm>
#include <cstring>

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

void drawFullScreenArt(const GfxRenderer& renderer, const uint8_t* art) {
  constexpr int kArtWidth = 480;
  constexpr int kArtHeight = 800;
  constexpr int kBytesPerPanelRow = kArtHeight / 8;
  constexpr size_t kArtBytes = kArtWidth * kArtHeight / 8;
  uint8_t* frameBuffer = renderer.getFrameBuffer();
  if (frameBuffer != nullptr && renderer.getOrientation() == GfxRenderer::Portrait &&
      renderer.getDisplayWidth() == kArtHeight && renderer.getDisplayHeight() == kArtWidth &&
      renderer.getBufferSize() == kArtBytes) {
    memcpy(frameBuffer, art, kArtBytes);
    return;
  }

  renderer.clearScreen();
  const int offsetX = (renderer.getScreenWidth() - kArtWidth) / 2;
  const int offsetY = (renderer.getScreenHeight() - kArtHeight) / 2;
  for (int x = 0; x < kArtWidth; x++) {
    const uint8_t* column = art + (kArtWidth - 1 - x) * kBytesPerPanelRow;
    for (int y = 0; y < kArtHeight; y++) {
      if ((column[y >> 3] & (0x80 >> (y & 7))) == 0) renderer.drawPixel(offsetX + x, offsetY + y, true);
    }
  }
}

}  // namespace SkerbStyle
