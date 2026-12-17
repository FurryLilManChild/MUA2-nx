# mua2-nx: the not-exact forms and their censuses

The base's faster forms that are not bit-exact (renut-nx docs/banjo-near-exact.md and docs/ultimate/off-by-default.md
section 2), each checked on Marvel: Ultimate Alliance 2 before it is turned on. The PC build runs the exact forms and
counts what each faster form would change (`banjo_diag_runtime_census = true`, the "[census]" lines every 10 s).

**Rule (the user's):** a form is on only with its census done and written here; a form whose census counts stays off
until the user decides, with its sites below.

**Decision (the user, 2026-12-10, for the stock-clock 30 fps target):** "Yes, if the check is clean": a near-exact
form whose PC census counts 0 over the gameplay route is ON by default in the Switch build.

**Found 2026-12-10:** the table below says "on in the cleared set" for #1, #2, #17, #41, #42 and #5, but no Switch
build ever had them: BLUR_NEAR_EXACT is OFF in app/out/switch, switch_pgogen and switch_pgouse. The next code build
turns on exactly that set (BLUR_NEAR_EXACT=ON, BLUR_NX_ONLY = the six). The "ssasr stale frame words: 0" row was
counted with the frame elisions off (nothing elided, nothing to poison), so it clears nothing: the elisions get their
own census run (out/pc_runs/stale1).

## The run

- **cg13_census2** (2026-12-07 23:47 to 23:54, PC build of dc91545e, emulated GPU `--gpu_plugin=xenos`, D3D12):
  `tools/cg13_census_local.ps1 -Seconds 420 -Script <route> -Sticks 280 -Extra "--gpu_plugin=xenos"`. Route: title,
  Play Game, Begin Story, Yes, A every 6 s through the intro cutscene into the first level, then from 280 s both sticks
  wandering at random and X (attack) every 3 s until 400 s. 41 windows of 10 s; gameplay from about 280 s.
- (cg13_census, the run before it, is void: `powershell -File` mangled the long argument list and the game ran without
  a GPU; called in-process from then on.)

## The table

| Item | Switch | Census (cg13_census2) | Sites | Verdict | In the build |
|---|---|---|---|---|---|
| CG-13 | `BLUR_FPCR_ONE_MODE` (CMake; ON on the Switch in the base since port 133) | **1 of 41 windows** (23:50:59, the load into the first level): 1 FPU region of 211,061 that second, 0 any-mode cold paths; about 300,000 flush-mode switches a second in game code that the Switch build leaves out | game code: sub_82282350 (9), sub_82282590 (1), sub_829CB668 (1), sub_829CB328 (1), all `vmulfp128` / `vmaddfp` (VMX: the Xenon's vector unit flushes denormals itself), sub_82822EB0 (2, after `bl 0x8227c890`); the rest are banjo::FormsSelfCheck's own deliberate ones at start-up | no scalar result of the game's that matters: kept ON (the base's default) | on |
| #1 signalling NaNs at float copy stores | `REX_NX_SNAN_PASS` | 0 | none | cleared | on in the cleared set |
| #2 NaNs into float-to-integer conversions | `REX_NX_FCTI_NO_NAN` | 0 | none | cleared | on in the cleared set |
| #17 divisions by zero, INT_MIN / -1 | `REX_NX_DIV_NO_CHECK` | 0 signed, 0 INT_MIN / -1, 0 unsigned | none | cleared | on in the cleared set |
| #41 float compares with a NaN | `REX_NX_FCMP_NO_UN` | 0 | none | cleared | on in the cleared set |
| #42 vector max/min lanes that differ | `REX_NX_VMINMAX_FAST` | 0 of 28,478 | none | cleared | on in the cleared set |
| #3 / #4 FPSCR writes and reads | (the mode tracking) | 0 writes, 0 reads; rounding mode never written | none | cleared | as the base |
| #5 integer compares copying XER[SO] = 1 | `REX_NX_XER_SO_ZERO` | 0 | none | cleared | on in the cleared set |
| ssasr single ops on a non-single input | (ssasr relaxed singles) | 13 of 1,144,203,277; all 13 gave the exact result | none | cleared | as the base |
| ssasr stale frame words | (frame elisions' poison check) | 0 poison stores, 0 loads of one | none | cleared | as the base |
| #32 compare-and-swaps by one thread | (guest_cas) | 65,253 of 65,536 tabled words written by one thread only; the table filled (8.8 million CAS not tabled) | not recorded | informative only | as the base |
| #57 / #34 zero-timeout polls | (wait keys) | 3,688,493 polls, 3,676,050 timed out (then a yield) | not recorded | informative: a polling thread exists (worth a look before the wait keys) | as the base |
| #38 card marks | (localized copies' run marks) | 6.5 billion card marks, 0 run marks (no copies yet) | none | nothing to decide until copies exist | as the base |
| #43 exp memo, #49 resampling | | 0, 0 | none | no use in this game | off |
| mua2_renut_lut_readback (Renut) | `mua2_renut_lut_readback` (cvar, default on) | the colour-grading LUT (1024x32 resolve sampled as 32x32x32) read back every frame | one resolve | the 3D texture reads the LUT one or two frames late; off draws the 3D scene black, so it stays on | on |
| Generated-code self-checks | (verify lines) | 41.3 million read-only constant loads, r1 mirror after 485 million calls, 20 million stack forwards, 888 million proven flush checks: **0 differences** | none | clean | as built |

## Threading keys (the porting prompt's step 7 k)

Averaged over the windows: handle lookups 49,478 a second (831 found the lock taken), critical-section waits 4,
mutant waits 15, PulseEvent 27.0, SignalObjectAndWait on an event 0.0. The census clears
`kernel_handle_lookup_striped` (to be turned on after its own check run: PC, then Ryujinx). The PC check run
(2026-12-08, out/pc_runs/striped1: Renut, the gameplay route to 330 s, `--kernel_handle_lookup_striped=true`) is
clean against out/pc_runs/inst1 with it off: 0 errors in both, the same 58 route presses, 30.00 fps (1 % lows 18.9 to
22.0 fps with it, 18.3 to 21.3 fps without), the first level drawn the same. The Ryujinx half cannot run on this PC
(EmuDeck's stock Ryujinx stops at the guest memory arena), so it stays off in the first package: one line,
`kernel_handle_lookup_striped = true` in mua2.toml, for the console's second session (an A/B there decides).
The other three threading keys are under their thresholds (critical-section waits 4 a second, mutant waits 15,
SignalObjectAndWait on an event 0) and stay off. `thread_event_pulse_exact`
matters here (27 PulseEvent a second): leave it at the base's exact setting.

## The checks of ports 413-459 (the porting prompt's step 7 l, 2026-12-08)

From the code generation's log and the two Renut gameplay runs (out/pc_runs/inst1 and striped1, 330 s each, the
route into the first level). Each Renut line below is logged at its first event and then at each power of two, so no
line means a count of 0.

| Check | Numbers | Verdict |
| --- | --- | --- |
| Merged vector loads (port 438) | localize_native: 0 lvlx/lvrx/vor triples in 0 copies | nothing to verify until machine copies exist |
| The guard's prefix re-run (port 439) | no machine copies | nothing to check yet |
| renut_color_info_epoch (port 449) | no line: 0 surface epoch raises | nothing to act on |
| ssasr_oob_triangles kept whole (ports 394, 448) | no line: 0 | nothing to act on |
| renut_fetch_spec_hi_fallback (port 445) | no line on the PC; counts on the console only with the DKSH cache | console log decides |
| Texture checks after a CPU lock (ports 407, 447) | no line: 0 | nothing to decide |
| Record heap could not be reserved (port 441) | no line: the 64 MiB reserved | keep the defaults |
| kernel_spinlock_raw_direct (port 422) | no line: 0 | none expected, none seen |
| renut_restore_stencil (port 442) | MUA2 does not turn sasrt_renut_depth_restore on | not applicable |

## Not run yet

#9 r1 assumed preserved, ABI trust in the copies, the stack-frame elisions and the link-register elision in the bulk
copies need localized copies and a console profile first (step 6); they stay off.
