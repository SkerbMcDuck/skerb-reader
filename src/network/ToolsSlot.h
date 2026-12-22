#pragma once

#include "FirmwareFlasher.h"

// Skerb Reader + Tools ("X4 Pro Controller") share the device's two app slots. The reader runs from one slot and
// Tools lives in the other. A reader SD update always writes the other slot, which wipes Tools, so the reader puts
// Tools back from the SD card (/firmware/tools.bin, or /tools.bin) on its next start.
//
// Tools is recognized by the ELF SHA-256 in its app description (byte 176 of the image): the slot holds Tools when
// that hash matches tools.bin on the card, or the hash recorded when the reader last installed Tools.
namespace tools_slot {

// True when the other app slot holds the Tools app, so switching is safe.
bool otherSlotHasTools();

// Points the bootloader at the Tools slot and restarts. Returns false (and does nothing) when the slot does not hold
// Tools.
bool switchToTools();

// True when tools.bin is on the card and the other slot does not hold that image yet.
bool restoreNeeded();

// Writes tools.bin into the other slot without switching to it. Takes a few seconds; call with a progress popup.
firmware_flash::Result restore(firmware_flash::ProgressCb onProgress, void* ctx);

// True once after Tools restarted the device with its "Check for updates" row. Tools has no updater of its own: it
// leaves a one-shot flag in NVS (shared by both apps) and the Reader opens its update screen, which covers both.
bool consumeUpdateRequest();

}  // namespace tools_slot
