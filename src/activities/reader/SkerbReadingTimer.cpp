#include "SkerbReadingTimer.h"

#include <HalStorage.h>
#include <Logging.h>

#include <cstdio>
#include <cstring>

namespace SkerbReadingTimer {
namespace {
constexpr const char* kLogPath = "/skerb-timing.txt";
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

Stats totalMs;
Stats drawMs;
Stats displayMs;
Stats openMs;
}  // namespace

void beginBook() {
  totalMs = {};
  drawMs = {};
  displayMs = {};
  openMs = {};
}

void recordPageRender(const uint32_t draw, const uint32_t display, const uint32_t total) {
  drawMs.add(draw);
  displayMs.add(display);
  totalMs.add(total);
}

void recordOpen(const uint32_t ms) { openMs.add(ms); }

void endBook(const char* bookPath) {
  if (totalMs.count == 0) return;
  const char* name = bookPath ? strrchr(bookPath, '/') : nullptr;
  name = name ? name + 1 : (bookPath ? bookPath : "?");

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
  char line[256];
  const int n = snprintf(line, sizeof(line),
                         "%.60s | pages %lu | page ms avg %lu min %lu max %lu (draw avg %lu, screen avg %lu)"
                         " | open ms avg %lu max %lu (%lu)\n",
                         name, static_cast<unsigned long>(totalMs.count), static_cast<unsigned long>(totalMs.avg()),
                         static_cast<unsigned long>(totalMs.lo()), static_cast<unsigned long>(totalMs.max),
                         static_cast<unsigned long>(drawMs.avg()), static_cast<unsigned long>(displayMs.avg()),
                         static_cast<unsigned long>(openMs.avg()), static_cast<unsigned long>(openMs.max),
                         static_cast<unsigned long>(openMs.count));
  if (n > 0) file.write(line, static_cast<size_t>(n < static_cast<int>(sizeof(line)) ? n : sizeof(line) - 1));
  file.close();
  LOG_INF("SKT", "%s", line);
  beginBook();
}
}  // namespace SkerbReadingTimer
