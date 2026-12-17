/**
 ******************************************************************************
 * Xenia : Xbox 360 Emulator Research Project                                 *
 ******************************************************************************
 * Copyright 2022 Ben Vanik. All rights reserved.                             *
 * Released under the BSD license - see LICENSE in the root for more details. *
 ******************************************************************************
 *
 * @modified    Tom Clay, 2026 - Adapted for ReXGlue runtime
 */

#include <algorithm>
#include <mutex>
#include <vector>
#include <rex/latched_switch.h>  // port 459

#include <rex/chrono/clock.h>
#include <rex/cvar.h>
#include <rex/logging.h>  // port 534
#include <rex/memory/utils.h>
#include <rex/stream.h>
#include <rex/system/thread_state.h>
#include <rex/system/kernel_state.h>
#include <rex/system/util/string_utils.h>  // For TranslateAnsiStringAddress
#include <rex/system/wait_registry.h>
#include <rex/system/xobject.h>
#include <rex/system/stale_stash_rule.h>  // port 534 (tested)
// #include <rex/kernel/xboxkrnl/private.h>  // TODO: JIT only
#include <rex/system/xenumerator.h>
#include <rex/system/xevent.h>
#include <rex/system/xfile.h>
#include <rex/system/xmodule.h>
#include <rex/system/xmutant.h>
#include <rex/system/xnotifylistener.h>
#include <rex/system/xsemaphore.h>
#include <rex/system/xsymboliclink.h>
#include <rex/system/xthread.h>
#include <rex/sys_counters.h>

#include "global_lock_spin.h"

// Port 534 (wwe2k14-nx, its 7a289a92; rex/system/stale_stash_rule.h): a stashed handle is answered for an event,
// mutant or semaphore header only when it names a live object of that kind; a critical section's initialisation clears
// the wait list words (kernel/xboxkrnl/xboxkrnl_rtl.cpp).
REXCVAR_DEFINE_BOOL(kernel_stale_stash_check, true, "Kernel",
                    "A dispatcher header's stashed handle (memory that once held a kernel object) is used for an "
                    "event, mutant or semaphore only when it names a live object of that kind, else a new object "
                    "replaces it; a critical section's initialisation clears its stash, as the 360 kernel's does. "
                    "false: any stash is used as it is (a reused section could signal another object)")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

// Port 472: see SetMutexReleasedDuringGuestWaits (rex/system/xobject.h).
namespace {
thread_local std::mutex* t_mutex_released_during_waits = nullptr;
// Gives the thread's mutex up for one blocking wait (none for a poll, which does not block).
class GuestWaitRelease {
 public:
  explicit GuestWaitRelease(bool blocks) : mutex_(blocks ? t_mutex_released_during_waits : nullptr) {
    if (mutex_)
      mutex_->unlock();
  }
  ~GuestWaitRelease() {
    if (mutex_)
      mutex_->lock();
  }
  GuestWaitRelease(const GuestWaitRelease&) = delete;
  GuestWaitRelease& operator=(const GuestWaitRelease&) = delete;

 private:
  std::mutex* mutex_;
};
}  // namespace

void rex::system::SetMutexReleasedDuringGuestWaits(std::mutex* mutex) {
  t_mutex_released_during_waits = mutex;
}

// Port 166 (from fnxf_xiii): a wait with an absolute timeout (a guest system time) waits until that time; it timed out
// at once before (0 ms). A fix, so off by default here.
REXCVAR_DEFINE_BOOL(banjo_wait_absolute_timeouts, false, "Kernel",
                    "A guest wait with an absolute timeout waits until that time by the guest clock (off: it times out "
                    "at once, as before)");

// Port 167 (from fnxf_xiii, its notes of 2026-10-22 and 10-25): wait_registry.h WaitGuestCallers.
void rex::system::waitreg::WaitGuestCallers(uint32_t out[5]) {
  for (int i = 0; i < 5; ++i)
    out[i] = 0;
  auto* thread = rex::system::XThread::GetCurrentThread();
  auto* ts = rex::runtime::ThreadState::Get();
  if (!thread || !ts || !ts->context() || !thread->is_guest_thread())
    return;
  out[0] = uint32_t(ts->context()->lr);
  // The guest stack's back chain: each frame's word 0 is the caller's r1, and a function that calls saves its LR at
  // -8 from that. Only inside the thread's own stack (KTHREAD stack_limit..stack_base): the outermost frame's back
  // chain points at the stack's top, past which nothing is mapped (fnxf_xiii read guest 0x70300000 there and faulted).
  auto* kt = thread->guest_object<rex::system::X_KTHREAD>();
  const uint32_t stack_high = kt ? uint32_t(kt->stack_base) : 0, stack_low = kt ? uint32_t(kt->stack_limit) : 0;
  auto in_stack = [&](uint32_t a) { return stack_low && a >= stack_low && a + 4 <= stack_high; };
  auto* mem = rex::system::kernel_state()->memory();
  uint32_t frame = ts->context()->r1.u32;
  for (int i = 1; i < 5 && in_stack(frame); ++i) {
    const uint32_t prev = rex::memory::load_and_swap<uint32_t>(mem->TranslateVirtual(frame));
    if (prev <= frame || !in_stack(prev - 8))
      break;
    out[i] = rex::memory::load_and_swap<uint32_t>(mem->TranslateVirtual(prev - 8));
    frame = prev;
  }
}

// mua2-nx (2026-12-14, the busiest fight: the Main XThread waits in about 31 % of its samples, most of them in the
// game's semaphore wrapper sub_822E7400, and nothing said for whom): the main thread's blocking waits, each one's time
// added up by the object waited on, with the host thread that last set or released that object (wait_registry's
// signal record) and the guest callers as far as the back chain gives them (the codegen elides some LR saves: a hint,
// 0 when unknown). One report every 10 s, the top 12 by time. Measurement only: no wait changes.
REXCVAR_DEFINE_BOOL(mua2_wait_census, false, "Mua2/Diagnostics",
                    "Log every 10 s what the game's main thread waited on (object, its last setter's thread, time). "
                    "Measurement only")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

#if defined(__SWITCH__)
extern "C" const char* RexSwitchThreadNameForHandle(uint32_t handle);  // switch_perf.cpp
#endif

namespace {
struct WaitCensusEntry {
  uint32_t handle = 0, type = 0, site = 0;          // site: the guest caller above the wait wrappers (key)
  uint32_t callers[4] = {};                         // the guest LR and three callers above it (the latest)
  uint32_t setter = 0, setter_lr = 0;               // the latest last setter (host thread) and its guest LR
  uint32_t setter_changes = 0;                      // how often the last setter differed from the previous one
  uint64_t ns = 0, max_ns = 0;
  uint32_t count = 0;
};
constexpr size_t kWaitCensus = 64;
WaitCensusEntry g_wait_census[kWaitCensus];  // the main thread alone writes and reads these
size_t g_wait_census_used = 0;
uint64_t g_wait_census_ns = 0, g_wait_census_lost_ns = 0, g_wait_census_waits = 0, g_wait_census_since = 0;

const char* WaitTypeName(uint32_t type) {
  switch (rex::system::XObject::Type(type)) {
    case rex::system::XObject::Type::Event: return "event";
    case rex::system::XObject::Type::Semaphore: return "semaphore";
    case rex::system::XObject::Type::Mutant: return "mutant";
    case rex::system::XObject::Type::Thread: return "thread";
    case rex::system::XObject::Type::Timer: return "timer";
    default: return "object";
  }
}

std::string WaitSetterName(uint32_t setter) {
  if (!setter) return "unknown (never set while recorded)";
#if defined(__SWITCH__)
  const char* name = RexSwitchThreadNameForHandle(setter);
  if (name && name[0]) return fmt::format("'{}'", name);
#endif
  return fmt::format("host thread {:X}", setter);
}

void WaitCensusReport(uint64_t span_ns) {
  size_t order[kWaitCensus];
  for (size_t i = 0; i < g_wait_census_used; ++i) order[i] = i;
  std::sort(order, order + g_wait_census_used,
            [](size_t a, size_t b) { return g_wait_census[a].ns > g_wait_census[b].ns; });
  const double span_s = double(span_ns) / 1e9;
  REXLOG_INFO("[mua2 waits] Main XThread, {:.1f} s: {} blocking waits, {:.1f} ms in all ({:.1f} ms a second); not "
              "kept (table full) {:.1f} ms",
              span_s, g_wait_census_waits, double(g_wait_census_ns) / 1e6,
              span_s > 0 ? double(g_wait_census_ns) / 1e6 / span_s : 0.0, double(g_wait_census_lost_ns) / 1e6);
  for (size_t k = 0; k < g_wait_census_used && k < 12; ++k) {
    const WaitCensusEntry& e = g_wait_census[order[k]];
    REXLOG_INFO("[mua2 waits]   {:7.1f} ms {:5} waits (max {:6.2f} ms) on {} {:08X}; set last by {} at guest {:08X} "
                "({} setter changes); waiter's guest callers {:08X} <- {:08X} <- {:08X} <- {:08X}",
                double(e.ns) / 1e6, e.count, double(e.max_ns) / 1e6, WaitTypeName(e.type), e.handle,
                WaitSetterName(e.setter), e.setter_lr, e.setter_changes, e.callers[0], e.callers[1], e.callers[2],
                e.callers[3]);
  }
  g_wait_census_used = 0;
  g_wait_census_ns = g_wait_census_lost_ns = g_wait_census_waits = 0;
}

void WaitCensusAdd(uint32_t handle, uint32_t type, uint64_t started_ns, uint64_t ended_ns) {
  namespace wr = rex::system::waitreg;
  uint32_t callers[5] = {};
  wr::WaitGuestCallers(callers);
  const wr::SignalView sig = wr::FindSignal(handle);
  const uint64_t ns = ended_ns - started_ns;
  const uint32_t site = callers[2];
  WaitCensusEntry* e = nullptr;
  for (size_t i = 0; i < g_wait_census_used; ++i) {
    if (g_wait_census[i].handle == handle && g_wait_census[i].site == site) {
      e = &g_wait_census[i];
      break;
    }
  }
  if (!e && g_wait_census_used < kWaitCensus) {
    e = &g_wait_census[g_wait_census_used++];
    *e = WaitCensusEntry{};
    e->handle = handle;
    e->type = type;
    e->site = site;
  }
  ++g_wait_census_waits;
  g_wait_census_ns += ns;
  if (e) {
    e->ns += ns;
    if (ns > e->max_ns) e->max_ns = ns;
    ++e->count;
    for (int i = 0; i < 4; ++i) e->callers[i] = callers[i];
    if (e->setter && sig.last_setter != e->setter) ++e->setter_changes;
    e->setter = sig.last_setter;
    e->setter_lr = sig.last_set_lr;
  } else {
    g_wait_census_lost_ns += ns;
  }
  if (!g_wait_census_since) g_wait_census_since = ended_ns;
  if (ended_ns - g_wait_census_since >= 10'000'000'000ull) {
    WaitCensusReport(ended_ns - g_wait_census_since);
    g_wait_census_since = ended_ns;
  }
}
}  // namespace

REXCVAR_DECLARE(bool, kernel_handle_lookup_striped);  // port 401: system/util/object_table.cpp

namespace rex::system {

void ApplyGuestCoreLayoutAtWait();  // dishonored-nx (sa2-nx's; port 103): xthread.cpp, RexSetGuestThreadCoreLayout

XObject::XObject(Type type) : kernel_state_(nullptr), pointer_ref_count_(1), type_(type) {
  handles_.reserve(10);
}

XObject::XObject(KernelState* kernel_state, Type type)
    : kernel_state_(kernel_state),
      type_(type),
      pointer_ref_count_(1),
      guest_object_ptr_(0),
      allocated_guest_object_(false) {
  handles_.reserve(10);

  // TODO: Assert kernel_state != nullptr in this constructor.
  if (kernel_state) {
    kernel_state->object_table()->AddHandle(this, nullptr);
  }
}

XObject::~XObject() {
  // TODO: these are being asserted true... find out why
  // assert_true(handles_.empty());
  // assert_zero(pointer_ref_count_);

  if (allocated_guest_object_) {
    uint32_t ptr = guest_object_ptr_ - sizeof(X_OBJECT_HEADER);
    auto header = memory()->TranslateVirtual<X_OBJECT_HEADER*>(ptr);

    // Free the object creation info
    if (header->object_type_ptr) {
      memory()->SystemHeapFree(header->object_type_ptr);
    }

    memory()->SystemHeapFree(ptr);
  }
}

rex::Runtime* XObject::emulator() const {
  return kernel_state_->emulator_;
}
KernelState* XObject::kernel_state() const {
  return kernel_state_;
}
rex::memory::Memory* XObject::memory() const {
  return kernel_state_->memory();
}

XObject::Type XObject::type() const {
  return type_;
}

void XObject::RetainHandle() {
  kernel_state_->object_table()->RetainHandle(handles_[0]);
}

bool XObject::ReleaseHandle() {
  // FIXME: Return true when handle is actually released.
  return kernel_state_->object_table()->ReleaseHandle(handles_[0]) == X_STATUS_SUCCESS;
}

X_STATUS XObject::Delete() {
  if (kernel_state_ == nullptr) {
    // Fake return value for api-scanner
    return X_STATUS_SUCCESS;
  } else {
    if (!name_.empty()) {
      kernel_state_->object_table()->RemoveNameMapping(name_);
    }
    return kernel_state_->object_table()->RemoveHandle(handles_[0]);
  }
}

bool XObject::SaveObject(stream::ByteStream* stream) {
  stream->Write<uint32_t>(allocated_guest_object_);
  stream->Write<uint32_t>(guest_object_ptr_);

  stream->Write(uint32_t(handles_.size()));
  stream->Write(&handles_[0], handles_.size() * sizeof(X_HANDLE));

  return true;
}

bool XObject::RestoreObject(stream::ByteStream* stream) {
  allocated_guest_object_ = stream->Read<uint32_t>() > 0;
  guest_object_ptr_ = stream->Read<uint32_t>();

  handles_.resize(stream->Read<uint32_t>());
  stream->Read(&handles_[0], handles_.size() * sizeof(X_HANDLE));

  // Restore our pointer to our handles in the object table.
  for (size_t i = 0; i < handles_.size(); i++) {
    kernel_state_->object_table()->RestoreHandle(handles_[i], this);
  }

  return true;
}

object_ref<XObject> XObject::Restore(KernelState* kernel_state, Type type,
                                     stream::ByteStream* stream) {
  switch (type) {
    case Type::Enumerator:
      break;
    case Type::Event:
      return XEvent::Restore(kernel_state, stream);
    case Type::File:
      return XFile::Restore(kernel_state, stream);
    case Type::IOCompletion:
      break;
    case Type::Module:
      return XModule::Restore(kernel_state, stream);
    case Type::Mutant:
      return XMutant::Restore(kernel_state, stream);
    case Type::NotifyListener:
      return XNotifyListener::Restore(kernel_state, stream);
    case Type::Semaphore:
      return XSemaphore::Restore(kernel_state, stream);
    case Type::Session:
      break;
    case Type::Socket:
      break;
    case Type::SymbolicLink:
      return XSymbolicLink::Restore(kernel_state, stream);
    case Type::Thread:
      return XThread::Restore(kernel_state, stream);
    case Type::Timer:
      break;
    case Type::Undefined:
      break;
  }

  assert_always("No restore handler exists for this object!");
  return nullptr;
}

void XObject::SetAttributes(uint32_t obj_attributes_ptr) {
  if (!obj_attributes_ptr) {
    return;
  }

  auto name = util::TranslateAnsiStringAddress(
      memory(),
      memory::load_and_swap<uint32_t>(memory()->TranslateVirtual(obj_attributes_ptr + 4)));
  if (!name.empty()) {
    name_ = std::string(name);
    kernel_state_->object_table()->AddNameMapping(name_, handles_[0]);
  }
}

uint32_t XObject::TimeoutTicksToMs(int64_t timeout_ticks) {
  if (timeout_ticks > 0) {
    // Absolute time, based on January 1, 1601.
    if (REXCVAR_GET(banjo_wait_absolute_timeouts)) {
      // Port 166 (from fnxf_xiii): the time left until then by the guest system clock (0 when it has passed).
      const int64_t now = static_cast<int64_t>(rex::chrono::Clock::QueryGuestSystemTime());
      if (timeout_ticks <= now)
        return 0;
      const uint64_t ms = static_cast<uint64_t>(timeout_ticks - now) / 10000;
      return ms >= 0xFFFFFFFEull ? 0xFFFFFFFEu : static_cast<uint32_t>(ms);
    }
    // TODO(benvanik): convert time to relative time.
    assert_always();
    return 0;
  } else if (timeout_ticks < 0) {
    // Relative time.
    return (uint32_t)(-timeout_ticks / 10000);  // Ticks -> MS
  } else {
    return 0;
  }
}

X_STATUS XObject::Wait(uint32_t wait_reason, uint32_t processor_mode, uint32_t alertable,
                       uint64_t* opt_timeout) {
  ApplyGuestCoreLayoutAtWait();  // dishonored-nx (sa2-nx's; port 103)
  REX_SYS_CENSUS(rex::syscount::kCensusWait, 1);
  if (type_ == Type::Mutant) REX_SYS_CENSUS(rex::syscount::kCensusMutantWait, 1);  // port 405
  auto wait_handle = GetWaitHandle();
  if (!wait_handle) {
    // Object doesn't support waiting.
    return X_STATUS_SUCCESS;
  }

  auto timeout_ms = opt_timeout ? std::chrono::milliseconds(chrono::Clock::ScaleGuestDurationMillis(
                                      TimeoutTicksToMs(*opt_timeout)))
                                : std::chrono::milliseconds::max();

  XThread::CheckTitleTermination();
  // blur-nx (2026-11-14, rex/system/wait_registry.h): the stall dumps' record of a blocked wait (polls are not marked).
  waitreg::Begin(handles_.empty() ? 0u : uint32_t(handles_[0]), uint32_t(type_), 1, waitreg::kWaitOne,
                 opt_timeout ? int64_t(timeout_ms.count()) : -1);
  // Port 592 (Theft4-NX U45): the object's guest address (an event inside a guest critical section: the dump names the
  // section's owner) and this thread's KTHREAD, while the watchdog notes the waits (timeout 0: Begin noted nothing).
  if (waitreg::ObjectNotesOn() && timeout_ms.count() != 0) [[unlikely]] {
    XThread* self = XThread::IsInThread() ? XThread::GetCurrentThread() : nullptr;
    waitreg::NoteObjectSlow(guest_object_ptr_,
                            guest_object_ptr_ ? memory()->TranslateVirtual<const uint8_t*>(guest_object_ptr_) : nullptr,
                            self ? self->guest_object() : 0u);
  }
  // mua2-nx (2026-12-14): mua2_wait_census, the main thread's blocking waits only.
  static const bool census_on = REXCVAR_GET(mua2_wait_census);
  XThread* census_thread =
      (census_on && timeout_ms.count() != 0 && XThread::IsInThread()) ? XThread::GetCurrentThread() : nullptr;
  if (census_thread && !census_thread->main_thread()) census_thread = nullptr;
  const uint64_t census_start = census_thread ? waitreg::NowNs() : 0;
  auto result = [&] {
    const GuestWaitRelease release(timeout_ms.count() != 0);  // port 472
    return rex::thread::Wait(wait_handle, alertable ? true : false, timeout_ms);
  }();
  waitreg::End();
  if (census_thread)
    WaitCensusAdd(handles_.empty() ? 0u : uint32_t(handles_[0]), uint32_t(type_), census_start, waitreg::NowNs());
  XThread::CheckTitleTermination();
  // blur-nx (2026-11-13, #57 / #34's census, PC): polls, and their timeouts.
  const bool poll = timeout_ms.count() == 0;
  if (poll) REX_SYS_CENSUS(rex::syscount::kCensusWaitPoll, 1);
  switch (result) {
    case rex::thread::WaitResult::kSuccess:
      REX_SYS_CENSUS(rex::syscount::kCensusWaitSignalled, 1);
      WaitCallback();
      return X_STATUS_SUCCESS;
    case rex::thread::WaitResult::kUserCallback:
      // Or X_STATUS_ALERTED?
      return X_STATUS_USER_APC;
    case rex::thread::WaitResult::kTimeout:
      if (poll) REX_SYS_CENSUS(rex::syscount::kCensusWaitPollTimeout, 1);
      rex::thread::MaybeYield();
      return X_STATUS_TIMEOUT;
    default:
    case rex::thread::WaitResult::kAbandoned:
    case rex::thread::WaitResult::kFailed:
      return X_STATUS_ABANDONED_WAIT_0;
  }
}

X_STATUS XObject::SignalAndWait(XObject* signal_object, XObject* wait_object, uint32_t wait_reason,
                                uint32_t processor_mode, uint32_t alertable,
                                uint64_t* opt_timeout) {
  ApplyGuestCoreLayoutAtWait();  // dishonored-nx (sa2-nx's; port 103)
  if (wait_object->type() == Type::Event) {  // port 405: thread_event_pulse_exact's arm acts on these
    REX_SYS_CENSUS(rex::syscount::kCensusSignalWaitEvent, 1);
    REX_SYS_SWITCH_COUNT(rex::syscount::kSwitchSignalWaitEvent, 1);
  }
  auto timeout_ms = opt_timeout ? std::chrono::milliseconds(chrono::Clock::ScaleGuestDurationMillis(
                                      TimeoutTicksToMs(*opt_timeout)))
                                : std::chrono::milliseconds::max();

  // blur-nx (2026-11-14, rex/system/wait_registry.h): the stall dumps' record of a blocked wait (polls are not marked).
  waitreg::NoteSignalOf(signal_object,
                        signal_object->type() == Type::Event ? uint32_t(waitreg::kSet) : uint32_t(waitreg::kRelease));
  waitreg::Begin(wait_object->handles_.empty() ? 0u : uint32_t(wait_object->handles_[0]), uint32_t(wait_object->type_), 1,
                 waitreg::kSignalAndWait, opt_timeout ? int64_t(timeout_ms.count()) : -1);
  auto result = [&] {
    const GuestWaitRelease release(timeout_ms.count() != 0);  // port 472
    return rex::thread::SignalAndWait(signal_object->GetWaitHandle(), wait_object->GetWaitHandle(),
                                      alertable ? true : false, timeout_ms);
  }();
  waitreg::End();
  switch (result) {
    case rex::thread::WaitResult::kSuccess:
      wait_object->WaitCallback();
      return X_STATUS_SUCCESS;
    case rex::thread::WaitResult::kUserCallback:
      // Or X_STATUS_ALERTED?
      return X_STATUS_USER_APC;
    case rex::thread::WaitResult::kTimeout:
      rex::thread::MaybeYield();
      return X_STATUS_TIMEOUT;
    default:
    case rex::thread::WaitResult::kAbandoned:
    case rex::thread::WaitResult::kFailed:
      return X_STATUS_ABANDONED_WAIT_0;
  }
}

X_STATUS XObject::WaitMultiple(uint32_t count, XObject** objects, uint32_t wait_type,
                               uint32_t wait_reason, uint32_t processor_mode, uint32_t alertable,
                               uint64_t* opt_timeout) {
  ApplyGuestCoreLayoutAtWait();  // dishonored-nx (sa2-nx's; port 103)
  // port 59 (2026-11-10, from LostOdysseyRecomp 299ac550): no heap allocation per call: up to 64 objects
  // (the 360's MAXIMUM_WAIT_OBJECTS) on the stack, more on the heap as before (newlib's malloc has one lock
  // for every thread).
  rex::thread::WaitHandle* inline_handles[64];
  std::vector<rex::thread::WaitHandle*> heap_handles;
  rex::thread::WaitHandle** wait_handles = inline_handles;
  if (count > 64) {
    heap_handles.resize(count);
    wait_handles = heap_handles.data();
  }
  for (size_t i = 0; i < count; ++i) {
    wait_handles[i] = objects[i]->GetWaitHandle();
    assert_not_null(wait_handles[i]);
  }

  auto timeout_ms = opt_timeout ? std::chrono::milliseconds(chrono::Clock::ScaleGuestDurationMillis(
                                      TimeoutTicksToMs(*opt_timeout)))
                                : std::chrono::milliseconds::max();

  XThread::CheckTitleTermination();
  // blur-nx (2026-11-14, rex/system/wait_registry.h): the stall dumps' record of a blocked wait (polls are not marked).
  waitreg::Begin(count == 0 || objects[0]->handles_.empty() ? 0u : uint32_t(objects[0]->handles_[0]),
                 count == 0 ? 0u : uint32_t(objects[0]->type_), count, wait_type ? waitreg::kWaitAny : waitreg::kWaitAll,
                 opt_timeout ? int64_t(timeout_ms.count()) : -1);
  if (wait_type) {
    auto result = [&] {
      const GuestWaitRelease release(timeout_ms.count() != 0);  // port 472
      return rex::thread::WaitAny(wait_handles, count, alertable ? true : false, timeout_ms);
    }();
    waitreg::End();
    XThread::CheckTitleTermination();
    switch (result.first) {
      case rex::thread::WaitResult::kSuccess:
        objects[result.second]->WaitCallback();

        return X_STATUS(result.second);
      case rex::thread::WaitResult::kUserCallback:
        // Or X_STATUS_ALERTED?
        return X_STATUS_USER_APC;
      case rex::thread::WaitResult::kTimeout:
        rex::thread::MaybeYield();
        return X_STATUS_TIMEOUT;
      default:
      case rex::thread::WaitResult::kAbandoned:
        return X_STATUS(X_STATUS_ABANDONED_WAIT_0 + result.second);
      case rex::thread::WaitResult::kFailed:
        return X_STATUS_UNSUCCESSFUL;
    }
  } else {
    auto result = [&] {
      const GuestWaitRelease release(timeout_ms.count() != 0);  // port 472
      return rex::thread::WaitAll(wait_handles, count, alertable ? true : false, timeout_ms);
    }();
    waitreg::End();
    XThread::CheckTitleTermination();
    switch (result) {
      case rex::thread::WaitResult::kSuccess:
        for (uint32_t i = 0; i < count; i++) {
          objects[i]->WaitCallback();
        }

        return X_STATUS_SUCCESS;
      case rex::thread::WaitResult::kUserCallback:
        // Or X_STATUS_ALERTED?
        return X_STATUS_USER_APC;
      case rex::thread::WaitResult::kTimeout:
        rex::thread::MaybeYield();
        return X_STATUS_TIMEOUT;
      default:
      case rex::thread::WaitResult::kAbandoned:
      case rex::thread::WaitResult::kFailed:
        return X_STATUS_ABANDONED_WAIT_0;
    }
  }
}

uint8_t* XObject::CreateNative(uint32_t size) {
  auto global_lock = rex::thread::global_critical_region::AcquireDirect();

  uint32_t total_size = size + sizeof(X_OBJECT_HEADER);

  auto mem = memory()->SystemHeapAlloc(total_size);
  if (!mem) {
    // Out of memory!
    return nullptr;
  }

  allocated_guest_object_ = true;
  memory()->Zero(mem, total_size);
  SetNativePointer(mem + sizeof(X_OBJECT_HEADER), true);

  auto header = memory()->TranslateVirtual<X_OBJECT_HEADER*>(mem);

  auto object_type = memory()->SystemHeapAlloc(sizeof(X_OBJECT_TYPE));
  if (object_type) {
    // Set it up in the header.
    // Some kernel method is accessing this struct and dereferencing a member
    // @ offset 0x14
    header->object_type_ptr = object_type;
  }

  return memory()->TranslateVirtual(guest_object_ptr_);
}

void XObject::SetNativePointer(uint32_t native_ptr, bool uninitialized) {
  auto global_lock = rex::thread::global_critical_region::AcquireDirect();

  // If hit: We've already setup the native ptr with CreateNative!
  assert_zero(guest_object_ptr_);

  auto header = kernel_state_->memory()->TranslateVirtual<X_DISPATCH_HEADER*>(native_ptr);

  // Memory uninitialized, so don't bother with the check.
  if (!uninitialized) {
    assert_true(!(header->wait_list_blink & 0x1));
  }

  // Stash pointer in struct.
  // FIXME: This assumes the object has a dispatch header (some don't!)
  StashHandle(header, handle());

  guest_object_ptr_ = native_ptr;
}

namespace {

// Port 534: the stash rule's kind of an XObject (null: none).
StashKind StashKindOfObject(const XObject* object) {
  if (!object)
    return StashKind::kUnchecked;
  switch (object->type()) {
    case XObject::Type::Event:
      return StashKind::kEvent;
    case XObject::Type::Mutant:
      return StashKind::kMutant;
    case XObject::Type::Semaphore:
      return StashKind::kSemaphore;
    default:
      return StashKind::kUnchecked;
  }
}

bool StaleStashCheckOn() {
  static const bool on = REXCVAR_GET(kernel_stale_stash_check);
  return on;
}

}  // namespace

object_ref<XObject> XObject::GetNativeObject(KernelState* kernel_state, void* native_ptr,
                                             int32_t as_type) {
  assert_not_null(native_ptr);
  REX_SYS_CENSUS(rex::syscount::kCensusNativeObject, 1);

  // Unfortunately the XDK seems to inline some KeInitialize calls, meaning
  // we never see it and just randomly start getting passed events/timers/etc.
  // Luckily it seems like all other calls (Set/Reset/Wait/etc) are used and
  // we don't have to worry about PPC code poking the struct. Because of that,
  // we init on first use, store our handle in the struct, and dereference it
  // each time.
  // We identify this by setting wait_list_flink to a magic value. When set,
  // wait_list_blink will hold a handle to our object.

  auto header = reinterpret_cast<X_DISPATCH_HEADER*>(native_ptr);
  // Port 401 (sleeping-dogs-nx; with kernel_handle_lookup_striped, off): a header that already carries the stashed
  // handle's signature (StashHandle publishes it with a release store after the handle) is answered without the global
  // critical region.
  static std::atomic<int8_t> lock_free_latch{0};  // port 459: latched without a guard
  const bool lock_free = ::rex::LatchedFlag(lock_free_latch, [&] { return bool(REXCVAR_GET(kernel_handle_lookup_striped)); });
  constexpr uint32_t kSigBe = rex::byte_swap(static_cast<uint32_t>(kXObjSignature));
  if (lock_free && (reinterpret_cast<uintptr_t>(header) & 3u) == 0u) {
#if defined(__GNUC__) || defined(__clang__)
    const uint32_t flink_be =
        __atomic_load_n(reinterpret_cast<const uint32_t*>(&header->wait_list_flink),
                        __ATOMIC_ACQUIRE);
#else
    const uint32_t flink_be =
        std::atomic_ref<const uint32_t>(*reinterpret_cast<const uint32_t*>(&header->wait_list_flink))
            .load(std::memory_order_acquire);
#endif
    if (flink_be == kSigBe) {
      uint32_t handle = header->wait_list_blink;
      auto object = kernel_state->object_table()->LookupObject<XObject>(handle);
      // Port 534: a stash of the wrong kind, or naming nothing, goes to the locked path below, which replaces it.
      const int32_t kind_type = as_type == -1 ? int32_t(header->type) : as_type;
      if (StashAnswers(StaleStashCheckOn(), StashKindOfHeader(kind_type), bool(object),
                       StashKindOfObject(object.get())))
        return object;
    }
  }

  auto global_lock = AcquireGlobalSpin(rex::thread::global_critical_region::mutex());

  if (as_type == -1) {
    as_type = header->type;
  }

  if (header->wait_list_flink == kXObjSignature) {
    // Already initialized.
    uint32_t handle = header->wait_list_blink;
    auto object = kernel_state->object_table()->LookupObject<XObject>(handle);
    // Port 534 (wwe2k14-nx, kernel_stale_stash_check): an event, mutant or semaphore header's stash is answered only
    // when it names a live object of that kind. Memory that once held a kernel object keeps its stash when the game
    // places a new one there without initialising it through the kernel, and the typed callers cast without checking
    // (WWE 2K14: a critical section's release signalled another object, a deadlock; then an XEvent::Set ran a file
    // handle's Read). Otherwise a new object replaces the stash below.
    if (StashAnswers(StaleStashCheckOn(), StashKindOfHeader(as_type), bool(object), StashKindOfObject(object.get())))
      return object;
    static std::atomic<uint32_t> replaced{0};
    if (replaced.fetch_add(1, std::memory_order_relaxed) < 16)
      REXKRNL_WARN("[kobj] stale stashed handle {:08X} (object type {}) on a type {} header: a new object replaces it "
                   "(kernel_stale_stash_check)",
                   handle, object ? uint32_t(object->type()) : 0u, as_type);
  }
  {
    // First use (or a stale stash), create new.
    // https://www.nirsoft.net/kernel_struct/vista/KOBJECTS.html
    XObject* object = nullptr;
    switch (as_type) {
      case 0:  // EventNotificationObject
      case 1:  // EventSynchronizationObject
      {
        auto ev = new XEvent(kernel_state);
        ev->InitializeNative(native_ptr, header);
        object = ev;
      } break;
      case 2:  // MutantObject
      {
        auto mutant = new XMutant(kernel_state);
        mutant->InitializeNative(native_ptr, header);
        object = mutant;
      } break;
      case 5:  // SemaphoreObject
      {
        auto sem = new XSemaphore(kernel_state);
        auto success = sem->InitializeNative(native_ptr, header);
        // Can't report failure to the guest at late initialization:
        assert_true(success);
        object = sem;
      } break;
      case 3:   // ProcessObject
      case 4:   // QueueObject
      case 6:   // ThreadObject
      case 7:   // GateObject
      case 8:   // TimerNotificationObject
      case 9:   // TimerSynchronizationObject
      case 18:  // ApcObject
      case 19:  // DpcObject
      case 20:  // DeviceQueueObject
      case 21:  // EventPairObject
      case 22:  // InterruptObject
      case 23:  // ProfileObject
      case 24:  // ThreadedDpcObject
      default:
        assert_always();
        return NULL;
    }

    // Stash pointer in struct.
    // FIXME: This assumes the object contains a dispatch header (some don't!)
    StashHandle(header, object->handle());

    return object_ref<XObject>(object);
  }
}

}  // namespace rex::system
