/**
 * @file        ui/windowed_app_context_switch.cpp
 * @brief       UI loop for Nintendo Switch on top of the libnx applet
 *
 * @license     BSD 3-Clause License
 *              See LICENSE file in the project root for full license text.
 */

#include <rex/ui/windowed_app_context_switch.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include <rex/logging.h>
#include <rex/ui/window_switch.h>

#include <switch.h>

#include "rex/ui/switch_cpu_boost.h"
#include "rex/ui/switch_saltynx.h"

namespace rex::ui {

namespace {

// mua2-nx (2026-12-16): the exit is locked from Initialize until the exit request has been handled (the auto boost
// releases its clocks first), then unlocked at once so the system ends the process as before. libnx: the system
// force-ends the process 15 s after the request if it is never unlocked, and it must be unlocked before main returns
// (the atexit handler, for any other way out).
bool g_exit_locked = false;

void UnlockExit() {
  if (g_exit_locked) {
    g_exit_locked = false;
    appletUnlockExit();
  }
}

// mua2-nx (2026-12-16): every applet message, to stderr at once (run I: a HOME press and a close from HOME left no
// line from the hooks, and nothing says which messages came).
void LogAppletMessage(u32 msg) {
  static int lines = 0;
  if (lines >= 200) return;
  ++lines;
  const char* name = msg == AppletMessage_ExitRequest              ? "exit request"
                     : msg == AppletMessage_FocusStateChanged      ? "focus state changed"
                     : msg == AppletMessage_Resume                 ? "resume"
                     : msg == AppletMessage_OperationModeChanged    ? "operation mode changed"
                     : msg == AppletMessage_PerformanceModeChanged  ? "performance mode changed"
                     : msg == AppletMessage_RequestToDisplay       ? "request to display"
                                                                   : "other";
  std::fprintf(stderr, "[applet] message %u (%s)\n", unsigned(msg), name);
}

// Every source of work signals an event, so this only bounds how long a
// missed signal could go unnoticed.
constexpr u64 kWaitTimeoutNs = 100'000'000;

void AppletHookCallback(AppletHookType hook, void* param) {
  static_cast<SwitchWindowedAppContext*>(param)->OnAppletHook(int(hook));
}

const char* FocusStateName(AppletFocusState state) {
  switch (state) {
    case AppletFocusState_InFocus:
      return "in focus";
    case AppletFocusState_OutOfFocus:
      return "out of focus";
    case AppletFocusState_Background:
      return "in background";
    default:
      return "unknown focus";
  }
}

}  // namespace

struct SwitchWindowedAppContext::Impl {
  UEvent wakeup{};
  Event display_resolution_changed{};
  bool has_display_resolution_event = false;
  AppletHookCookie hook_cookie{};
  bool hooked = false;
  // The last effective mode seen. A Reverse-NX change is pure software: the applet does not
  // change operation mode, so neither the hook nor the resolution event ever fires and the
  // window would not notice. It is polled here, the only place that already loops on its own.
  bool effective_docked = false;
  bool effective_seen_docked = false;
};

SwitchWindowedAppContext::SwitchWindowedAppContext() : impl_(std::make_unique<Impl>()) {
  // Created here rather than in Initialize: other threads may post functions
  // as soon as the context exists.
  ueventCreate(&impl_->wakeup, true);
}

SwitchWindowedAppContext::~SwitchWindowedAppContext() {
  // Execute leftover pending functions before the loop machinery goes away,
  // mirroring the shutdown contract documented in WindowedAppContext.
  ExecutePendingFunctionsFromUIThread();
  if (impl_->hooked) {
    appletUnhook(&impl_->hook_cookie);
  }
  UnlockExit();
  if (impl_->has_display_resolution_event) {
    eventClose(&impl_->display_resolution_changed);
  }
}

bool SwitchWindowedAppContext::Initialize() {
  if (appletGetAppletType() != AppletType_Application) {
    // Applet mode leaves ~400 MB, far from the guest's needs.
    REXLOG_WARN("Switch: not running as an application (applet type {}); launch through title "
                "takeover",
                int(appletGetAppletType()));
  }
  // HOME and sleep still suspend the process, but the focus change is reported
  // first, so painting stops before the display stack stops taking frames.
  Result rc = appletSetFocusHandlingMode(AppletFocusHandlingMode_SuspendHomeSleepNotify);
  if (R_FAILED(rc)) {
    REXLOG_WARN("Switch: appletSetFocusHandlingMode failed: 0x{:08X}", rc);
  }
  appletHook(&impl_->hook_cookie, AppletHookCallback, this);
  impl_->hooked = true;
  // mua2-nx (2026-12-16): see g_exit_locked.
  if (R_SUCCEEDED(appletLockExit())) {
    g_exit_locked = true;
    std::atexit(UnlockExit);
  } else {
    REXLOG_WARN("Switch: appletLockExit failed: the clocks cannot be released before a close from HOME");
  }
  impl_->has_display_resolution_event =
      R_SUCCEEDED(appletGetDefaultDisplayResolutionChangeEvent(&impl_->display_resolution_changed));
  REXLOG_INFO("Switch: {} mode, {}",
              rex::ui::switch_saltynx::BaseMode(appletGetOperationMode() == AppletOperationMode_Console) ? "docked" : "handheld",
              FocusStateName(appletGetFocusState()));
  return true;
}

void SwitchWindowedAppContext::NotifyUILoopOfPendingFunctions() {
  ueventSignal(&impl_->wakeup);
}

void SwitchWindowedAppContext::PlatformQuitFromUIThread() {
  // RunMainMessageLoop re-checks HasQuitFromUIThread after every wakeup.
  NotifyUILoopOfPendingFunctions();
}

void SwitchWindowedAppContext::RegisterWindow(WindowSwitch* window) {
  if (!IsRegistered(window)) {
    windows_.push_back(window);
  }
}

void SwitchWindowedAppContext::UnregisterWindow(WindowSwitch* window) {
  windows_.erase(std::remove(windows_.begin(), windows_.end(), window), windows_.end());
}

bool SwitchWindowedAppContext::IsRegistered(const WindowSwitch* window) const {
  return std::find(windows_.begin(), windows_.end(), window) != windows_.end();
}

void SwitchWindowedAppContext::OnAppletHook(int hook_type) {
  switch (AppletHookType(hook_type)) {
    case AppletHookType_OnOperationMode:
      REXLOG_INFO("Switch: now {}",
                  rex::ui::switch_saltynx::BaseMode(appletGetOperationMode() == AppletOperationMode_Console) ? "docked" : "handheld");
      display_changed_ = true;
      break;
    case AppletHookType_OnFocusState:
      REXLOG_INFO("Switch: {}", FocusStateName(appletGetFocusState()));
      focus_changed_ = true;
      // mua2-nx (2026-12-15): the auto CPU boost releases the clock out of focus (switch_cpu_boost.h).
      rex::ui::switch_cpu_boost::SetFocused(appletGetFocusState() == AppletFocusState_InFocus);
      break;
    case AppletHookType_OnResume:
      REXLOG_INFO("Switch: resumed");
      focus_changed_ = true;
      rex::ui::switch_cpu_boost::SetFocused(appletGetFocusState() == AppletFocusState_InFocus);
      break;
    case AppletHookType_OnExitRequest:
      REXLOG_INFO("Switch: exit requested");
      // mua2-nx (2026-12-15; 2026-12-16 with the exit lock): the boost's clocks back first, then the system may end
      // the process.
      rex::ui::switch_cpu_boost::Release(" (exit request)");
      std::fflush(stderr);
      UnlockExit();
      break;
    default:
      break;
  }
}

void SwitchWindowedAppContext::ProcessQuitRequest() {
  // Use the normal close-request path rather than terminating the loop
  // directly. Window listeners use OnClosing to stop guest, audio and GPU
  // threads; bypassing it leaves the process hanging during teardown.
  if (quit_requested_) {
    return;
  }
  quit_requested_ = true;
  const std::vector<WindowSwitch*> windows = windows_;
  for (WindowSwitch* window : windows) {
    if (IsRegistered(window)) {
      window->HandleCloseRequest();
    }
  }
  if (windows_.empty() && !HasQuitFromUIThread()) {
    QuitFromUIThread();
  }
}

int SwitchWindowedAppContext::RunMainMessageLoop() {
  while (!HasQuitFromUIThread()) {
    s32 index = -1;
    if (impl_->has_display_resolution_event) {
      waitMulti(&index, kWaitTimeoutNs, waiterForUEvent(&impl_->wakeup),
                waiterForEvent(appletGetMessageEvent()),
                waiterForEvent(&impl_->display_resolution_changed));
    } else {
      waitMulti(&index, kWaitTimeoutNs, waiterForUEvent(&impl_->wakeup),
                waiterForEvent(appletGetMessageEvent()));
    }
    if (impl_->has_display_resolution_event &&
        R_SUCCEEDED(eventWait(&impl_->display_resolution_changed, 0))) {
      // Cleared explicitly: an event that stayed signaled would turn the wait
      // above into a busy loop.
      eventClear(&impl_->display_resolution_changed);
      display_changed_ = true;
    }
    // And the same if what changed is Reverse-NX, which signals no event.
    {
      const bool docked = rex::ui::switch_saltynx::BaseMode(
          appletGetOperationMode() == AppletOperationMode_Console);
      if (!impl_->effective_seen_docked) {
        impl_->effective_seen_docked = true;
        impl_->effective_docked = docked;
      } else if (docked != impl_->effective_docked) {
        impl_->effective_docked = docked;
        REXLOG_INFO("Switch: Reverse-NX now says {}: changing the window size",
                    docked ? "docked" : "handheld");
        display_changed_ = true;
      }
    }

    // Processes a queued applet message and runs the hooks (appletMainLoop's two steps, with the message logged).
    {
      u32 msg = 0;
      if (R_SUCCEEDED(appletGetMessage(&msg))) {
        LogAppletMessage(msg);
        if (!appletProcessMessage(msg)) {
          ProcessQuitRequest();
        }
      }
    }

    ExecutePendingFunctionsFromUIThread();
    if (HasQuitFromUIThread()) {
      break;
    }

    const std::vector<WindowSwitch*> windows = windows_;
    if (display_changed_) {
      display_changed_ = false;
      for (WindowSwitch* window : windows) {
        if (IsRegistered(window)) {
          window->HandleDisplayModeChange();
        }
      }
    }
    if (focus_changed_) {
      focus_changed_ = false;
      const bool has_focus = appletGetFocusState() == AppletFocusState_InFocus;
      for (WindowSwitch* window : windows) {
        if (IsRegistered(window)) {
          window->HandleFocusChange(has_focus);
        }
      }
    }
    for (WindowSwitch* window : windows) {
      if (IsRegistered(window)) {
        window->HandlePendingPaint();
      }
    }
  }
  return EXIT_SUCCESS;
}

}  // namespace rex::ui
