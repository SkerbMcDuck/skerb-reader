#include "SkerbReadingTimer.h"

#include <HalStorage.h>
#include <Logging.h>
#include <Memory.h>
#include <MemoryBudget.h>

#include <cstdio>
#include <cstring>

namespace SkerbReadingTimer {
namespace {
// Kept in the hidden reader folder so it never shows up as a book in the Library.
constexpr const char* kLogDir = "/.crosspoint";
constexpr const char* kLogPath = "/.crosspoint/skerb-timing.txt";
// Where the Dec 18 reading build wrote it; moved into the hidden folder on the next book close.
constexpr const char* kOldLogPath = "/skerb-timing.txt";
// Keeps the file readable on a PC and bounded on the card.
constexpr size_t kMaxLogBytes = 64 * 1024;

struct Stats {
  uint32_t count = 0;
  uint32_t sum = 0;
  uint32_t min = UINT32_MAX;
  uint32_t max = 0;
  void add(const uint32_t v) {
    ++count;
    sum += v;
    if (v < min) min = v;
    if (v > max) max = v;
  }
  uint32_t avg() const { return count ? sum / count : 0; }
  uint32_t lo() const { return count ? min : 0; }
};

// Bounded histogram of page-turn totals for a slowest-5% figure: 25 ms buckets, last bucket = 2 s or more.
constexpr uint32_t kBucketMs = 25;
constexpr size_t kBucketCount = 81;
uint16_t totalBuckets[kBucketCount] = {};

uint32_t percentileMs(const uint32_t count, const uint32_t percent) {
  if (count == 0) return 0;
  const uint32_t target = (count * percent + 99) / 100;
  uint32_t seen = 0;
  for (size_t i = 0; i < kBucketCount; ++i) {
    seen += totalBuckets[i];
    if (seen >= target) return static_cast<uint32_t>((i + 1) * kBucketMs);
  }
  return static_cast<uint32_t>(kBucketCount * kBucketMs);
}

Stats totalMs;
Stats drawMs;
Stats displayMs;
Stats openMs;
uint32_t predrawHits = 0;
}  // namespace

void beginBook() {
  totalMs = {};
  drawMs = {};
  displayMs = {};
  openMs = {};
  predrawHits = 0;
  memset(totalBuckets, 0, sizeof(totalBuckets));
}

void recordPageRender(const uint32_t draw, const uint32_t display, const uint32_t total) {
  drawMs.add(draw);
  displayMs.add(display);
  totalMs.add(total);
  size_t bucket = total / kBucketMs;
  if (bucket >= kBucketCount) bucket = kBucketCount - 1;
  if (totalBuckets[bucket] < UINT16_MAX) ++totalBuckets[bucket];
}

void recordOpen(const uint32_t ms) { openMs.add(ms); }

void recordPredrawHit() { ++predrawHits; }

void endBook(const char* bookPath) {
  if (totalMs.count == 0) return;
  const char* name = bookPath ? strrchr(bookPath, '/') : nullptr;
  name = name ? name + 1 : (bookPath ? bookPath : "?");

  Storage.mkdir(kLogDir);
  if (Storage.exists(kOldLogPath)) {
    if (Storage.exists(kLogPath) || !Storage.rename(kOldLogPath, kLogPath)) Storage.remove(kOldLogPath);
  }
  HalFile file = Storage.open(kLogPath, O_WRONLY | O_CREAT | O_APPEND);
  if (!file) {
    LOG_ERR("SKT", "Failed to open %s for append", kLogPath);
    beginBook();
    return;
  }
  if (file.size() >= kMaxLogBytes) {
    LOG_ERR("SKT", "%s is full; not appending", kLogPath);
    file.close();
    beginBook();
    return;
  }
  // Heap at book close: free/largest internal block (internal RAM) and PSRAM free/largest.
  const auto internal = MemoryBudget::snapshot();
  const auto psram = byteHeapSnapshot(MemoryPool::Psram);
  char line[384];
  const int n =
      snprintf(line, sizeof(line),
               "%.60s | pages %lu | page ms avg %lu p95 <=%lu min %lu max %lu (draw avg %lu, screen avg %lu)"
               " | open ms avg %lu max %lu (%lu) | predrawn %lu | heap free %lu blk %lu psram %lu blk %lu\n",
               name, static_cast<unsigned long>(totalMs.count), static_cast<unsigned long>(totalMs.avg()),
               static_cast<unsigned long>(percentileMs(totalMs.count, 95)), static_cast<unsigned long>(totalMs.lo()),
               static_cast<unsigned long>(totalMs.max), static_cast<unsigned long>(drawMs.avg()),
               static_cast<unsigned long>(displayMs.avg()), static_cast<unsigned long>(openMs.avg()),
               static_cast<unsigned long>(openMs.max), static_cast<unsigned long>(openMs.count),
               static_cast<unsigned long>(predrawHits), static_cast<unsigned long>(internal.freeHeap),
               static_cast<unsigned long>(internal.maxAllocHeap), static_cast<unsigned long>(psram.free),
               static_cast<unsigned long>(psram.largest));
  if (n > 0) file.write(line, static_cast<size_t>(n < static_cast<int>(sizeof(line)) ? n : sizeof(line) - 1));
  file.close();
  LOG_INF("SKT", "%s", line);
  beginBook();
}
}  // namespace SkerbReadingTimer
