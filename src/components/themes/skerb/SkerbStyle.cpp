#include "SkerbStyle.h"

#include <GfxRenderer.h>

#include <algorithm>
#include <iterator>

#include "components/UITheme.h"
#include "fontIds.h"
#include "images/Skerbie02.h"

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

namespace {
constexpr int kArtWidth = 480;
constexpr int kArtHeight = 800;
constexpr int kBytesPerPanelRow = kArtHeight / 8;
constexpr size_t kArtBytes = kArtWidth * kArtHeight / 8;

// The frame buffer when it has the art's own layout (portrait on the 800x480 panel), else nullptr.
uint8_t* artFrame(const GfxRenderer& renderer) {
  const bool sameLayout = renderer.getOrientation() == GfxRenderer::Portrait &&
                          renderer.getDisplayWidth() == kArtHeight && renderer.getDisplayHeight() == kArtWidth &&
                          renderer.getBufferSize() == kArtBytes;
  return sameLayout ? renderer.getFrameBuffer() : nullptr;
}

void drawFullScreenArt(const GfxRenderer& renderer, const uint8_t* art) {
  if (uint8_t* frame = artFrame(renderer)) {
    for (size_t i = 0; i < kArtBytes; ++i) frame[i] = static_cast<uint8_t>(~art[i]);
    return;
  }
  renderer.clearScreen();
  const int offsetX = (renderer.getScreenWidth() - kArtWidth) / 2;
  const int offsetY = (renderer.getScreenHeight() - kArtHeight) / 2;
  for (int x = 0; x < kArtWidth; x++) {
    const uint8_t* column = art + (kArtWidth - 1 - x) * kBytesPerPanelRow;
    for (int y = 0; y < kArtHeight; y++) {
      if (column[y >> 3] & (0x80 >> (y & 7))) renderer.drawPixel(offsetX + x, offsetY + y, true);
    }
  }
}

constexpr int kBarX = 160;
constexpr int kBarY = 770;
constexpr int kBarW = 160;
constexpr int kBarH = 12;
}  // namespace

void drawHomeArt(const GfxRenderer& renderer) { drawFullScreenArt(renderer, skerbie02::Home); }

void drawShelfArt(const GfxRenderer& renderer) {
  constexpr int kStride = kArtWidth / 8;
  static_assert(sizeof(skerbie02::Shelf) == kStride * kShelfArtHeight);
  const int offsetX = (renderer.getScreenWidth() - kArtWidth) / 2;
  for (int y = 0; y < kShelfArtHeight; ++y) {
    for (int x = 0; x < kArtWidth; ++x) {
      if (skerbie02::Shelf[y * kStride + (x >> 3)] & (0x80 >> (x & 7))) renderer.drawPixel(offsetX + x, y, true);
    }
  }
}

void drawBootArt(const GfxRenderer& renderer) { drawFullScreenArt(renderer, skerbie02::Boot); }

void powerBootArt(const GfxRenderer& renderer) {
  uint8_t* frame = artFrame(renderer);
  if (!frame) return;  // boot is always portrait
  constexpr size_t kValues = sizeof(skerbie02::PowerXor) / sizeof(skerbie02::PowerXor[0]);
  static_assert(kValues % 3 == 0);
  // Runs of (panel row, first pixel, end pixel) that change between the dormant and the awake picture.
  for (size_t i = 0; i < kValues; i += 3) {
    uint8_t* row = frame + skerbie02::PowerXor[i] * kBytesPerPanelRow;
    for (int y = skerbie02::PowerXor[i + 1]; y < skerbie02::PowerXor[i + 2]; ++y) row[y >> 3] ^= 0x80 >> (y & 7);
  }
}

void showBootPreparing(const GfxRenderer& renderer) {
  drawBootArt(renderer);
  powerBootArt(renderer);
  constexpr int kEye = 48;
  constexpr int kEyeX = 216;
  constexpr int kEyeY = 693;
  if (uint8_t* frame = artFrame(renderer)) {
    for (int dy = 0; dy < kEye; ++dy) {
      for (int dx = 0; dx < kEye; ++dx) {
        if (!(skerbie02::EyeXor[dy * (kEye / 8) + (dx >> 3)] & (0x80 >> (dx & 7)))) continue;
        const int y = kEyeY + dy;
        frame[(kArtWidth - 1 - kEyeX - dx) * kBytesPerPanelRow + (y >> 3)] ^= 0x80 >> (y & 7);
      }
    }
  }
  setBootProgress(renderer, 0);
}

void setBootProgress(const GfxRenderer& renderer, const int percent) {
  renderer.fillRect(kBarX, kBarY, kBarW, kBarH, true);
  renderer.fillRect(kBarX + 2, kBarY + 2, kBarW - 4, kBarH - 4, false);
  const int filled = (kBarW - 8) * std::clamp(percent, 0, 100) / 100;
  if (filled > 0) renderer.fillRect(kBarX + 4, kBarY + 4, filled, kBarH - 8, true);
  renderer.displayBuffer(HalDisplay::FAST_REFRESH);
}

bool drawFallbackCover(const GfxRenderer& renderer, const int x, const int y, const int w, const int h,
                       const char* title) {
  struct Cover {
    const uint8_t* data;
    int w, h;
  };
  static constexpr Cover kCovers[] = {
      {skerbie02::Cover320, 320, 480}, {skerbie02::Cover240, 240, 360}, {skerbie02::Cover120, 120, 180}};
  const auto* cover =
      std::find_if(std::begin(kCovers), std::end(kCovers), [w, h](const Cover& c) { return w >= c.w && h >= c.h; });
  if (cover == std::end(kCovers)) return false;

  const bool flip = renderer.isDisplayInverted();  // the panel flips it back
  const int left = x + (w - cover->w) / 2;
  const int top = y + (h - cover->h) / 2;
  const int stride = cover->w / 8;
  renderer.fillRect(left, top, cover->w, cover->h, false);
  for (int dy = 0; dy < cover->h; ++dy) {
    for (int dx = 0; dx < cover->w; ++dx) {
      const bool white = cover->data[dy * stride + (dx >> 3)] & (0x80 >> (dx & 7));
      if (white == flip) renderer.drawPixel(left + dx, top + dy, true);
    }
  }
  if (title == nullptr || title[0] == '\0') return true;

  // The title in a plate low on the cover, so a missing picture still says which book it is.
  const int font = cover->w >= 240 ? UI_12_FONT_ID : UI_10_FONT_ID;
  const int pad = cover->w >= 240 ? 12 : 5;
  const int lineH = renderer.getLineHeight(font);
  const auto lines = renderer.wrappedText(font, title, cover->w - 4 * pad, 3, EpdFontFamily::BOLD);
  const int plateH = static_cast<int>(lines.size()) * lineH + 2 * pad;
  const int plateY = top + cover->h - plateH - 2 * pad;
  renderer.fillRect(left + pad, plateY, cover->w - 2 * pad, plateH, !flip);
  renderer.drawRect(left + pad, plateY, cover->w - 2 * pad, plateH, 1, flip);
  int lineY = plateY + pad;
  for (const auto& line : lines) {
    const int lineW = renderer.getTextWidth(font, line.c_str(), EpdFontFamily::BOLD);
    renderer.drawText(font, left + (cover->w - lineW) / 2, lineY, line.c_str(), flip, EpdFontFamily::BOLD);
    lineY += lineH;
  }
  return true;
}

void drawEyeAbovePopup(const GfxRenderer& renderer, const skerb_style::Icon& eye) {
  renderer.clearScreen();
  const auto& metrics = UITheme::getInstance().getMetrics();
  const auto safe = UITheme::getInstance().getScreenSafeArea(renderer, true, false);
  const int popupY = safe.y + static_cast<int>(safe.height * metrics.popupTopOffsetRatio);
  const int y = std::max(safe.y, popupY - metrics.popupFrameThickness - eye.h - 20);
  drawIcon(renderer, eye, safe.x + (safe.width - eye.w) / 2, y);
}

}  // namespace SkerbStyle
