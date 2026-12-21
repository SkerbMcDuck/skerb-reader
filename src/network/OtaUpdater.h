#pragma once

#include <atomic>
#include <string>

class OtaUpdater {
  bool updateAvailable = false;
  std::string latestVersion;
  std::string otaUrl;
  std::string otaSha256;
  size_t otaSize = 0;
  size_t processedSize = 0;
  size_t totalSize = 0;
  // Skerb: the Tools app ships on the same release as skerb-tools.bin and is staged to /firmware/tools.bin, from
  // where the Reader puts it into the Tools slot on the next boot.
  std::string toolsUrl;
  std::string toolsSha256;
  size_t toolsSize = 0;
  bool toolsNewer = false;
  int latestBuild = -1;
  // Skerb: read-only GitHub token from /github-token.txt (SD card only; never logged) for the private releases.
  std::string authToken;
  std::string releaseBody;
  std::string releaseDate;
  bool loadToken();

 public:
  using ProgressCallback = void (*)(void* ctx);

  enum OtaUpdaterError {
    OK = 0,
    NO_UPDATE,
    HTTP_ERROR,
    JSON_PARSE_ERROR,
    UPDATE_OLDER_ERROR,
    INTERNAL_UPDATE_ERROR,
    OOM_ERROR,
    CANCELLED_ERROR,
    HASH_MISMATCH_ERROR,
    WRONG_DEVICE_ERROR,
    SD_CARD_FULL_ERROR,
    MISSING_TOKEN_ERROR,
    AUTH_ERROR,
  };

  size_t getOtaSize() const { return otaSize; }

  // Progress work covers both staging and flashing so it never moves backwards.
  size_t getProcessedSize() const { return processedSize; }

  size_t getTotalSize() const { return totalSize; }

  OtaUpdater() = default;
  bool isUpdateNewer() const;
  // Skerb builds: the release tag is v2.0.0.<build>, compared with RELEASE_NOTES_REVISION.
  int getLatestBuild() const { return latestBuild; }
  static int currentBuild();
  // Release notes and date (YYYY-MM-DD) of the latest release, for the confirmation screen.
  const std::string& getReleaseBody() const { return releaseBody; }
  const std::string& getReleaseDate() const { return releaseDate; }
  bool isToolsUpdateAvailable() const { return toolsNewer; }
  OtaUpdaterError installTools(ProgressCallback onProgress = nullptr, void* ctx = nullptr);
  const std::string& getLatestVersion() const;
  OtaUpdaterError checkForUpdate();
  OtaUpdaterError installUpdate(ProgressCallback onProgress = nullptr, void* ctx = nullptr,
                                std::atomic<bool>* cancelRequested = nullptr);
};
