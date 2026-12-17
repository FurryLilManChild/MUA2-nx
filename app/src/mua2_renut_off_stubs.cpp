// mua2-nx (2026-12-07): the RENUT=OFF build (the SDK's emulated GPU only) links.
//
// Same need and same answers as the sibling port mua-nx's src/mua_renut_off_stubs.cpp (2026-12-04), checked here against
// this tree's link errors (out/build_pc.log: these 12 symbols) and headers: with BANJO_RENUT_RENDERER=OFF, files that
// are always compiled (mua2_keys.cpp's frame cap, the profiler and its overlay) still call into display_sync.cpp,
// perf/frame_stats.cpp and banjo_renut_tuning.cpp, which cmake/banjo_renut_gpu.cmake adds only with Renut. Without
// Renut none of those features exists, so each answer is the "off" one: no display pacing, no queue drain, no per-mode
// MSAA or SMAA keys, empty frame statistics. Compiled only when BANJO_RENUT_RENDERER is OFF (app/CMakeLists.txt).
#include <cstdint>

#include "renut_engine/display_sync.h"
#include "renut_engine/perf/frame_stats.h"

namespace banjo::display_sync {
uint64_t WaitRefresh(uint64_t seen, uint64_t) { return seen; }
void Start() {}
uint64_t NextRelease(uint64_t, uint64_t, uint64_t, bool *anchored) {
  if (anchored) *anchored = false;
  return 0;  // the display's refresh is not known: the limiter keeps its own timer
}
void NoteRelease(uint64_t, bool) {}
void NotePresented(uint64_t) {}
bool QueueDrainOn() { return false; }
bool FramePacingOn() { return false; }
void WaitForFrameStart() {}
bool TakeHold() { return false; }
}  // namespace banjo::display_sync

namespace banjo::renut_gpu {
bool MsaaPerMode() { return false; }
bool SmaaPerMode() { return false; }
uint64_t g_ab_draws = 0;  // mua2-nx (2026-12-08): the profiler's blank-frame check (no Swap hook without Renut)
}  // namespace banjo::renut_gpu

namespace renut::frame_stats {
void OnGameThreadWait(double, int) {}
Snapshot Get() { return {}; }
PacingSnapshot GetPacingSnapshot() { return {}; }
}  // namespace renut::frame_stats
