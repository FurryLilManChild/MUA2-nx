/*
 * The auto boost (mua2-nx, 2026-12-15; the user: "an auto-CPU-boost setting, that a user could toggle off, that
 * will automatically boost the Switch's CPU (up to a limit set by the user) during busy scenes"). 2026-12-16: the GPU
 * too (run I, the user: "with LSFG on and Auto Boost on (and sysclk set to normal), frame rates are generally lower and
 * I don't see the LSFG benefit").
 *
 * Why the CPU: at the stock 1020 MHz MUA2's busiest fights are main-thread bound (run F, 2026-12-15: the main thread
 * 92 % busy, 36 to 49 ms of work a frame against the 33.3 of 30 fps).
 * Why the GPU: at the stock handheld 460.8 MHz the busy fights take 28 to 33 ms of GPU work a frame before LSFG (run I,
 * dynamic resolution already down to 612 to 684 lines), and LSFG's own passes come on top: with LSFG the real frames
 * fell to 23 to 27 a second while the main thread was only 53 to 65 % busy. Run H (sys-clk's GPU 768 MHz): 19 to 25 ms
 * and a steady 60 shown. A faster CPU does nothing for that, so the GPU has its own steps.
 * A player option, on by default, off in the port menu: the clocks are the player's console.
 *
 * The rules, once a window of about 0.5 s (the profiler thread, switch_perf.cpp, gives the frames shown and the
 * busiest thread's share of a core; the title gives the GPU's work, RexSwitchGpuBoostTake):
 *   CPU (unchanged from run G):
 *   - up one step: the game shows fewer frames than its target (under 97 %) and a thread is saturated (85 % of a core
 *     or more), two windows in a row.
 *   - down one step: the target is met and the busiest thread's work would fit at the next step down (its share times
 *     this clock over that one under 80 %), for three windows in a row and at least 2 s after the last step up.
 *   - the steps: 1020, 1224, 1428, 1581, 1785 MHz (Nintendo's own CPU clocks; 1785 is the system's own boost clock).
 *   GPU:
 *   - up one step: frames missed (as above) and the GPU's work a frame (the game's passes plus LSFG's) at 85 % of the
 *     frame's time or more, two windows in a row.
 *   - down one step: the target met and that work, scaled to the next step down, under 80 % of the frame's time, three
 *     windows in a row and at least 2 s after the last step up.
 *   - the steps: 460.8 (the handheld clock the port asks apm for), 614.4, 768 MHz (the docked clock; never higher
 *     unless the player's limit says so, and the limit stops at 768).
 *   Both: never above the player's limit, never below the clock found before the first step (a sysmodule profile's own
 *   stays). The two are independent: a CPU-bound fight raises only the CPU, a GPU-bound one only the GPU.
 *
 * How a clock is set: clkrst (the same service switch_perf reads the clocks from), first. If clkrst refuses, or
 * something keeps setting the clock back (a clock sysmodule's profile for this game, 3 times in 10 s), the clock
 * sysmodule's manual override instead (sys-clk and its forks, switch_sysclk.cpp), which its own loop puts first.
 *
 * Released: out of focus (the applet hook, and a live focus check every window, which does not depend on the UI
 * thread), after a window that took over 2 s (the process was suspended: HOME or sleep), at the exit request (the
 * applet hook; the exit is locked until then, windowed_app_context_switch.cpp), when the option is turned off, and at a
 * clean exit. Run I: a HOME press and a close from HOME left no line from the applet hook, so the window checks are
 * there for whatever the hook misses.
 *
 * Careful: a clock set either way stays set if the game does not exit cleanly (a crash): until the next game sets its
 * clocks, the clock sysmodule's overlay is touched, or the console restarts. The steps never go past clocks the system
 * itself uses (CPU 1785, GPU 768), so that costs battery, not safety.
 */

#include "rex/ui/switch_cpu_boost.h"

#if REX_PLATFORM_SWITCH

#include <switch.h>

#include <cstdio>
#include <mutex>

#include "rex/ui/switch_sysclk.h"

extern "C" __attribute__((weak)) int RexSwitchCpuBoostMaxMhz(void) { return 0; }
extern "C" __attribute__((weak)) int RexSwitchCpuBoostTargetFps(void) { return 0; }
extern "C" __attribute__((weak)) int RexSwitchGpuBoostMaxMhz(void) { return 0; }
extern "C" __attribute__((weak)) int RexSwitchGpuBoostTake(double* ms, unsigned* frames) {
  *ms = 0.0;
  *frames = 0;
  return 0;
}

namespace rex::ui::switch_cpu_boost {
namespace {

constexpr int kMaxSteps = 5;
constexpr uint32_t kCpuStepsKhz[] = {1020000, 1224000, 1428000, 1581000, 1785000};
constexpr uint32_t kGpuStepsKhz[] = {460800, 614400, 768000};
constexpr double kMissed = 0.97;      // under this share of the target: a missed frame rate
constexpr double kSaturated = 0.85;   // a thread at this share of a core or more: CPU-bound
constexpr double kGpuBusy = 0.85;     // the GPU's work a frame at this share of the frame's time or more: GPU-bound
constexpr double kFitsBelow = 0.80;   // the work at the next step down under this share: it fits there
constexpr int kDownWindows = 3;       // windows in a row before a step down
constexpr int kUpWindows = 2;         // windows in a row before a step up
constexpr double kHoldAfterUp = 2.0;  // seconds after a step up before any step down
constexpr double kSuspended = 2.0;    // a window this long: the process was suspended (HOME, sleep)
constexpr int kMaxLogLines = 400;

enum class Route { kNone, kClkrst, kSysclk };

struct Domain {
  const char* tag;   // the log's "[cpu boost]" / "[gpu boost]"
  const char* name;  // "CPU" / "GPU"
  PcvModuleId module;
  const uint32_t* steps_khz;
  int steps;
  bool (*override_hz)(uint32_t hz);
  ClkrstSession session{};
  bool session_open = false;
  bool session_tried = false;
  Route route = Route::kNone;
  bool clkrst_refused = false;
  bool unavailable = false;  // neither route sets this clock: no more tries
  uint32_t base_khz = 0;     // the clock found before the first step up (0: not read yet)
  int step = -1;             // the step set by us; -1: none (the base clock)
  int down_windows = 0;
  int up_windows = 0;
  double since_up = 1e9;
  int resets = 0;
  double reset_clock = 0.0;
  double seconds_at[kMaxSteps + 1] = {};  // time at each step (the last: the base), for the minute's summary
};

Domain g_cpu{"[cpu boost]", "CPU", PcvModuleId_CpuBus, kCpuStepsKhz, 5, &rex::ui::switch_sysclk::OverrideCpu};
Domain g_gpu{"[gpu boost]", "GPU", PcvModuleId_GPU, kGpuStepsKhz, 3, &rex::ui::switch_sysclk::OverrideGpu};

std::mutex g_mutex;  // the profiler thread's windows and the UI thread's applet hooks
bool g_unfocused = false;       // the applet hook said out of focus
bool g_live_unfocused = false;  // the window's own focus check said so
double g_summary_clock = 0.0;
int g_log_lines = 0;

void Log(const char* text) {
  if (g_log_lines < kMaxLogLines) {
    ++g_log_lines;
    std::fprintf(stderr, "%s\n", text);
  }
}

// "1224" or "460.8".
const char* Mhz(uint32_t khz, char (&buf)[16]) {
  if (khz % 1000u == 0)
    std::snprintf(buf, sizeof(buf), "%u", khz / 1000u);
  else
    std::snprintf(buf, sizeof(buf), "%.1f", double(khz) / 1000.0);
  return buf;
}

bool OpenSession(Domain& d) {
  if (d.session_open) return true;
  if (d.session_tried) return false;
  d.session_tried = true;
  if (R_FAILED(clkrstInitialize())) return false;  // counted: one clkrstExit per domain below
  if (R_FAILED(clkrstOpenSession(&d.session, d.module, 3))) {
    clkrstExit();
    return false;
  }
  d.session_open = true;
  return true;
}

uint32_t ReadKhz(Domain& d) {
  uint32_t hz = 0;
  if (OpenSession(d) && R_SUCCEEDED(clkrstGetClockRate(&d.session, &hz))) return hz / 1000u;
  return 0;
}

const char* RouteName(const Domain& d) {
  return d.route == Route::kClkrst ? "clkrst" : d.route == Route::kSysclk ? "clock sysmodule" : "none";
}

// The clock to khz (0: release ours). True when it took.
bool SetKhz(Domain& d, uint32_t khz) {
  char line[200];
  if (!khz) {
    bool ok = true;
    if (d.route == Route::kSysclk) {
      ok = d.override_hz(0);
    } else if (d.route == Route::kClkrst && d.base_khz && OpenSession(d)) {
      ok = R_SUCCEEDED(clkrstSetClockRate(&d.session, d.base_khz * 1000u));
    }
    d.route = Route::kNone;
    return ok;
  }
  if (d.route != Route::kSysclk && !d.clkrst_refused && OpenSession(d)) {
    const Result rc = clkrstSetClockRate(&d.session, khz * 1000u);
    if (R_SUCCEEDED(rc)) {
      d.route = Route::kClkrst;
      return true;
    }
    d.clkrst_refused = true;
    std::snprintf(line, sizeof(line), "%s clkrst refuses to set the %s clock (0x%X): the clock sysmodule is asked "
                  "instead", d.tag, d.name, unsigned(rc));
    Log(line);
  }
  if (d.override_hz(khz * 1000u)) {
    d.route = Route::kSysclk;
    return true;
  }
  if (!d.unavailable) {
    d.unavailable = true;
    std::snprintf(line, sizeof(line), "%s neither clkrst nor a clock sysmodule sets the %s clock: no %s steps",
                  d.tag, d.name, d.name);
    Log(line);
  }
  return false;
}

// The highest step at or under khz.
int StepAtOrUnder(const Domain& d, uint32_t khz) {
  int s = -1;
  for (int i = 0; i < d.steps; ++i)
    if (d.steps_khz[i] <= khz) s = i;
  return s;
}

void ReleaseDomain(Domain& d, const char* why) {
  d.up_windows = 0;
  d.down_windows = 0;
  if (d.step < 0) return;
  SetKhz(d, 0);
  char line[160], mhz[16];
  std::snprintf(line, sizeof(line), "%s released%s: back to %s MHz", d.tag, why, Mhz(d.base_khz, mhz));
  Log(line);
  d.step = -1;
}

void ReleaseLocked(const char* why) {
  ReleaseDomain(g_cpu, why);
  ReleaseDomain(g_gpu, why);
}

// The focus as the applet service has it now (ICommonStateGetter 9, GetCurrentFocusState), not libnx's copy, which
// only the UI thread's message loop updates. True when it cannot be read.
bool LiveInFocus() {
  Service* s = appletGetServiceSession_CommonStateGetter();
  if (!s || !serviceIsActive(s)) return true;
  u8 state = 0;
  serviceAssumeDomain(s);
  if (R_FAILED(serviceDispatchOut(s, 9, state))) return true;
  return state == AppletFocusState_InFocus;
}

void Summary(Domain& d) {
  double boosted = 0.0;
  for (int i = 0; i < d.steps; ++i) boosted += d.seconds_at[i];
  if (boosted > 0.0) {
    char line[240], mhz[16];
    int n = std::snprintf(line, sizeof(line), "%s last %.0f s: base %s MHz %.0f %%", d.tag, g_summary_clock,
                          Mhz(d.base_khz, mhz), d.seconds_at[kMaxSteps] * 100.0 / g_summary_clock);
    for (int i = 0; i < d.steps && n > 0 && size_t(n) < sizeof(line); ++i)
      if (d.seconds_at[i] > 0.0)
        n += std::snprintf(line + n, sizeof(line) - size_t(n), ", %s MHz %.0f %%", Mhz(d.steps_khz[i], mhz),
                           d.seconds_at[i] * 100.0 / g_summary_clock);
    Log(line);
  }
  for (double& v : d.seconds_at) v = 0.0;
}

// One window for one clock. load: the busiest thread's share of a core (CPU) or the GPU's work over the frame's time
// (GPU); busy: the load that counts as bound. what: the window's figure for the log.
void Decide(Domain& d, double seconds, int max_mhz, bool missed, double load, double busy, double fps, int target,
            const char* what) {
  d.since_up += seconds;
  d.seconds_at[d.step < 0 ? kMaxSteps : d.step] += seconds;
  if (max_mhz <= 0 || d.unavailable) {  // off (or turned off in the menu)
    ReleaseDomain(d, "");
    return;
  }
  if (d.step < 0) {
    d.base_khz = ReadKhz(d);  // the clock as the system or a sysmodule set it, before ours
    if (!d.base_khz) return;
  }
  const int base_step = StepAtOrUnder(d, d.base_khz);
  const int top_step = StepAtOrUnder(d, uint32_t(max_mhz) * 1000u + 999u);
  const int now_step = d.step < 0 ? base_step : d.step;
  const uint32_t now_khz = d.step < 0 ? d.base_khz : d.steps_khz[d.step];
  char line[240], mhz[16];

  // Something set the clock back under ours (a sysmodule profile, the system at a mode change): set it again; three
  // times in 10 s and clkrst is given up for the clock sysmodule's override, which its loop puts first.
  if (d.step >= 0) {
    d.reset_clock += seconds;
    if (d.reset_clock >= 10.0) {
      d.reset_clock = 0.0;
      d.resets = 0;
    }
    const uint32_t read = ReadKhz(d);
    if (read && read + 10000u < d.steps_khz[d.step]) {
      if (++d.resets >= 3 && d.route == Route::kClkrst) {
        d.clkrst_refused = true;
        d.route = Route::kNone;
        std::snprintf(line, sizeof(line), "%s the %s clock keeps being set back under the boost's: the clock "
                      "sysmodule is asked instead", d.tag, d.name);
        Log(line);
      }
      SetKhz(d, d.steps_khz[d.step]);
    }
    if (top_step <= base_step) {  // the limit is now at or under the base: nothing to boost
      ReleaseDomain(d, "");
      return;
    }
    if (d.step > top_step) {  // the limit lowered in the menu
      d.step = top_step;
      SetKhz(d, d.steps_khz[d.step]);
    }
  }

  if (missed && load >= busy && now_step < top_step) {
    d.down_windows = 0;
    if (++d.up_windows < kUpWindows) return;
    d.up_windows = 0;
    const int next = now_step + 1;
    if (d.steps_khz[next] > d.base_khz && SetKhz(d, d.steps_khz[next])) {
      d.step = next;
      d.since_up = 0.0;
      d.down_windows = 0;
      std::snprintf(line, sizeof(line), "%s up to %s MHz: %.1f fps (target %d), %s (%s)", d.tag,
                    Mhz(d.steps_khz[next], mhz), fps, target, what, RouteName(d));
      Log(line);
    }
    return;
  }
  d.up_windows = 0;
  if (d.step < 0) return;

  const uint32_t lower_khz = d.step - 1 > base_step ? d.steps_khz[d.step - 1] : d.base_khz;
  const bool fits = load * double(now_khz) / double(lower_khz) < kFitsBelow;
  if (!missed && fits && d.since_up >= kHoldAfterUp) {
    if (++d.down_windows >= kDownWindows) {
      d.down_windows = 0;
      if (d.step - 1 > base_step) {
        if (SetKhz(d, d.steps_khz[d.step - 1])) {
          --d.step;
          std::snprintf(line, sizeof(line), "%s down to %s MHz: %.1f fps, %s", d.tag, Mhz(d.steps_khz[d.step], mhz),
                        fps, what);
          Log(line);
        }
      } else {
        ReleaseDomain(d, "");
      }
    }
  } else {
    d.down_windows = 0;
  }
}

}  // namespace

void Release(const char* why) {
  std::lock_guard<std::mutex> lock(g_mutex);
  ReleaseLocked(why ? why : "");
}

void SetFocused(bool focused) {
  std::lock_guard<std::mutex> lock(g_mutex);
  if (focused == !g_unfocused) return;
  g_unfocused = !focused;
  if (!focused) ReleaseLocked(" (out of focus)");
  else Log("[cpu boost] in focus again: watching");
}

void Window(double seconds, uint64_t frames, double busiest_share, const char* busiest_name) {
  if (seconds <= 0.0) return;
  double gpu_ms = 0.0;
  unsigned gpu_frames = 0;
  RexSwitchGpuBoostTake(&gpu_ms, &gpu_frames);  // taken every window, so a skipped one does not carry over
  std::lock_guard<std::mutex> lock(g_mutex);
  char line[240];

  // The process was suspended (HOME or sleep): whatever the applet hook saw, the clocks go back now.
  if (seconds >= kSuspended) {
    std::snprintf(line, sizeof(line), " (the game was paused %.1f s: HOME or sleep)", seconds);
    ReleaseLocked(line);
    return;
  }
  // Out of focus by the service's own word (the UI thread may be the one that is held up).
  const bool live_unfocused = !LiveInFocus();
  if (live_unfocused != g_live_unfocused) {
    g_live_unfocused = live_unfocused;
    if (live_unfocused)
      ReleaseLocked(" (out of focus, checked)");
    else
      Log("[cpu boost] in focus again (checked): watching");
  }
  if (g_unfocused || g_live_unfocused) return;  // released, and no steps until back in focus

  const int target = RexSwitchCpuBoostTargetFps();
  const double fps = double(frames) / seconds;
  const bool missed = target > 0 && fps < double(target) * kMissed;

  // The minute's summary: where the time went (only for a clock the boost has used).
  g_summary_clock += seconds;
  if (g_summary_clock >= 60.0) {
    Summary(g_cpu);
    Summary(g_gpu);
    g_summary_clock = 0.0;
  }

  std::snprintf(line, sizeof(line), "'%s' %.0f %% of a core", busiest_name ? busiest_name : "?",
                busiest_share * 100.0);
  Decide(g_cpu, seconds, RexSwitchCpuBoostMaxMhz(), missed, busiest_share, kSaturated, fps, target, line);

  // The GPU: its work a frame (the game's passes and LSFG's) over the frame's time at the target. No frames drawn in
  // the window (a load, a pause): no decision.
  if (gpu_frames > 0 && target > 0) {
    const double ms = gpu_ms / double(gpu_frames);
    const double share = ms * double(target) / 1000.0;
    std::snprintf(line, sizeof(line), "GPU %.1f ms a frame (%.0f %% of the frame)", ms, share * 100.0);
    Decide(g_gpu, seconds, RexSwitchGpuBoostMaxMhz(), missed, share, kGpuBusy, fps, target, line);
  }
}

// A clean exit never leaves a clock raised.
__attribute__((destructor)) static void OnExit() {
  std::lock_guard<std::mutex> lock(g_mutex);
  ReleaseLocked(" (exit)");
}

}  // namespace rex::ui::switch_cpu_boost

#endif  // REX_PLATFORM_SWITCH
