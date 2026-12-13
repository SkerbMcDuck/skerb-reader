#pragma once

class GfxRenderer;

// Skerb Home wallpaper: the first .bmp (by name) in /home-background on the SD card, scaled and cropped to the
// screen once and cached as /.crosspoint/home_bg_<hash>.bmp so Home only decodes a small screen-sized file.
namespace HomeBackground {
constexpr const char* kFolder = "/home-background";

// Re-scans the folder and converts a new or changed picture. Cheap when nothing changed (one directory listing).
void refresh(const GfxRenderer& renderer);

// Draws the cached wallpaper over the whole screen. Returns false (drawing nothing) when there is none.
bool draw(const GfxRenderer& renderer);
}  // namespace HomeBackground
