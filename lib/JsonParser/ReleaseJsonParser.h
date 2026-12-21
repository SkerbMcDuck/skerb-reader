#pragma once

#include <cstddef>
#include <cstdint>

#include "StreamingJsonParser.h"

class ReleaseJsonParser {
 public:
  using AssetMatcher = bool (*)(const char* assetName);

  explicit ReleaseJsonParser(AssetMatcher assetMatcher = nullptr);

  ReleaseJsonParser(const ReleaseJsonParser&) = delete;
  ReleaseJsonParser& operator=(const ReleaseJsonParser&) = delete;

  void reset();
  void feed(const char* data, size_t len);

  bool foundTag() const;
  bool foundFirmware() const;
  const char* getTagName() const;
  const char* getFirmwareUrl() const;
  size_t getFirmwareSize() const;
  const char* getFirmwareSha256() const;

  // A second asset, matched by exact name (Skerb: the Tools app "skerb-tools.bin" rides on the same release).
  void setExtraAssetName(const char* name) { extraAssetName = name; }
  bool foundExtra() const { return extraFound; }
  const char* getExtraUrl() const { return extraUrl; }
  size_t getExtraSize() const { return extraSize; }
  const char* getExtraSha256() const { return extraSha256; }

  // Skerb private releases: take each asset's API "url" (downloaded with Accept: application/octet-stream and the
  // token) instead of browser_download_url, which needs a browser login on a private repo.
  void setUseApiAssetUrl(bool use) { useApiAssetUrl = use; }
  // Release notes ("body", cut to fit) and date ("published_at", e.g. 2026-12-21T23:30:00Z).
  const char* getBody() const { return body; }
  const char* getPublishedAt() const { return publishedAt; }

 private:
  enum class Position : uint8_t {
    TOP_LEVEL,
    IN_ASSETS_ARRAY,
    IN_ASSET_OBJECT,
  };

  enum class LastKey : uint8_t {
    NONE,
    TAG_NAME,
    BODY,
    PUBLISHED_AT,
    ASSETS,
    ASSET_NAME,
    ASSET_URL,
    ASSET_SIZE,
    ASSET_SHA256,
    ASSET_DIGEST,
  };

  static void sOnKey(void* ctx, const char* key, size_t len);
  static void sOnString(void* ctx, const char* value, size_t len);
  static void sOnStringPrefix(void* ctx, const char* value, size_t len);
  static void sOnNumber(void* ctx, const char* value, size_t len);
  static void sOnBool(void* ctx, bool value);
  static void sOnNull(void* ctx);
  static void sOnObjectStart(void* ctx);
  static void sOnObjectEnd(void* ctx);
  static void sOnArrayStart(void* ctx);
  static void sOnArrayEnd(void* ctx);

  void commitAsset();

  StreamingJsonParser parser;
  AssetMatcher assetMatcher;

  Position position;
  LastKey lastKey;
  uint8_t depth;
  uint8_t assetDepth;

  char tagName[32];
  char firmwareUrl[512];
  char firmwareSha256[65];
  size_t firmwareSize;
  bool tagFound;
  bool firmwareFound;

  const char* extraAssetName = nullptr;
  char extraUrl[512];
  char extraSha256[65];
  size_t extraSize;
  bool extraFound;

  bool useApiAssetUrl = false;
  char body[640];
  char publishedAt[24];

  char currentAssetName[96];
  char currentAssetUrl[512];
  char currentAssetSha256[65];
  size_t currentAssetSize;
};
