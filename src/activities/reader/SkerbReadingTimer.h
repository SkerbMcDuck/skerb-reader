#pragma once

#include <cstdint>

// Skerb: page-turn and chapter-open timings kept in RAM while reading and appended as one line to
// /.crosspoint/skerb-timing.txt when the book closes. Fixed-size counters only (no heap); one SD write per book
// session.
namespace SkerbReadingTimer {
void beginBook();
void recordPageRender(uint32_t drawMs, uint32_t displayMs, uint32_t totalMs);
void recordOpen(uint32_t ms);
// A turn that used the page pre-drawn while idle.
void recordPredrawHit();
// Appends the session summary when at least one page was timed. Safe to call more than once.
void endBook(const char* bookPath);
}  // namespace SkerbReadingTimer
