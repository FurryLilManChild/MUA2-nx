/*
 * mua2-nx (2026-12-15, the user: "an auto-CPU-boost setting, that a user could toggle off, that will automatically
 * boost the Switch's CPU (up to a limit set by the user) during busy scenes"). The CPU clock follows the load: up a
 * step while the game misses its frame rate with a thread saturated, down a step once the work fits at the lower
 * clock. Details: src/ui/switch_cpu_boost.cpp.
 */
#ifndef REX_UI_SWITCH_CPU_BOOST_H_
#define REX_UI_SWITCH_CPU_BOOST_H_

#include <cstdint>

#include "rex/platform.h"

// The title's settings, read once a window (weak: a title that defines neither has no boost).
//   RexSwitchCpuBoostMaxMhz: the highest CPU clock the boost may use, in MHz; 0 = the boost is off.
//   RexSwitchCpuBoostTargetFps: the frame rate the game aims at now (its cap); 0 = none (the boost then only steps down).
extern "C" int RexSwitchCpuBoostMaxMhz(void);
extern "C" int RexSwitchCpuBoostTargetFps(void);
// mua2-nx (2026-12-16, the GPU steps):
//   RexSwitchGpuBoostMaxMhz: the highest GPU clock the boost may use, in MHz (614 or 768); 0 = no GPU steps.
//   RexSwitchGpuBoostTake: the GPU's work since the last call (ms, summed: the game's passes and any frame
//   generation's) and the game frames it covers; it starts the next sum. Returns 0.
extern "C" int RexSwitchGpuBoostMaxMhz(void);
extern "C" int RexSwitchGpuBoostTake(double* ms, unsigned* frames);

namespace rex::ui::switch_cpu_boost {

#if REX_PLATFORM_SWITCH

// The profiler thread, once a window (about 0.5 s): the frames shown in it, its length, and the busiest thread's share
// of one core (0 to 1) with its name.
void Window(double seconds, uint64_t frames, double busiest_share, const char* busiest_name);

// Back to the clocks the boost found (at a clean exit, the exit request, and when the setting is turned off); why goes
// in the log line (" (exit request)").
void Release(const char* why = "");

// The UI thread's applet hook (windowed_app_context_switch.cpp): out of focus (HOME, sleep, an overlay) the clock is
// released at once and the boost waits; back in focus it starts again from the clock it then finds. A close from the
// HOME menu always comes after the focus is lost, so the clock is back before the process is ended (run G ended at
// 1581 MHz with no clean exit).
void SetFocused(bool focused);

#else

inline void Window(double, uint64_t, double, const char*) {}
inline void Release(const char* = "") {}
inline void SetFocused(bool) {}

#endif  // REX_PLATFORM_SWITCH

}  // namespace rex::ui::switch_cpu_boost

#endif  // REX_UI_SWITCH_CPU_BOOST_H_
