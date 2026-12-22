#include "ToolsSlot.h"

#include <Arduino.h>
#include <HalStorage.h>
#include <Logging.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#ifndef SIMULATOR
#include <nvs.h>
#endif

#include <algorithm>
#include <array>
#include <cstring>
#include <iterator>

#include "OtaBootSwitch.h"
#include "SkerbImage.h"

#ifdef SIMULATOR
// The simulator has no app slots: Tools is never installed and nothing is restored.
namespace tools_slot {
bool otherSlotHasTools() { return false; }
bool switchToTools() { return false; }
bool restoreNeeded() { return false; }
firmware_flash::Result restore(firmware_flash::ProgressCb, void*) { return firmware_flash::Result::NO_PARTITION; }
bool consumeUpdateRequest() { return false; }
}  // namespace tools_slot
#else
namespace tools_slot {
namespace {
using Sha = std::array<uint8_t, 32>;

// esp_image_header_t (24) + first segment header (8) + offset of app_elf_sha256 inside esp_app_desc_t (144).
constexpr size_t kAppDescOffset = 32;
constexpr size_t kElfShaOffset = kAppDescOffset + 144;
constexpr uint32_t kAppDescMagic = 0xABCD5432;
constexpr char kRecordPath[] = "/.crosspoint/tools-slot.sha";
// Same names in skerb-tools src/main.cpp (requestReaderUpdateScreen).
constexpr char kHandoffNamespace[] = "skerb";
constexpr char kUpdateRequestKey[] = "checkUpdates";
constexpr const char* kToolsPaths[] = {"/firmware/tools.bin", "/tools.bin"};

const char* toolsImagePath() {
  const auto it = std::find_if(std::begin(kToolsPaths), std::end(kToolsPaths),
                               [](const char* path) { return Storage.exists(path); });
  return it == std::end(kToolsPaths) ? nullptr : *it;
}

bool readFileSha(const char* path, Sha& sha) {
  HalFile file;
  if (!Storage.openFileForRead("TOOLS", path, file)) return false;
  uint32_t magic = 0;
  const bool ok = file.seek(kAppDescOffset) && file.read(reinterpret_cast<uint8_t*>(&magic), 4) == 4 &&
                  magic == kAppDescMagic && file.seek(kElfShaOffset) &&
                  file.read(sha.data(), sha.size()) == static_cast<int>(sha.size());
  file.close();
  if (!ok) LOG_ERR("TOOLS", "%s has no app description", path);
  return ok;
}

bool readSlotSha(Sha& sha) {
  const esp_partition_t* other = esp_ota_get_next_update_partition(nullptr);
  if (!other) return false;
  uint32_t magic = 0;
  return esp_partition_read(other, kAppDescOffset, &magic, 4) == ESP_OK && magic == kAppDescMagic &&
         esp_partition_read(other, kElfShaOffset, sha.data(), sha.size()) == ESP_OK;
}

bool readRecordedSha(Sha& sha) {
  HalFile file;
  if (!Storage.openFileForRead("TOOLS", kRecordPath, file)) return false;
  const bool ok = file.read(sha.data(), sha.size()) == static_cast<int>(sha.size());
  file.close();
  return ok;
}

void recordSha(const Sha& sha) {
  HalFile file;
  if (!Storage.openFileForWrite("TOOLS", kRecordPath, file)) {
    LOG_ERR("TOOLS", "Cannot record the Tools slot");
    return;
  }
  file.write(sha.data(), sha.size());
  file.close();
}
}  // namespace

bool otherSlotHasTools() {
  Sha slot{};
  if (!readSlotSha(slot)) return false;
  Sha known{};
  const char* image = toolsImagePath();
  if (image && readFileSha(image, known) && known == slot) return true;
  return readRecordedSha(known) && known == slot;
}

bool switchToTools() {
  if (!otherSlotHasTools()) {
    LOG_ERR("TOOLS", "Other slot does not hold Tools; not switching");
    return false;
  }
  const esp_partition_t* other = esp_ota_get_next_update_partition(nullptr);
  if (!other || !ota_boot::switchTo(other)) {
    LOG_ERR("TOOLS", "Could not select the Tools slot");
    return false;
  }
  LOG_INF("TOOLS", "Switching to Tools");
  delay(50);
  ESP.restart();
  return true;
}

bool restoreNeeded() {
  const char* image = toolsImagePath();
  if (!image) return false;
  Sha wanted{};
  if (!readFileSha(image, wanted)) return false;
  Sha slot{};
  if (readSlotSha(slot) && slot == wanted) {
    Sha recorded{};
    if (!readRecordedSha(recorded) || recorded != wanted) recordSha(wanted);
    return false;
  }
  // Without a readable other slot (simulator, odd partition table) there is nothing to restore into.
  return esp_ota_get_next_update_partition(nullptr) != nullptr;
}

firmware_flash::Result restore(firmware_flash::ProgressCb onProgress, void* ctx) {
  const char* image = toolsImagePath();
  const esp_partition_t* other = esp_ota_get_next_update_partition(nullptr);
  if (!image || !other) return firmware_flash::Result::NO_PARTITION;
  HalFile file;
  if (!Storage.openFileForRead("TOOLS", image, file)) return firmware_flash::Result::OPEN_FAIL;
  auto result = firmware_flash::validateOpenImageFile(file, other->size);
  if (result == firmware_flash::Result::OK && !skerb_image::matches(file, true)) {
    return firmware_flash::Result::WRONG_BOARD;
  }
  if (result == firmware_flash::Result::OK) {
    result = firmware_flash::writeValidatedFileToOtherSlot(file, onProgress, ctx);
  }
  file.close();
  if (result != firmware_flash::Result::OK) {
    LOG_ERR("TOOLS", "Restoring Tools from %s failed: %s", image, firmware_flash::resultName(result));
    return result;
  }
  Sha sha{};
  if (readFileSha(image, sha)) recordSha(sha);
  LOG_INF("TOOLS", "Tools restored from %s", image);
  return result;
}

bool consumeUpdateRequest() {
  // Read-only first: an ordinary boot must not write to flash.
  nvs_handle_t handle;
  if (nvs_open(kHandoffNamespace, NVS_READONLY, &handle) != ESP_OK) return false;
  uint8_t requested = 0;
  const bool found = nvs_get_u8(handle, kUpdateRequestKey, &requested) == ESP_OK;
  nvs_close(handle);
  if (!found) return false;
  // Clear before acting, so a crash on the update screen cannot bring it back on every boot.
  if (nvs_open(kHandoffNamespace, NVS_READWRITE, &handle) != ESP_OK) return false;
  const bool cleared = nvs_erase_key(handle, kUpdateRequestKey) == ESP_OK && nvs_commit(handle) == ESP_OK;
  nvs_close(handle);
  if (!cleared) LOG_ERR("TOOLS", "Could not clear the update request");
  return cleared && requested != 0;
}

}  // namespace tools_slot
#endif
