# mua2-nx progress log

Newest first. Times are US Eastern, read from the system clock.

## 2026-12-17

- 14:58, 0.5.0 packaged for release (the user: "it's go time"; push and release on the user's word).
  - The release play test (installer-made package) had choppy sound in busy action that got worse the longer it
    played. The release writes no logs, so it is unmeasured; a logged session did not reproduce it. Ruled out:
    packing (none), the soft limiter (stateless), run J (0 requests without data in every report). Listed as a known
    issue; the release mua2.toml (docs/release/mua2.toml: the player file plus log_level "info" and log_file_writer,
    as runs E to J played) turns logs on so a report carries them. app/mua2_switch.toml (the copy in the NRO) unchanged.
  - Shader merge 15 (out/renut_switch_merge15, command.txt): the play test's list added (144 new records; the list
    is now the console's own, 1,965 records), 5,582 variants (merge 14: 5,332). Against the play test's console
    cache (keys from the page's GLSL, out/renut_switch_merge15/page_glsl): 5,370 of its 5,384 (merge 14: 5,332).
    vs_BF0B0B726181B622's two variants left the list: its GLSL is byte-identical to six other vertex shaders', so
    the same keys are exported under another name.
  - make_release (variants.txt = deko3d_prepare.txt, 5,582), full_node --reference (264 shaders, 5,582 variants in
    320 s, GLSL hash unchanged), check_zip OK (1,697 game files), check_release 8 of 8.
- 12:19, 0.5.0 rebuilt (the user's green light) and the installer published.
  - Installer pushed (the user's word): one commit, then fixes. The page required achievements/names.toml (the PC
    runtime writes it into the game folder, port 553; on no disc, MUA1's trap): game.json skips achievements/. The
    page's icon was the template's Katamari: now the NRO's MUA2 icon. The user's Firefox stalled at the download;
    a scratch-profile Firefox 162 took the same download stream (40 MB, also after a 3-minute wait) and the code is
    MUA1's byte for byte: that session's problem. Chrome made the package.
  - The shader screen said "Later starts skip this", false: it shows at every start (5,332 variants from the cache,
    about 9 s). Now "Loading the shaders from the shader cache." (or what the console compiled and kept). The port
    menu's Language row removed (the user: never tested; every run in English).
  - Release NRO rebuilt: build e0c36b5b8d, 5 steps, sha256 c3f832df...; archived out/builds/2026-12-17_release_050.
    make_release, full_node --reference (the shader hashes unchanged), check_zip OK, check_release 8 of 8.

## 2026-12-16

- 19:46, 0.5.0 built and packaged (the user's green light; nothing pushed).
  - Release NRO: out/release_050.cmd (PGO + LTO, -j 4, BANJO_RENUT_RELEASE_SHADERS=ON) exit 0, 6 steps (main.cpp
    for the new built-in settings, then the LTO link). Build 1b793a6ac7, version 0.5.0, no g_deko3dGlslPackage, the
    built-in and player settings in the ELF. Archived out/builds/2026-12-16_release_050 (nro sha256 522357e9...,
    elf, map, nacp, source.tgz). app/out/switch_pgouse is still configured ON: set OFF before the next test build.
  - Installer WebAssembly: renut_hlsl and uam rebuilt with the copied Emscripten 6.0.11 (out/wasm_050.log, exit 0).
  - make_release.py: 5,332 variants (variants.txt = deko3d_prepare.txt), 1,698 game files, 264 shaders.
  - full_node.mjs --reference: 264 shaders, 5,332 variants in 300 s. 178 GLSL texts differ from glsl_opt (DXC
    v2025.1 against 1.8.2407: temporaries split differently); all 264 compile with uam to byte-identical DKSH, so
    the players' shaders are the tested ones. check_zip.py: OK (NRO, release files, shader files, 1,698 files).
  - Browser test: not possible in the app's built-in browser (a module worker cannot start a module worker there;
    a classic one can). Left for the user's Chrome (serve.py on port 8193).
  - Installer commit 80e34f0, check_release.py: 8 of 8 release files right.
  - Squashed commits: mua2-nx public-main (this tree, squashed) on origin/main 0ab8aff6; installer public-main d90a392 (single
    commit), remote origin added. Personal-details check of both trees: clean (only third-party credits and the
    docs' example console address). Push waits for the user's word.

- 16:33, 0.5.0 release prepared up to the builds (the user: get everything ready, build only on their green light;
  Batman and MUA1 builds are using the PC). Nothing built. Plan and commands: out/tmp_build/release_050_steps.md.
  - Run J reviewed (renut_036 15:56 to 16:01, build 52363e9675; archived out/console_logs/2026-12-16_runJ). No
    crash (rex_crash.log holds only older builds). The user: "I'm happy with it like this."
    - CPU boost: up to 1224 to 1785 MHz in busy fights (main thread 86 to 91 % of a core), down when it fit again.
    - GPU boost: 614.4 MHz at 29.4 ms a frame (88 %), 768 MHz at 35.5 ms (106 %); back to 614.4 when it fit, released
      to 460.8 at the end. A busy minute: GPU 768 MHz 100 % of the time.
    - LSFG 30 x2: 29.6 to 30.1 real fps, 59.1 to 60.1 shown; LSFG's own GPU work 4.95 to 5.66 ms a real frame.
    - "[applet] message 15 (focus state changed)" at start and "message 4 (exit request)" at the close: the exit
      request now arrives (the exit lock) and both clocks were released before it.
  - Built-in settings (app/mua2_switch_defaults.toml) = what runs E to J played: dynamic_gpu_ms 32, dynamic resolution
    in handheld, semaphore address wait on, stream redeem / inert-draw skip / call counts off, Katamari's hand natives
    off, the prepare list deko3d_prepare.txt. Only test diagnostics still differ (log, profiler stacks, GPU profile
    lines, frame capture, wait census, shader-miss folder, stall watch): off in the release. The GPU boost's timing
    (video.cpp CollectGpuTime) is always on, so it works with the profiler off; the boost window runs every 100 ms
    without stack sampling.
  - Player file (app/mua2_switch.toml): GPU boost (768), shadows (Console), LSFG mode and network lines.
  - Release docs: frame generation and the boosts in README.md and the notes; LICENSES.txt (master copy now
    docs/release/LICENSES.txt) and THIRD_PARTY_NOTICES.md gain blacklight_reswitch, celosia-nx, lsfg-deko3d,
    Project G.E.C.K. and N_PLUS-NX, as the base lists them (the 12-13 sync had left them out).
  - Shader merge 14 counted (out/renut_switch_merge14, command.txt): runs G to J's lists added, 5,332 variants
    (merge 13: 5,151), 5,036 in run J's console cache. Run J compiled nothing new on the console (its cache is run
    I's size). release_pipeline_list.bin (tools/pipeline_list_merge.py, 1,821 records) exports the same 5,332.
  - Release shader files made (tools/renut_release_shaders.py, app/out/renut_switch_release): 264 shaders, the
    everyday package's 1,094,176 bytes.
  - Installer: its shader passes and shader_common.h were the 12-08 copies; synced from this tree. Its CACHE_TAG was
    bnx4 while the NRO's kCacheTag is bnx7: every installer-made cache would have been refused. Now bnx7. The translator
    and uam changed in the 12-13 sync, so wasm/renut_hlsl and wasm/uam need a rebuild (Emscripten 6.0.11 copied from
    MUA1's gold folder into out/tools/emsdk; a build, so on the green light).
  - GitHub: origin added (https://github.com/FurryLilManChild/MUA2-nx), its initial commit fetched (0ab8aff6, a
    README only); the installer's repository is empty. Personal-details check of both trees: clean.
- 12:56, run J built and staged (build stamp 52363e9675, 21 steps, exit 0; NRO SHA-256 04a251ce...0d44d33ee,
  80,194,071 bytes; out/builds/2026-12-16_1256_runJ_gpu_boost). Started at 12:43 after MUA1's build ended (the
  user's word). Staged with mua2_runJ.toml (run I's plus mua2_gpu_boost_max_mhz = 768) and BUILD.txt: sys-clk off,
  LSFG 30 x2 busy fights, HOME mid-fight, close from HOME (note a 15 s close).
- 12:19, the auto boost gets GPU steps; the exit lock and a live focus check (WRITTEN, NOT BUILT; syntax checks of the
  seven files pass with no warnings).
  - Run I (renut_035 11:49 to 11:59, build 86a92999a8; archived out/console_logs/2026-12-16_runI). The user: "LSFG
    and Auto Boost don't work well together yet"; sys-clk off this time. The GPU stayed at the handheld 460.8 MHz all
    session (run H: 768 from sys-clk). Before LSFG the busy fights already took 28 to 33 ms of GPU work a frame with
    dynamic resolution at 612 to 684 lines; with LSFG performance 26 to 29 real fps, 53 to 58 shown, 7 to 15 frames
    over 25 ms per 10 s; quality 23 to 25 real, 45 to 50 shown (run H at 768: 58 to 60 shown, 0 to 4). The main thread
    was 53 to 65 % busy at 1224 MHz during it: GPU-bound, so the CPU steps could not help.
  - Without LSFG the CPU boost behaved: stepped up only with the main thread saturated, released when it passed.
  - Volume: 48 of 53 windows with no sample over full scale; the limiter takes the rest (run H: 44 of 50 clipped).
  - HOME and the close from HOME (the user did both) left no "Switch:" line and no boost release. No archived session
    has ever logged a focus change after the first one: the hook path is unproven. LSFG's report shows the pause
    (worst 5419 ms at 11:59:29).
  - The change: switch_cpu_boost.cpp now runs two clocks with the same machinery. GPU steps 460.8, 614.4, 768 MHz
    (clkrst PcvModuleId_GPU, else sys-clk's override, module 1: switch_sysclk.cpp OverrideGpu), up when frames are
    missed and the GPU's work a frame is 85 % of the frame or more (two windows), down when it would fit under 80 % at
    the step below (three windows). The GPU sum (frame_stats.cpp RexSwitchGpuBoostTake) is the game's timed lists
    plus LSFG's own work, now timed with two deko3d timestamps a slice (lsfg_present.cpp; also on its 10 s line).
    Setting mua2_gpu_boost_max_mhz (0, 614, 768; default 768) and the port menu row "Auto GPU boost".
  - Release paths added: a window over 2 s (the process was suspended), a live focus check every window
    (ICommonStateGetter 9 from the profiler thread, not libnx's copy), and the exit request with the exit locked
    (appletLockExit at start; the hook releases and unlocks at once; libnx force-ends 15 s after a request if never
    unlocked; atexit and the context's destructor unlock too). Every applet message now goes to stderr ("[applet]").

## 2026-12-15

- 22:23, run I built and staged (build stamp 86a92999a8, 5 steps, exit 0; NRO SHA-256 952373c6...560c622ae,
  80,185,879 bytes; out/builds/2026-12-15_2223_runI_audio_limiter). Only change from run H: the +6 dB output gain on
  the summed mix before the soft limit (run H's gain went into the fold's clamp and hit 1.000 in 44 of 50 windows).
  Started after the BAO PC build ended (the user's word). Staged with mua2_runI.toml (run H's) and BUILD.txt: sys-clk
  off this time (run H ran at 1785 all session, so the boost and its HOME and exit release went untested).
- 15:34, run H on the console (renut_033 15:21 to 15:30, build e39624a4e2; archived out/console_logs/2026-12-15_runH with
  renut_032, a further run G session at 13:52). No crash.
  - The whole session at CPU 1785 MHz, GPU 768 MHz (all 50 profile windows; apm's starting point already 768): an
    overclock in place before the game started, so the boost found 1785 as its base and never stepped (right), and the
    release on HOME and close could not be tested. Gameplay 29.1 to 30.0 fps but one window (25.8), GPU 19 to 25 ms.
  - LSFG 30 x2 (from 15:27): the shared cache read (sdmc:/config/lsfg/Cache/Deko3D/Performance), 1280x720
    performance x2; 29.1 to 30.3 real fps, 58.2 to 60.3 shown; GPU ms the same as before it was on (19 to 25 ms).
  - Volume: median peak per window 0.76 (run G about 0.35), but 44 of 50 windows at exactly 1.000: the gain went into
    the fold, whose conversion clamps at full scale, so the loudest moments clipped hard before the soft limit. Fixed
    (86a92999): the gain on the summed mix, just before the limit. Not built.
- 14:10, run H built and staged (build stamp e39624a4e2, 13 steps, 500 LTO partitions, exit 0; NRO SHA-256 513bbf34...6807b12,
  80,185,879 bytes; out/builds/2026-12-15_1410_runH_lsfg_menu_volume). Staged with mua2_runH.toml (run G's) and BUILD.txt.
  - The boost: released out of focus (HOME, sleep) and at the exit request (windowed_app_context_switch.cpp's applet
    hook), so a close from HOME no longer leaves the clock raised; two late windows in a row before a step up.
  - LSFG (in since the 757 sync, the shared cache at sdmc:/config/lsfg, which the user has): Mua2FpsTarget follows
    g_renut_lsfg_hold_fps, so 25 x2 and 20 x2 no longer read as missed frames to the boost. LSFG needs the frame cap
    Off or 40 and up ("Game" is 30: no frame generation); the player file has Off.
  - Port menu (the user: "get rid of things we don't utilize"; their picks): no right stick accelerator, brightness or
    MSAA rows; frame cap 30 fps or Off. Done in mua2_menu.cpp, game_menu.cpp untouched.
  - Volume (the user: "it's just low across the board"): audio_output_gain 2.0 (+6 dB) in the built-in settings,
    soft limit (tanh) above 0.75 of full scale (switch_audio_system.cpp). Run G peaked at 0.68, mostly 0.1 to 0.5;
    the 5.1 fold's scale alone is 0.586 (-4.6 dB).
- 13:33, run G on the console (renut_031 12:50 to 12:56, build 317f1fd8b6; archived out/console_logs/2026-12-15_runG).
  No crash. The user: "slowdowns were mostly gone, so it worked as I imagined."
  - Heavy windows: 29.75 fps over 22 windows, none under 25 (run F: 26.70, 8 under 25); the lowest 28.4. The last
    two minutes drew more (390,000 to 440,000 draws per 10 s, run F's slow stretch about 300,000) and held 30.
  - The boost (rex_stderr.log, clkrst took every time, the clock sysmodule never needed): every step up at 15.9 to
    27.9 fps with the Main XThread at 86 to 95 % of a core; every step down at 29.8 to 30.6 fps with it at 59 to 69 %
    at the higher clock; back to 1020 MHz three times ("released"). Time per clock in the four logged minutes
    (a minute with no boost logs no summary: the menus' first minute): 1020 MHz 95/72/42/23 %, 1224 5/13/43/17 %,
    1428 0/5/9/1 %, 1581 0/4/5/3 %, 1785 0/7/0/56 %; together 58 % at 1020, 19.5 % 1224, 3.75 % 1428, 3 % 1581,
    15.75 % 1785. The last minute (no summary, the session ended first): 1785, then one step down to 1581 to the end.
  - The session ended boosted (1581) with no "released" line: closed from the Home menu, so no clean exit, and the
    clock likely stayed raised after it (the risk noted in the player README).
  - Several steps up at 27.8 fps: 14 of 15 frames in one 0.5 s window, so a single late frame can start a boost
    (it steps back down within seconds). uam compiled 12 variants in play.
- 12:41, run G built and staged (the user's green light): the PGO-use build (-j 4, 12:21 to 12:40, 11 steps, exit 0,
  LTO 500 partitions), build stamp 317f1fd8b6; NRO 80,181,783 bytes, SHA-256 ec2a3a04...d70d2a1; the boost's code,
  texts and keys checked in the ELF (nm, strings). Package out/builds/2026-12-15_1240_runG_cpu_boost (ELF, source at
  a9da218b, BUILD.txt). mua2_runG.toml: run F's with mua2_cpu_boost = true, the limit 1785, thread_semaphore_spin 0.
  The shader files stay run F's (merge 12).
- 12:21, the auto CPU boost (the user: "an auto-CPU-boost setting, that a user could toggle off, that will
  automatically boost the Switch's CPU (up to a limit set by the user) during busy scenes"), after the review of the
  base's remaining main-thread steps (the largest left, the PGO retraining and the near-exact ABI trust, together
  perhaps 5 to 10 %; the busiest stretch needs 10 to 30 %). Written, syntax-checked with the Switch compiler, NOT
  BUILT (commit 317f1fd8):
  - sdk/src/ui/switch_cpu_boost.cpp: every 0.5 s (the profiler thread, switch_perf.cpp BoostWindow: the frames shown
    and the busiest thread's share of a core by ThreadTickCount) one step up (1020, 1224, 1428, 1581, 1785 MHz) when
    the game is under 97 % of its target with a thread at 85 % of a core or more; one step down when the target is met
    and the busiest thread would be under 80 % at the lower clock, three windows in a row, 2 s after the last step
    up. Never above the player's limit, never under the clock it found. Set with clkrst; if refused, or set back 3
    times in 10 s, through the clock sysmodule's override (switch_sysclk.cpp OverrideCpu, command 8 module 0).
    Released at a clean exit; a crash leaves it set until the next game, the overlay or a restart (1785 at most).
    Lines in rex_stderr.log: "[cpu boost] up to / down to / released", and a minute's summary of time per clock.
  - mua2_keys.cpp: mua2_cpu_boost (true) and mua2_cpu_boost_max_mhz (1785); the target is the cap, else MUA2's own 30
    (the player file's cap is Off). Port menu rows "Auto CPU boost" and "CPU boost limit" (mua2_menu.cpp), live; the
    player file carries both.
- 12:07, release preparation (the user: release 0.5.0, the user's icon, prepare now and push at release). Main repo:
  README.md is mua2-nx's (the base's kept as docs/BASE_README.md, as mua-nx did); docs/release/README.md (the
  player's guide) and RELEASE_NOTES_0.5.0.md; app/nro_version.cmake (0.5.0) and the code-only build stamp from mua-nx
  92eb0569 (a version, icon or docs change only repacks the NRO). The icon goes at tools/switch/icon/mua2_icon.jpg
  (CMakeLists already looks there). Installer: its README for players (the base's kept as INSTALLER_BASE.md),
  game.json takes DLC packages (`"dlc": true`; the port reads them in place, seen on the console 2026-12-08), and
  release/LICENSES.txt names https://github.com/FurryLilManChild/MUA2-nx. Checked: no personal details in the tracked
  tree outside third-party code (only function names such as MemoryLowMarkMb and the base's example console address),
  no game data tracked. GitHub: MUA2-nx has only its initial commit, mua2-nx-installer is empty; both get one squashed
  source commit at release, as mua-nx did. Still to do at release: the release NRO (`-DBANJO_RENUT_RELEASE_SHADERS=ON`,
  a build: green light first), make_release.py with the final cache's variants, the player README and LICENSES.txt
  as package files, the installer's browser test.
- 12:00, run F on the console (renut_030 11:53 to 11:59, build f2e752ebd8; archived
  out/console_logs/2026-12-15_runF). No crash (rex_crash.log holds only older builds' reports).
  - Heavy windows: 26.70 fps over 25 windows against E2's 26.61 over 23: no change overall. 28 to 30 fps from 11:55
    to 11:57:20, then 17.7 to 25 fps to 11:58:45 (the busiest stretch).
  - Shader compiles during play: 26 against E2's 113 (merge 12's --sub-one-x copies), none after 11:57:12, so the
    slow stretch is not compiles.
  - Slow stretch, per thread: main thread 91 to 93 % busy, 36 to 49 ms per frame (budget 33.3); GPU 31 to 33 ms;
    renut render 25 %. Main-thread bound, with the GPU just under the budget.
  - Semaphore spin 200 (thread_semaphore_spin): the main thread's blocking waits in the slow windows (210,000 to
    255,000 per 10 s, 1.2 to 1.8 s blocked) match E2's (253,241 and 1.4 s): no measurable effect.
  - Merge 13 counted (--dry-run, out/renut_switch_merge13/command.txt: merge 12's inputs plus run F's list, --merge
    run F's console cache): 5,151 variants, 4,993 of the console cache's 5,034 among them, about 160 to compile.

- 06:50, run F built and staged (the user: "Green light"). Shader cache merge 12 (out/renut_switch_merge12,
  command.txt): 5,008 variants, 500 compiled, 0 failed, 00:21 to 06:32 on 4 jobs; a superset of run E2's console
  cache (4,508) and of the shipped one (4,391); installed (previous12_* kept). app/out/switch_pgouse: 5 steps
  (threading_posix_horizon_waits.cpp recompiled, librexruntime relinked, the LTO link), no errors; the two
  warnings there are in old code (lines 2323, 3368). The LTO partition count was not captured (the link removed its
  files at the end). NRO SHA-256 c71022b6...; package out/builds/2026-12-15_0648_runF_waits_cache (ELF, source at
  f2e752eb). Staged with mua2_runF.toml (E2's plus thread_semaphore_spin = 200) and BUILD.txt.

- 00:21, the shader compile storm (the user: "Cache fix first"). Tool change and a count only, no compile, no build.
  - Run E2's pipeline list against run D's, the same shader hashes: 116 new records. 100 differ only by 926's bit 31
    (sasrt_gpu_one_x, cleared below 720 lines: dynamic resolution), most of them also by 1401's 0x140 (two fetches'
    texel step bits); 11 also by 926's 0x140; the rest by alpha function (903) or other run-time words.
  - tools/deko3d_variant_cache.py --sub-one-x (--sub-one-x-step-mask, default 0x140): every list record's own
    pipeline with bit 31 also made with it clear, with 1401's mask bits clear, and with 926's mask bits clear.
    Checked on held-out data: from run D's list alone it makes 639 copies covering 81 of E2's 116 new records.
  - Merge 12 counted (--dry-run; out/renut_switch_merge12/command.txt: merge 11's inputs plus run E2's list, --merge
    run E2's console cache): 4,947 variants, 596 of them from --sub-one-x, about 500 to compile; 4,447 of the console
    cache's 4,508 are among them (the other 61 are kept by --merge). The prepare list grows from 4,362 to about 5,000.
  - Still not covered: other dynamic-resolution steps' run-time words that no list has shown yet.

- 00:12, cut the runtime overhead (the user: "Cut runtime overhead"). Code only, no build.
  - Main thread's host share in the slow windows (runs D and E2): about 13 % in the semaphore path
    (NtWaitForSingleObjectEx 6.6 %, LookupObject 1.5, NtReleaseSemaphore 1.1, mutexUnlock 1.1, the semaphore's
    Wait 0.8, waitreg 0.8, steady_clock 0.8). E2's wait log: 253,241 blocking waits per 10 s on the main thread,
    185,108 of them on one semaphore (F80000E4, about 18,500 a second, set last by the Main XThread itself).
  - Found: MUA2 builds the Switch with REX_THREADING_HORIZON_WAITS (threading_posix_horizon_waits.cpp, port 400).
    Two base ports went into the base's other file (threading_posix.cpp) only, so this build never had them:
    port 674 (thread_condition_lock_spin, 64: a taken condition mutex is tried again with a yield before the
    kernel lock; prototype-nx measured 5.6 % of its main thread in that lock) and port 727 (thread_suspend_tokens:
    a stale suspend token let a later self-suspension run on; a correctness fix). Both added, same keys, defaults
    and form as the base's file; port 674 at all nine condition-mutex locks. The other options missing from this
    file (thread_event_pulse_exact, thread_mutant_acquire_fast) are off in the base too.
  - New, mua2-nx: thread_semaphore_spin (default 0, exact): a semaphore wait that finds no count watches it for N
    yields before it blocks, as thread_event_spin does for events. Staged for the next test at 200 (an A/B).
  - Inferred, not measured: waitreg (BeginSlow takes the time and walks the guest stack on every blocking wait) and
    the census are on only in the test tomls (banjo_stall_watch_seconds = 1, mua2_wait_census = true), so part of
    the 17 % host share is the tests' own diagnostics; normal play has both off. AppManager::DispatchMessageAsync
    (1.9 %) is one map lookup plus the app's handler: which XAM message, not known yet.
  - The 00:40 time below was written wrong (the clock said about 00:05).

- 00:40, research: MUA2's own engine detail settings (the user: "I want this researched now"). No build.
  - No settings layer on the 360 build: no ini or registry file on the disc (MUA1 has alchemy.ini; MUA2 none), no
    console-variable table (LoS1 / XMOW style). The "Graphics--HeroEffectBudgets", "Common--Performance" strings are
    log channels. Engine: Alchemy 6.0 ("alchemy\release\6.0-alliance"), Havok 6.1.
  - Tuning objects are reflected Alchemy types loaded from .igx data (loosefiles.pak carries plain XML: difficulty,
    CSystemData, CGlobalTuningData, ...; read with tools/mua2_shader_dump.py's IGA reader). None of them holds a
    performance budget. Reflected fields that look like knobs (CDebrisList _debrisLimit / _onScreenDebrisLimit,
    boss AI _crowdedNumHeroes, _fxSoftParticlesEnableOverride, CBudgetHandler's entity budgets) are in no data file
    scanned (permanent*, a map, common_ents, shared*, combat): their values are set in code.
  - Main thread in the slow windows (runs D and E2, 726 samples at 10-32 fps), each sampled function given the
    nearest virtual method above it in the static call graph (out/rtti_methods.json from the image's RTTI: 2,413
    types, 7,670 methods; out/guest_callers.json): 53 % reaches a class (top-level loops CClient 9 %, CGame 5 %;
    CQuadraticMetaField 4.5, CTraversal 4.0, CMap 3.1, COptions 2.6, igFile 2.2, CAlchemyLuaEngine 2.0,
    CXenonNotifications 2.0; effects, particles and sprites together about 2 to 3 %; Havok's range 4.1 % plus
    CHavokModelActor 1.1), 25.5 % no class found (sub_8242DB98 5.8 %, sub_82231ED0 3.7, sub_8222D888 3.7: called
    only through pointers), host runtime 17.2 % (NtWaitForSingleObjectEx 6.6, AppManager::DispatchMessageAsync 1.9,
    ObjectTable::LookupObject 1.5, NtReleaseSemaphore 1.1, mutexUnlock 1.1). Leaf samples only (the main thread's
    stacks are not captured), so this is a coarse map.
  - So lowering particle, debris or physics detail could buy a few % of the main thread at most; the host runtime's
    share (about 17 %, exact to remove) and the unplaced pointer-called functions are larger targets.

## 2026-12-14

- 23:45, run E2 on the console (renut_029 23:21 to 23:30, build 9db57b225d; archived out/console_logs/2026-12-14_runE2).
  The user: Low shadows showed no visible or speed change; exit to main menu still crashed.
  - Boot crash fixed (E2 ran). Exit to main menu: Atmosphere 01797309024, User Break in hbl + 0x4044, result 0xD401
    (kernel InvalidCurrentMemory), on the guest thread that called XamLoaderLaunchTitle (image 0x320d550000:
    XamLoaderLaunchTitle_entry -> _exit -> __libnx_exit -> hbl). The text unmap passed this time (no 2347-0024); some
    later loader step found memory in a state it did not expect. nx-hbloader master aborts with a raw result only in
    main() (svcGetProcessId, svcGetInfo), so the exact call is not known. The user's decision: restart the game inside
    the port, no more loader round trips (no build without the green light).
  - Low shadows (on from 23:26:12 to the end, never back to Console): shadow passes 4.5 ms a frame in the heavy
    windows against run D's 5.1 (depth 2.78 vs 3.04, variance + blur 1.74 vs 2.02). Draw-bound (about 140 draws), not
    pixel-bound: a small gain only.
  - GPU in the heavy windows 31.1 ms against run D's 36.7 (scene 20.3 vs 23.5, resolves 1.2 vs 2.4, SMAA 1.0 vs 1.6;
    dynamic resolution at 884 to 1040 wide). The slowest 10 s windows still 15 to 23 fps.
  - Shader compiles: 113 on the console in the fight (from 23:26:04, avg 2.2 s), 64 "blocking (prebuild waits)"; the
    uam thread 50 to 88 % of a core in the slow windows. Run D's compiles all had bit 31 of constant 926
    (sasrt_gpu_one_x, 1x targets); E2's nearly all lack it: dynamic resolution (new in E) likely makes every scene
    shader a new variant. Confirmed in code: render/draw.cpp:12561 sets bit 31 only when resolution_scale == 1.0, so
    every height below 720 asks for a second variant of each scene shader, none of them in the shipped cache.
  - 23:59, the user: the in-port restart "isn't worth it at this junction": exit to main menu stays a known issue for
    release; back to performance. The two maps of what a restart must reset (SDK lifecycle; renderer, audio, one-time
    statics) were made and are summarised here only: no SDK teardown is called on the Switch, guest threads cannot be
    stopped from another thread (pthread_cancel is a stub), the render thread starts once per process.

- 20:50, run E2 built and staged (the user: steps 1 and 3, no PC guard). rexglue codegen --ignore-stamp (17 s),
  post_codegen.py in full (1,118 copies in place; idea 119 now leaves out 158 write-back registers in 65 members),
  member_writeback_check.py --guest: 0 returns flagged (46 before). app/out/switch_pgouse: 500 LTO partitions, no
  errors. NRO SHA-256 637da298...; package out/builds/2026-12-14_2050_runE2_copies. Shader files and toml as run E.
- 21:30, the sweep for more of the same (the user: no fixing these one build at a time). New
  tools/member_writeback_check.py --guest: for every context-form member of every copy, what the base's guest analysis
  (out/reg_liveness.json, the rows idea 119 reads) says is live after each of its calls, against what each return
  leaves different from ctx (a forward pass over the copy). Run E's tree: 46 returns in 17 copies (7 members:
  822135F8, 822FDD08, 824146B0, 82435AC8, 825273C8, 825278B8, 82A8DB50), every one a member that calls itself, the
  bug fixed at 20:00; nothing else. 4 of the 17 copies are new in this merge (8269B398, 827F21E8, 82883D18, 82962950);
  13 ran in runs C and D with the same wrong write-back (r4, r6, r9 and the like on rare paths). The checker's first
  forms reported up to 220 sites: every non-self one was the checker's own imprecision (a hand-over line's goto read as
  a fall-through, by-reference members assumed to write all they are handed, a write-back on a branch's edge applied
  to neither edge), each checked by hand and fixed. Missed base practice found too: the PC guard (run_pc_verify.ps1)
  was not run on this merge's 101 new copies (it was for the 12-08 package); it compares every call of every copy
  with its original and would have caught this. Next: post_codegen.py with the fix, the check must show 0, then the
  build (the user's go).
- 20:00, run E crashed at boot on the console, twice the same way (logs archived to
  out/console_logs/2026-12-14_runE_crash): a guest read of 0x61E57248 on the main thread after the copyright screen.
  Atmosphere's report resolved against run E's ELF: banjo::hot::n_8269B398, in its inlined member sub_825278B8.
  Cause: localize_native.py's member narrowing (base game-code idea 119, site_after_union) skipped a member's
  calls of itself (`b_ == f`). sub_825278B8 reads its own result (r3) after its recursive call; the root does not,
  so r3 went from all three of its returns (its stand-alone copy keeps it). Both copies that drop it, 8269B398 and
  82883D18, came in with this merge's 101 new entries; the 43 other self-calling members are in copies that ran in
  runs C and D. Fixed in our tools copy (the base's line is the same: worth telling the base). Needs post_codegen.py
  and a Switch build (the user's go). The switchlogs pipeline_list.bin and deko3d_shaders.bin are run D's (15:38),
  already merged.
- 17:30, run E built and staged (the user: "go, build now"). rexglue codegen --ignore-stamp (16 s), post_codegen.py
  in full (1,118 copies in 12 shards, in place), app/out/switch_pgouse 161 steps, 500 LTO partitions, no errors. NRO
  SHA-256 3634bfbf...; package out/builds/2026-12-14_1730_runE_copies (ELF, source). Shader cache
  out/renut_switch_merge11: the PC's list, every console list (7, 8, 9, 12-13 21:00, 12-14 11:41, run D), the six
  predictions, --merge run D's console cache: 4,391 variants (152 compiled, 0 failed), a superset of run D's console
  cache (4,239) and of the shipped one (4,159); installed (previous11_* kept), staged with the new prepare list.
  Also missed before: today's console caches had not been merged (the last merge was 12-13 22:21).

- 17:30, run E's code (not built; the user: shadows looked right, the session ended by HOME, exit to menu not tried):
  - mua2_fixed16_snorm on by default.
  - mua2_shadow_quality (Console / Low; the port menu's "Shadows" row, from the next frame): Low draws MUA2's sun shadow
    targets (1024x1024 and 1024x512 depth, the k_16_16 variance target) at 2/3 (render scale code 1, unused on deko3d).
  - MISSED since 12-08, found by the user: the copy merge. The Dec 10 fusion profile, runs C and D never went into
    localized_bulk.txt; 26 % of run D's main thread ran in functions without a copy. The stand-alone switch_hot_bulk.py
    run also failed on the synced tree (12-13, base ports 546-757): localize_native.unleaf did not know the card runs'
    return form "{ stores; { REX_CARD_FLUSH_G(); return; } }" (147 of 440 leaf-local functions). Fixed in our tools
    copy (the base has the same bug). Merged runs C and D plus pgo-inplace (the PGO counts, the base guide's --pgo) at
    --min-samples 1 (the base guide's): 1,017 -> 1,118 copies; 53 of run D's 110 uncovered main-thread samples now in
    the list, the rest in functions under 40 instructions (kept out by the base's rule: small copies measured slower).
  - New standing check (the user): after each base sync and each change, "are all of our new items applying the best
    practices from all portions of the base", each base tool run again on the current tree.
  - mua2_runE.toml (SD folder): banjo_renut_diag_gpu_shaders off, thread_semaphore_address_wait on (port 148, against
    run D's census), banjo_renut_dynamic_resolution_handheld on at 32 ms, census and 5 ms samples kept.

- 16:40, run D (renut_026 15:33 to 15:38, build a06be1e8+, archived out/console_logs/2026-12-14_runD):
  - mua2_fixed16_snorm took effect ("[mua2 fixed16]": 43E4F99C resolved into 43E26834 and 43E2688C, same format,
    fetches 2^15 more). Heavy windows (GPU over 30 ms, 19 here against 18 in the training session, both with
    banjo_renut_diag_gpu_shaders): resolves 2.38 ms against 3.68, shadow blur D73D1F6A 0.95 against 1.84, EB0758AF
    1.09 against 1.17, shadow depth about the same: about 2.2 ms a frame less. The total is higher (37.2 against
    32.8) because this fight drew more (scene PS 6C7A70B0 +2.8, D400660F +2.4, 74FAE3DA +1.2). No capture saved;
    the user's eye on the shadows still to come.
  - Busiest fight 23.4 to 25.5 fps for a minute (15:36 to 15:37), GPU 39 to 43 ms with the per-shader timing on.
  - Wait census over the fight (15:34:40 to 15:38:10, about 5,250 frames): semaphore F80001BC set by the game's
    render thread (CDisplay Render), 4,464 waits, 25.1 s: 4.8 ms a frame (the frame's hand-over: the GPU's lateness
    reaches the main thread); semaphore F80000E4 set by the Main XThread and the Havok workers, 2.84 million waits
    (13,500 a second, about 7 us each), 19.4 s: 3.7 ms a frame; F80001B8 / F80001A0 (Havok jobs) 0.6 ms a frame.
    Guest callers all 0 or garbage (the codegen elides LR saves; no back chain).
  - The log stops at 15:38:12 after an autosave, no "[loader]" line and no crash report in the drop: how it ended is
    the user's to say.
  - XMOW-nx (ramonDias07, GPL-3.0, ReXGlue + gears2-nx's deko3d renderer, UE3): 30 fps with CPU / GPU boost (its
    README: turn both off for stock clocks) and a 960x540 handheld scene; rows for shadows, detail, view distance,
    lighting, fog (the engine's own settings). The base already has render height and dynamic resolution per mode
    (game menu rows), renut_shadow_resolution (1x and up only), AO, post precision.

- 15:10, run D staged: build 2026-12-14_1505_optimized_census_snorm (commit cad0a065, 1,201-step tree, 31 steps
  rebuilt, LTO 499 partitions 14:52 to 15:04; NRO SHA-256 bbd8bfbe...). mua2_runD.toml: mua2_fixed16_snorm,
  mua2_wait_census, switch_profile_stacks at 5 ms, banjo_renut_diag_gpu_shaders, the L3 + R3 captures.

- 16:10, staging run D: the staged mua2.toml had the L3 + R3 capture keys (s4ep2_frame_capture, _combo) appended after
  its [input_p2] section, where the loader reads them as input_p2_s4ep2_frame_capture (sdk/src/core/cvar.cpp
  ApplyTomlTable prefixes a table's name): the capture combo was OFF since that toml was staged. Moved above
  [input_p1] in mua2.toml and mua2_runD.toml, both checked with tomllib at top level.

- 15:40, the next round (the user: steps 1 to 4, all of them; never "accept" the fps):
  - Step 1 committed (12796815): mua2_wait_census (off by default; sdk/src/system/xobject.cpp): the Main XThread's
    blocking waits added up by object every 10 s, with the host thread that last set or released the object and the
    waiter's guest callers; it turns the wait registry's signal records on itself (profiler.cpp).
  - Step 2 (shadow targets as 16-bit): the targets AND their resolved textures are FP32 now (the resolve keeps the
    target's format; resolve exp bias 10, so the texture holds up to 32768), and the scene shaders sample them as FP32.
    A 16-bit store needs three matching scales (the draw's bias constant 925, the resolve's scale, the fetch's exponent
    words) and the clears: one change per stage, checked by a frame capture against FP32. The user asked why not in
    this build: no reason held (no time limit), so it is in: c4dffde2, mua2_fixed16_snorm (off by default, on in the
    test toml). k_16_16 only: the draw's bias 5 less (constant 925: a shader variant per shader, compiled once on the
    console), clears / 32, same-format resolves copied with the fetch exponent 2^(5 + bias) more (per-binding word,
    no variants), another-format resolves scaled by 2^(bias + 5); "[mua2 fixed16]" log lines. Four-channel k_16_16_16_16
    stays FP32 (a biased draw saturates its alpha, an unbiased one would not). Not covered: an EDRAM view sync from
    such a target into another format (none seen for these targets).
  - Step 3: this build's run samples at 5 ms over the fight (bulk hot-function data); the copies come in the next build.
  - Step 4: the quit-to-menu fix e716d034 (host threads paused, code blocks restored) is in this build.

- 15:10, run C (renut_025 13:54 to 13:59, archived out/console_logs/2026-12-14_runC): banjo_system_core 2 took effect
  (Havok workers mask 0xF; core 3 idle 14 to 22 % against 35 to 40 % in A) and the sampler ran at 20 ms. The busiest
  fight: 17.3 to 22.8 fps (A: 16.6 to 22): no gain from core 3. Main XThread still 86 to 88 %.
  - Main XThread samples pooled over the 20 fight windows (238 samples, symbolized with the package's ELF): 31 % waits.
    Of those, sub_822E7400 (the game's semaphore wait, through XObject::Wait) about 18 % of all samples, our
    semaphore's host mutex (pthread_mutex_lock inside PosixSemaphore Wait) about 5 %, MaybeYield about 4 %.
    Work samples (164): flat, the top function 3.7 %. Havok's code (the 0x8294 to 0x8299 and 0x823A to 0x823E ranges
    its workers run) about 15 % of them; the rest is the game's own code over many functions.
  - So Havok is about 15 % of the main thread's work (roughly 7 ms of 50 at the worst), not the main drain. The 12-10
    trial of thread_semaphore_address_wait / thread_mutant_acquire_fast gave nothing in fusions (renut_014).
  - The console compiled 5 shaders this run (4 added to its cache).

- 14:40, run C staged (settings only, build 664bf0cc): out/sd/switch/mua2-nx/mua2_runC.toml = banjo_system_core 2
  (threading_switch.cpp: the strip mask is 0 in mode 2, so every game thread, the Havok workers too, may use core 3)
  plus switch_profile_stacks at 20 ms (50 pauses a second instead of 1,000: light enough to compare fps with run A).
  The user asked for one run instead of two. Told the user plainly: Havok's link to the dips is a timing match, not a
  measurement of the main thread's 50 ms, and run B's failure was mine (banjo_system_core 1 drops core 3 from
  multi-core masks, written in the cvar's own description). Resolution scaling: allowed as a player option, parked
  until the Havok question is settled.

- 14:10, optimized build on the console (renut_022 = run A 13:16 to 13:23, renut_023 = run B 13:25 to 13:30; archived
  in out/console_logs/2026-12-14_optimized_relaunch_AB). The user: "exit to main menu" is the game's own pause-menu item
  (Xbox 360: the title relaunches itself with XamLoaderLaunchTitle; here that reloads the NRO, back to the game's menu).
  - Busiest fight: 16.6 to 22 fps in A (training build: 11 to 15), 13.7 to 22 in B. GPU 33 to 36 ms a frame through the
    fight (over 33.3: 30 cannot hold on the GPU side either), render thread 11 to 12 ms. In the slowest windows the frame
    is 45 to 60 ms: Main XThread 84 to 87 % (about 50 ms a frame), Havok 30 to 60 % over three workers.
  - Run B did not test core 3: the Havok workers kept mask 0x7 (preferred core 0). banjo_system_core = 1 drops core 3
    from any mask of several cores (threading_switch.cpp's own note). A real test: banjo_system_core = 2 or a mask of
    0x8 alone.
  - GPU split (training session, busiest 10 s, 31.8 ms): scene PS 6C7A70B0 6.0 ms (opaque + blended), PS 459C8651
    3.9, resolves 3.5 to 3.9 (1.8 in renut_019's area with FP16 shadows: the FP32 shadow fix likely doubled the shadow
    resolve), shadow depth 3.3, shadow blur PS D73D1F6A + EB0758AF 3.2 (FP32 now), SMAA 1.6.
  - Second quit-to-menu crash (01797272591, 13:23:11): the loader got past its unmap (fix 1 worked) and the reloaded
    NRO's first byte faulted (Instruction Abort at renut + 0x0, 25 threads alive): host threads were never paused.
    Fix e716d034: RexSwitchPauseOtherThreads (every thread in the profiler's table and the profiler) after the last log
    flush, and the swap back allocates nothing (stub page set aside at start). Not built.

- 13:10, optimized build staged. Profile: pgo-inplace from banjo_pgo_1.stream alone (580 files; the 12-13 profile
  committed then kept aside as pgo-inplace_2026-12-13), commit fe36f5fc. app/out/switch_pgouse clean, 1,201 steps, no
  errors (12:52 to 13:08, after MUA1's build ended at 12:35); pgo_profile_check: 0 functions missing or changed.
  Package 2026-12-14_1310_optimized_relaunch, NRO SHA-256 664bf0cc... Shader cache unchanged (the console compiled 0
  this morning, its cache identical). Staged with mua2.toml (diagnostics off, L3 + R3 captures on) and
  mua2_havok_core3.toml (test B: switch_thread_cores adds HavokWorker=0xF). Test: the busiest fight in A and B, one
  quit to main menu. Note: from the Bash tool GCC finds no temp folder, and a bare `cmd` in PowerShell opens
  devkitPro's msys2 file `cmd` (an "open with" dialog on the user's screen); builds run through
  C:\WINDOWS\system32\cmd.exe with TMP set inside it.

- 12:40, the user's answers: they can return to the busiest fight for tests; the sound slows down with the game in the
  dips ("it's unpleasant"); crash reports sent (three, archived with the session).
  - 01797208966 (19:42:46 EST, module 63BB0A65... = the optimized build f151ebe7a5) is the quit-to-main-menu crash:
    a User Break in hbl + 0x4044, 2347-0024. nx-hbloader's main.c (switchbrew, read on GitHub): error 24 = its
    svcUnmapProcessCodeMemory of the old NRO's text failed. Cause: banjo_code_blocks (switch_code_blocks.cpp, kameo-nx)
    maps the text, read-only data and data from a 2 MB-aligned copy, and its own comment says hbloader aborts if the NRO
    returns to it; port 205's relaunch (envSetNextLoad, _exit) does. Fix, commit 34d44338: RexCodeBlocksRestore maps
    each segment back from the loader's copy (data copied back first), called after the threads' pause. Not built.
    Host threads still run during the swap back (a few system calls): a residual risk, noted.
  - 0179720842x / 439 (19:33): module 2AED5DFE..., no MUA2 build matches it (likely MUA1's).
  - Sound: the output side kept full rate in the dips (1,900 mixed blocks per 10 s, 0 requests without data, 0 gaps),
    so the slowdown is the game's own timing at low fps; it goes with the fps, not a separate audio fault.
  - Commit f5d1eb56: the scene log says "fusion data loaded" (the map preloads its fusions).

- 11:50, the training session (renut_021.log, build 4c5d0df4, 11:34 to 11:41; archived in
  out/console_logs/2026-12-14_1141_pgo_training with pgo/, pipeline_list.bin and deko3d_shaders.bin). The user: the
  shadow speckle is fixed (mua2_fixed16_fp32 confirmed on the console). Scene log: one map, swb_map2.pak, with 15
  fusion packages opened at the map load (they are preloaded, so a fusion line marks the map, not a fusion played).
  - The busiest fight yet, 11:36 to 11:40:20: 24 to 27 fps at first, 10.7 to 15 fps from 11:38:50 to 11:40:10.
    Busiest 10 s (11:39:09): 13.7 fps, frames 72.9 ms mean (1 % low 7.1 fps), render thread 27.2 ms, GPU 34.2 ms,
    1,373 draws a frame. Neither renderer side explains 73 ms: the limit is the game's CPU work.
  - Per thread (rex_profile.log, 10.8 fps window = 92.6 ms a frame): Main XThread 86 % (about 80 ms a frame),
    CDisplay Render 41 %, renut render 30 %, job thread XT@8232AFC0 28 % + 11 %, three Havok workers 42 % together,
    XMA Decoder 12 %. Main stays at 86 to 90 % through the whole fight; what moves with the worst dips is Havok
    (6 to 10 % at 25 fps, 25 to 42 % at 11 to 14 fps). Core 3 is 35 to 38 % idle while the game threads (mask 0x7)
    hold about 257 % of cores 0 to 2.
  - XMA: kicks rise from about 1,600 to 10,000+ per 10 s in the fight, and the game's audio server thread waits
    1.1 to 1.5 s per 10 s on the context lock. That is the audio thread, not main, so not the frame limit.
  - A training build is instrumented (slower): these fps are not the optimized build's. PGO streams: only
    banjo_pgo_1.stream is this session's; _2 and _3 are from 24b1ed312b (2026-12-13 16:37) and must not be merged.
    No Atmosphere crash reports in the drop yet. Untrained code is compiled as without a profile
    (-fprofile-partial-training), so the short session does not slow other levels.

## 2026-12-13

- 22:50, training build staged (the user: "Stop it, build Switch"; the PC rebuild I had started without asking was
  stopped at its step 4 of 176, see the memory rule). Commit 4c5d0df4: mua2_fixed16_fp32 (on; render/format.cpp, the
  16-bit fixed targets as R32G32_FLOAT / R32G32B32A32_FLOAT; every format list there already had them) and
  mua2_scene_log (on; mua2_keys.cpp through the SDK's SetBeforeOpenHook: map, fusion, loading screen and movie
  packages). Shader cache out/renut_switch_merge10: 4,159 variants (41 compiled), both console sessions of the night
  merged, installed (previous10_* kept). app/out/switch_pgogen 184 steps, no errors, 4 jobs (12 PC clang jobs ran this
  PC out of memory). Package 2026-12-13_2248_pgo_training_shadow, NRO SHA-256 60c65be1...; staged with the GPU
  per-shader split and the L3 + R3 captures on. Not run on the console yet.
- 21:20, the shadow captures (renut_020.log, captures frame_01 / 02 / 03; archived in
  out/console_logs/2026-12-13_2100_shadow_captures, PNGs in its png/ by a numpy-free reader). The user: the oddity is
  "most pronounced in the second capture on the hood of the car". Capture 3 is incomplete (no index or scanout: the
  session's relaunch at 21:06:30 came 11 s after it). No fusions this time.
  - Cause found: MUA2's shadows are variance shadow maps. Two k_16_16 fixed-point targets (EDRAM format 4, exp bias 5,
    1024x1024 at 43E4FAEC; resolved to the k_16_16 textures 43E26834 1024x1024 and 43E2688C 1024x512, fetched with exp
    -15) hold depth in R and depth squared in G (R 2392 against G 174.9 = 2392^2/32768). The base's
    sasrt_renut_fixed16_float (on) keeps them as FP16: values up to 32768 in the integer domain, so a step of 16 above
    16384 (about 11 bits where the console has 15). Depth squared minus depth squared is then noise on flat surfaces
    near their caster: the hood's speckle. They are MUA2's only 16-bit fixed targets in both captures.
  - Fix to make (exact to the console's precision): 16-bit fixed targets and their resolves at full 16-bit precision
    (SNORM storage scaled into -32..32, or integer storage), for MUA2 only. Not started: the user's word comes first.
- 20:20, test 2 staged (settings only, same optimized build; the user: "Yes, set it up"): the staged mua2.toml has
  banjo_renut_diag_gpu_shaders = true (the Electro fight's fusions, 37 to 43 ms of GPU a frame) and
  s4ep2_frame_capture + s4ep2_capture_combo = true (L3 + R3 full frame captures for the user's shadow oddity on some
  surfaces, seen since the start). The user's answers: the 19:41-19:42 heavy period was a fusion in the Electro fight;
  "quit to main menu" crashed at the end (the relaunched NRO, before its log). Asked for Atmosphere's crash report
  (name starting 1797208). Only mua2.toml is to be copied: the console's shader cache has 19 more variants. Plan after
  it: one code batch (relaunch fix, shadow fix from the captures, the costliest fusion shaders, the map / fusion in the
  period lines, the cache merge, the thread-creation hitch), then a training and an optimized build.
- 19:52, the optimized build's console session (renut_019.log, 19:34 to 19:42, build f151ebe7a5+changes, cap 30 set
  in the game menu; archived in out/console_logs/2026-12-13_1952_optimized_sync). The user: "definite improvements on
  both performance and the loading crash didn't happen".
  - Gameplay periods hold 30.0 nearly throughout (mean 30.1, lowest 10 s period 26.3 at a load). Render thread 7 to
    10 ms a frame (18.9 in the training session); Main XThread 50 to 88 % of a core (17 to 33 ms a frame); JQ Workers
    1/2 6.5 %, 3/4 2.9 %; core 3 nearly idle.
  - The GPU is now the limit: fights 24 to 27 ms, the last area (19:41 to 19:42) 31 to 37 ms with the slowest frames
    35 to 43 ms while the game thread waits 20 to 31 ms on Swap's frames-ahead limit. GPU profile there: scene
    1040x624 colour+depth 24.5 ms (409 draws) against 12.8 ms (293 draws) in an earlier fight: 40 % more draws, 90 %
    more time, so per-pixel work (effects) rather than draw count. Fixed passes about 8 ms; SMAA 1.6 ms.
  - The freeze fix held: CLoadThread at 0x3A, loads went through. Two stalls of 1.4 and 1.5 s, both at loads and
    both recovered: the first is the Main XThread in svcMapMemory inside threadCreate (ExCreateThread from guest
    sub_829B27D0) for over a second; the second in game code (sub_822E7400).
  - 19 variants compiled mid-play (average 1.9 s each, none blocking a draw); the console's cache came back with them.
  - The session ended in the game's own relaunch (XamLoaderLaunchTitle, 19:42:46, port 205); the relaunched NRO wrote
    no log (as after the relaunches in renut_005 and renut_009). Asked the user what was on screen then.
  - rex_crash.log in the drop is from 2026-12-08 (build 9d9841d815), not this session.
- The ultimate base's update of 2026-12-11 to 12-13 (the user: "we need to use whatever we can to get this port maximum
  optimized"; the user allowed the download: "go ahead and download it", and downloads now need a confirmation rather
  than being refused). git fetch in C:\renut-ultimate\base (no checkout): f78a0420..c6a1beaa, 39 commits, ports
  546-757.
  - Merge (commit 24b1ed31): one three-way merge of every file the base changed, ours against the base before and after
    (tools/ult_port_sync.py's method; its --range only takes "Port N:" commits and left out the 25 "Ports N-M:"
    ones). 238 clean, 344 new, 11 conflicts by hand (MUA2's lines kept, the base's later forms taken: wait_registry's
    fields both kept, the Opus switch as the base's REX_SWITCH_OPUS, OFF here since this PC's devkitPro has no
    switch-libopus), the 7 per-XDK hook files merged (device.cpp takes port 601's kDeviceOwnDeclarationBegin, 0x2FA8
    here already; resource.cpp keeps MUA2's data addresses). 230 files' line ends put back to LF after the merge.
  - What the user's post's items are in the base: the render thread (ports 570-574, 639-662, 704-708) and the host
    code on game threads and core 3 (710-714) come with the merge, on by default; the game code's 5 %+ is game-code
    batches 1 and 3 (663-709, 755), which need the code generated again (done: rexglue codegen --ignore-stamp with the
    new generator, then post_codegen.py once; out/gen_raw and out/gen_post kept). The memory predictor (port 756,
    batch 3 part 2, per-game rules from a PC recording and search) is left for later at the user's word ("skip for
    now"): it goes in before a PGO training, so it will need a second training.
  - natives_find (port 754) on MUA2's image: 15 functions with a native elsewhere (10 with code: memcpy x2, memset,
    memmove from the C runtime, two of Blur's), out/natives_found.csv. Not taken yet (each needs the PC guard).
  - The shader translator changed (ports 569, 590, 612: integer textures exact, Xenos multiplies, uam patches 14 and
    15, DKSH tag bnx7): uam rebuilt (tools/deko3d_build_tools_local.sh), the PC's shader cache and the deko3d package
    made again (tools/switch_shaders_local.ps1); the variant cache made fresh from the pipeline lists.
  - The training build of 2026-12-10 (paused at 35 of 236) is dropped: the sync replaces its code.
- 16:03 PGO training build of the synced tree (package 2026-12-13_1603_pgo_training_sync, NRO sha256 8a5585f1...).
  The link first failed on g_renut_lsfg_hold_fps: the base defines it in its own game file (katamari_keys.cpp), which
  the merge skips; its ports 698 and 742 merged into mua2_keys.cpp (3a87b716). Shader cache made fresh: 4,074 variants.
- 16:17 to 16:37 the console's training session (renut_016 to 018; out/console_logs/2026-12-13_1637_pgo_training_sync):
  - Three PGO streams, one per launch, all with this build's stamp: merged (--all) into a fresh pgo-inplace/ (580
    .gcda files; the 12-09 profile kept as pgo-inplace_2026-12-09).
  - Against the last training build (renut_009, also counting): fights 28.9 fps against 21.0 (median 28 against 18),
    render thread 18.9 ms against 23.9, GPU 24.6 against 24.2; 1,100+ draws 25.8 fps against 18.2. With frame_cap Off
    fights now run above 30 (up to 42): the cap holds nothing at Off.
  - Core 3 idle 30 % in fights (4-5 % before the 12-10 audio move), 0 audio requests without data.
  - Two freezes, the same cause (stall dumps in logs/rex/banjo_profiler.log, the watchdog's file): at a level load
    (017) and when the flashback movie after the Electro fight started (018). CLoadThread Render Thread (0x3B, cores
    0-2) waited in NtClearEvent (XEvent::Reset) for the lock of event 0xF8000054, which JQ Workers 3 and 4 (0x3A, core
    3) poll with 1 ms waits (about 700 ms of CPU each in 2 s). Horizon hands a lock to its highest-priority waiter: the
    loader never got it, and the Main XThread waited for the loader (semaphore 0xF8000124 / 0xF8000030) for good.
    Fix: CLoadThread at 0x3A too (switch_thread_priorities; timing only), 430db572.
  - Port 611's acted census: renut_edram_stencil 0 and sasrt_gpu_skip_cull_both 0. skip_cull_both off (exact either
    way); edram_stencil stays on until more of the game has been seen (off would change a picture where it acts).
  - "No config file at ...mua2.toml: defaults" after "Loaded config": a misplaced else of the base's port 565, fixed.
  - 12 uam compiles mid-play (avg 4.3 s): the session's list and cache merged in (out/renut_switch_merge9, 4,098
    variants, every console entry kept; previous9_* kept).
- 17:40 to 18:01 PGO-use build (app/out/switch_pgouse, the training build's options: near-exact six, Opus off), 1,170 steps, clean, every function found in the profile (pgo_profile_check); staged 2026-12-13_1803_optimized_sync, NRO sha256 c20f4c18... (76.6 MB).

## 2026-12-10

- 12:20 The next Switch code build started (the user: "you can start the next switch build now", while the MUA-nx
  build runs on the same PC; 1.7 of 9.7 GB RAM free, so the objects compile with 2 jobs and the LTO link waits for the
  other build). app/out/switch_pgogen: BLUR_NEAR_EXACT=ON with BLUR_NX_ONLY = the six cleared forms (#1, #2, #17,
  #41, #42, #5; #19 left out, never censused), the elisions off (user, 11:50). No copy merge: switch_hot_bulk --merge
  on the 10:19 session added 0, because that session ran without the sampling profiler, and the 06:31 fusion profile
  was overwritten on the card. Next: the PGO recording NRO, the user's training session, the optimised build.
- 11:50 The settings-only test (renut_014.log, 10:19 to 10:23; logs archived in out/console_logs/
  2026-12-10_1019_settings_test). The user: no gain in big fusions (windows 24.0 and 16.9 fps), and an audio crackle
  whenever the frame rate dips, even to 28-29. The output never ran dry (0 requests without data in every window): the
  game's own mix was late. Core 3 was 4-5 % idle in the fight windows (25 % before the fights): the game's audio
  threads (@8232AFC0, moved there in the 09:41 staging, 35 % of a core in fights), the XMA decoder (10 %) and the
  system's own work. The move was the mistake: reverted (audio threads on cores 0-2 as before 12-10), and the four wait
  and audio switches set false again (no gain). The PC elision census was stopped at the user's word ("stop it, skip
  elisions"): the elisions stay off; the user prefers PC runs only for a real reason (risk or gain a console test
  cannot show). The 06:31 fusion profile was overwritten by this drop (logs
ex
ex_profile.prev.log): every drop
  is now archived in out/console_logs/<date>_<time>_<what> before it is read.
- 11:00 The user: the target is stock clocks and 30 fps; a clock change is not acceptable. Review of the base's
  guides (hand-and-machine-optimising-guide.md, optimising-functions.md, off-by-default.md) against MUA2, for the
  fusion frames (Main XThread 33-38 ms a frame of work plus its waits, GPU 27-31 ms):
  1. Main-thread waits, 21 % of its time in fusion hitches (part on the host mutex inside a semaphore wait, 4.4 % of
     its samples; critical sections; nanosleeps). The base's exact trials never run here: thread_semaphore_address_wait,
     thread_mutant_acquire_fast, audio_xma_kick_without_lock (blur-nx +5.9 %), audio_xma_kick_wake_idle_only. STAGED
     (settings only, the same NRO) in all four tomls.
  2. Machine copies: switch_hot_bulk.py on the fusion profile puts the main thread at copy 67.6 %, generated 23.5 %,
     host 8.9 %. The guide's next steps: the fusion profile into the bulk list (--merge), then copies chosen from the
     PGO counts (every executed function, not only sampled ones), in place. SASRT: game thread -4 %. A code build and a
     PGO training session.
  3. Hand natives through the gate for the main thread's leaders (sub_8221BB30 3.9 %, sub_8295CAF8 2.7 %), after
     switch_hot_pcs.py shows a removable cost.
  4. Host time on the main thread: XObject::Wait and ObjectTable::LookupObject 2.8 % (handle lookups per wait).
  5. Near-exact codegen forms (BLUR_NEAR_EXACT, BLUR_LOCALIZE_ABI_TRUST; blur-nx +5.6 % and part of +10 %): not
     exact, so the user's decision; a PC census first.
  6. GPU in fusions: the shadow maps double (1024x1024 depth 137 -> 243 draws a frame, 1024x512 150 -> 244), the scene
     +2-3 ms. Under 33 ms now; it becomes the limit once the CPU side is fixed.
- 10:30 Fusion dips, the real cause (renut_012.log 09:41 to 09:45 with the compile and audio placement, and the
  06:31 profile again). The user: fusions still drop to the low 20s; the rest of the level holds 30. Compiles are
  ruled out: 2 compiles in the whole 09:41 session, both on core 3, and the dips stayed (24.1 to 25.1 fps windows).
  The Main XThread's CPU time a frame (CPU share over frame rate) sets the rate: 26 ms in 30 fps fight windows,
  33 to 38 ms in the fusion windows (83.6 % at 25.3 fps, 90.7 % at 23.8 fps), all at the stock 1020 MHz. In those
  frames the main thread runs 79 % of the time and the Havok workers, CDisplay Render and the job queue workers sit
  92-95 % / 73 % / 91 % waiting in the kernel, so no other thread holds it up: it is the main thread's own serial
  work. GPU 27 to 31 ms a frame in fusions (22 to 23 in fights): under the 33 ms budget, but close. The extra main
  thread work is broad: physics (the functions the Havok workers also run) 4.5 -> 7.0 ms a frame, the rest 21.7 ->
  27.3 ms over hundreds of functions, the largest single growth 0.67 ms; the Havok workers' own load triples (2-3 %
  -> 13-15 % each). No exact code change in reach saves 7 to 12 ms a frame (the top main-thread function is 1.5 ms).
  The earlier reading (compiles) was wrong: the compiles happened in the same windows but were not the limit. What
  holds 30 in fusions is a faster CPU: estimate 1428 MHz for 33-38 ms -> 24-27 ms. The user's decision (sys-clk).
- 08:00 Audio. The stereo check had been done on the PC on 2026-12-08 (MUA2 mixes 5.1 whatever the speaker config
  says), and the audit row was stale; fixed. The fusion profile names the game's audio work: its threads started at
  8232AFC0 are the mixer (#12B, 29.5 % of a core in fights: sub_822F9240 a float multiply-add mixing loop, 44.5 % of
  the thread; the XMA kicks with 1,911 fallback decodes and 837 ms of lock waits per 10 s; codec opens and frees in
  its samples) and a PCM packer (#125, 12.9 %: sub_82384348, vperm/vmulfp to 16-bit stores). Both ran on cores 0-2
  (about 87 % busy). Staged with the compile fix (settings only): @8232AFC0 on core 3 (mask 0x8) at 0x3A.
- Port menu: logged ("game menu: open" / "closed"); this session it was open 06:32:05 to 06:32:09 only, and the
  focus changes (HOME, sleep) are logged too, none at the 06:34:52 pause. Its cause stays outside the port. Next code
  build: the stall dump and the clock's suspension line to say the menu and focus state themselves.
- 07:30 The multi-second "freezes" in the stall watchdog (banjo_profiler.log) are the system suspending the process,
  not the game: the 2026-12-10 one (3.6 s dump at frame 5242, frame pacing 3,571.7 ms at 180.3 s, all of it in the
  limiter's wait) has every thread at 0.0 ms of CPU since the last look, the Main XThread mid game code and not in a
  kernel call, and renut_011.log's "[clock] 3542 ms with no clock read cut out of the guest's time (the process
  suspended: asleep or at HOME)". The 2026-12-08 2.0 s one has the same clock line (renut_004.log, 2,008 ms); the two
  1.1 s dumps from older builds also show every thread at 0.0 ms. The user noticed no freeze (HOME, an overlay, a
  screenshot or a system notice would do it). No fix needed.
- 07:00 The profiled fusion session (renut_011.log, 06:31 to 06:35, configs/renut.toml; the user used several
  fusions). The uam thread was still on core 2 (mask 0x4): sasrt_compile_threads_core (default 2) overrides
  banjo_system_core_uam unless it is -2, so the 2026-12-09 setting never applied. 18 compiles (avg 1.34 s, all
  fragment shaders of fusions no session had seen). Profile windows with a compile running: 21.3 to 28.5 fps with the
  Main XThread at 84-96 % and uam 9-44 %; fight windows without one: 30.5 to 33.0 fps. The main thread's samples in
  the fusion windows look like the ordinary fight windows' (flat, the leader 4.6 %, the largest fusion-only function
  1.6 %): no main-thread code target. Restaged (settings and cache only, the same NRO): sasrt_compile_threads_core = 3
  and JQ Workers 3-4 at 0x3A so the compiles on core 3 sit below them; the session's list merged in: 5,439
  variants (38 new), 0 failed (out/renut_switch_merge8; previous7_* kept).

## 2026-12-09

- 16:30 The console's run of the PGO + LTO build (renut_010.log, 15:51 to 15:55). The user: "big improvement"; the
  most slowdown in fusion attacks. Heavy windows: 28.8 fps (eighth 21.2), render thread 10.2 ms (17.7), GPU 25.0 ms
  (28.2); 1 of 18 heavy windows under 25 fps (13 of 16 before). The dips (profile windows 18.8, 26.0, 28.1 fps) each
  hold a uam compile on core 2 (81, 22, 77 %) beside the Main XThread at up to 87 %: 27 compiles in the run (avg
  1.24 s, all waited for by the prebuild, none by a draw), variants no session had recorded. predict_curve.py (the
  five earlier lists against this session): 290 of 304 stage variants in the sample, the prediction adds 1, the wider
  options nothing. Staged (settings and cache only, the same NRO): banjo_system_core_uam = true (compiles on core 3,
  36 % idle in fights) and the session merged in: 5,401 variants, 0 failed (out/renut_switch_merge7; previous6_*).
- 15:31 PGO + LTO optimised build. The console's recording session (renut_009.log, 14:52 to 15:02, build stamp
  165087b6a5+changes, no crash; a 14:47 start whose log ends 2 s in, no crash report): 41 heavy windows at 21.0 fps
  even with the counting, render thread 23.9 ms, GPU 24.2 ms. The thread placement applied (Main XThread 0x3A; XMA
  Decoder and JQ Workers 3-4 on core 3, mask 0x8): core 3 idle fell from 57 % to about 35 % in fights.
  tools/pgo_merge.py: 575 .gcda files into pgo-inplace/. Build app/out/switch_pgouse (-DBANJO_PGO=use
  -DBANJO_SWITCH_LTO=ON), 1,160 steps, clean; NRO 75.6 MB (the eighth 64 MB without LTO's inlining). Shader cache
  merged with the session's list: 5,366 variants, 0 failed (out/renut_switch_merge6; previous5_* kept). Package
  2026-12-09_1531_pgo_lto staged, SHA-256 74820469f9807ba4c9e34ecc0715ea0b5ef1aed1e14ca7139fb65a0d9d35f66a.

## 2026-12-08

- 22:25 PGO + LTO, on the user's word (they rightly objected that the base's largest measured gain had been ranked
  last and parked as "on your word" without ever being asked). Recording build app/out/switch_pgogen, 1,160 steps,
  LTO link clean, the gcov section in the ELF; package 2026-12-08_2225_pgo_training (NRO 108 MB, SHA-256
  3c09b24531499cb222aab3137b3174070c3f276a7fa78f95f36fe5f296aefc46), staged with the thread placement settings and
  the 5,307-variant cache. The ninth settings-only test is folded into it. Next: the console's pgo/ streams, merge
  into pgo-inplace/, the optimised build from the same tree (165087b6).
- 22:10 The console's run of the eighth package (renut_007.log, 21:35 to 21:39, build stamp b027bac4b0+changes,
  sampler off). The user: no improvement felt. Heavy windows (over 100,000 draws a 10 s window): 21.2 fps, render
  thread 17.7 ms, GPU 28.2 ms, against 22.9 / 17.0 / 27.0 (seventh) and 23.9 (sixth): the threading keys gave
  nothing measurable. No crash (rex_crash.log is build 9d9841d815's), no thread stuck. The colour-grading LUT
  readback is a frame or two late (no CPU/GPU stall). The 10 s profile lines show why: in the 17.8 fps window CPU
  total is 274 % of 400, core 3 is 56.6 % idle, cores 0-2 about 87 % busy with eleven game threads at 0x3B plus the
  renderer above them on core 1; the Main XThread runs 72 % of the time. Next (the base's port 109 and four-core
  mode): XMA decoder and JQ Workers 3-4 on core 3, Main XThread at 0x3A, as a settings-only test on the eighth NRO
  (staged with configs/mua2_eighth.toml to go back). Shader cache merged with the run's list: 5,307 variants, 0
  failed (out/renut_switch_merge5, installed; previous4_* kept).
- 16:30 The console's run of the seventh package (renut_006.log, 15:56 to 16:00, build stamp c08b13675b+changes,
  handheld, GPU 460.8 MHz, sampler off). No crash (rex_crash.log is the 07:34 run of build 9d9841d815). Shaders: 5,007
  variants made ready in 8.6 s before the game, 0 compiled on the console then, 2 to 4 uam compiles in a few later
  windows (about 1.1 s each). SMAA runs: 174 to 372 frames a 10 s window, about 1.7 ms of GPU a frame (edges 1.25,
  weights 0.3, blend 0.17). Gameplay: 17.3 fps in the heavy window (mean 57.8 ms, 1 % low 11.2 fps), GPU 27.0 ms and
  render thread 19.1 ms a frame, the game thread's waits for the renderer 0: the game's CPU side sets the frame rate.
  The fourth package's profile (rex_profile.prev.log, the 15.3 fps window): Main XThread 59.7 % CPU, 28 % of its
  samples waiting in the kernel (NtWaitForSingleObjectEx 11 %, NtReleaseSemaphore 7 %, RtlEnterCriticalSection 5.7 %,
  NtPulseEvent 3 %, KeDelayExecutionThread 1.8 %), its own code flat (no function over 2 %). CDisplay Render 36.5 %
  (70 % waiting), the 8232AFC0 worker 33.8 % (60 % waiting), uam 82 % (gone now). Next target, from the base's step
  7 k: the main thread's waits (the threading keys). Shader cache merged with the console's list and cache
  (out/renut_switch_merge4).
- 12:40 to 14:10 The PC check of the copies (run_pc_verify's keys through run_pc_local; out/pc_runs/hotverify1 to 5):
  591 of the copies reached (the menus and the boot), 5 differed only in a scratch register left over (f12, f13, v6;
  memory the same) and are kept out ("# out:" lines in localized_bulk.txt): 1,017 copies. Every run stayed in the
  menus: the guard slows the game, the timed route's presses landed in the wrong places, and the PC save changed the
  menu path. Too long spent on the route; the user stopped it ("I can test in game with the switch build"). The
  copies used only in fights are NOT checked on the PC; SMAA in gameplay not seen on the PC either (no gameplay frame
  in those runs). On the Switch the copies are in place (SASRT_HOT_IN_PLACE ON): no key turns them off.
  Lesson: a route for a slowed run needs to read the screen or the game's state, not the clock; when a check cannot
  reach its scene within a run or two, say so and ask rather than retry.
  Switch build out/build_switch_hot1.log.

- 11:50 to 12:40 The user chose "Off with SMAA" and asked to keep going without a console test in between. Following
  the base's steps (docs/mua2-notes.md, the audit table):
  - MSAA off (msaa_level = 1 in app/mua2_switch_defaults.toml and the player template app/mua2_switch.toml; both files'
    Katamari headers and values replaced). SMAA placed after MUA2's composite: banjo_renut_smaa_after_ps =
    C534DB18E122AEC9, found with the draw log on the PC (out/pc_runs/drawlog).
  - Play toml: the CPU sampler off; banjo_renut_stream_redeem false in all three test tomls (no line in the console log).
  - Shaders: the base's predictor (tools/deko3d_variant_predict.py) on the three recorded lists, then the cache with the
    predictions, --code-copy 4:6, --res-copies and --res-odd-heights: 5,012 variants (55 MB, 0 failed), a superset of
    every earlier cache, in out/renut_switch (the old one kept as previous2_*). No version 2 cache (Python 3.14 needed).
  - Machine copies: tools/switch_hot_bulk.py on the two console profiles (packages fourth and third, each with its ELF)
    -> 1,022 functions in localized_bulk.txt; code generation and post_codegen: 1,022 copies in 12 shards
    (out/codegen_hot1.log). PC build out/build_pc_hot1.log, then the PC verify run.

- 11:20 to 11:45 The user's reminder: the base's optimisation guides and the shader predictor are to be followed
  without reminders. Audit of every base step against mua2-nx: docs/mua2-notes.md "The base's optimisation steps,
  checked against mua2-nx". Found: no machine copies yet (localized.txt empty) though a console profile exists; the
  predictor, --res-copies and the version 2 cache unused; Katamari's msaa_level = 4 still in the compiled defaults
  (MUA2 draws its scene at 1040x624, 2x MSAA on the Xbox 360); SMAA on but idle (0 frames); the profiler sampler on
  in the play toml during the measured session; the audio stereo check not run.

- 11:00 to 11:10 The user: "please change the port menu to open with + and -, as well". The input driver
  (sdk/src/input/switch/switch_input_driver.cpp) takes a second combo, input_menu_combo_also (empty in the SDK; MUA2's
  tomls and built-in defaults set "PLUS+MINUS"), read at start, in the same F8 dispatch and 500 ms debounce as
  input_menu_combo (A+B+X+Y+L+R, unchanged). + is MUA2's pause, so: held whole, neither button reaches the game until
  both are up; one pressed alone reaches the game input_menu_combo_also_wait_ms late (80 ms, 0 to 250), or never if
  the other follows in that time. The menu itself waits for every button to be up before taking presses (its
  kOpening state), so the + that opened it does not close it. Switch build out/build_switch_combo.log.

- 10:17 to 10:50 Third console test (package 2026-12-08_0938_fourth; logs/renut_005.log): the game draws, plays, and
  the DLC characters are on the team page. Performance in docs/mua2-notes.md "Console status". The user asked for an
  FPS counter in a port menu (target 30) and for a look at a 60 fps mode.
  - The port menu already exists (blur-nx's game menu: A+B+X+Y+L+R opens it, + closes it). New: MUA2's own row
    (app/src/mua2_menu.cpp, game_menu.h's SetGameMenuRows), "FPS counter" (banjo_show_fps, live, off by default),
    under the frame rate row. The counter (renut_engine/Fps.h) now follows the key live and shows "N / T FPS" and the
    frame time, coloured against the target T (Mua2FpsTarget in mua2_keys.cpp: the frame cap when set, else the
    game's own presentation interval's rate, 30): green at it, yellow down to 5/6, red below. PC build and run menu1
    clean (the PC captures hold the game's image only, not the overlay: the console shows it).
  - Line endings: Python's text mode on Windows had rewritten whole files as CRLF (the base mixes LF and CRLF);
    stfs_container_entry.cpp of commit cbd58a05 had it too. All put back to the original endings around the edits.
  - 60 fps: docs/mua2-notes.md "Frame rate" (the game's igVSyncAttr found; Renut ignores the interval; the game
    times its own frames; the limiter not found yet).
  - Shader cache merged again with this session's console list (out/renut_switch_merge2: 1,278 variants, 1,269 made
    ready at start, a superset of both console caches); Switch build clean (out/build_switch_menu.log).

- 09:21 to 09:50 Second console test (package 2026-12-08_0910_third; logs/renut_004.log): past the movies into the
  first level, sound and input right, the HUD drawn, the 3D scene black.
  - No RenderDoc on the console. The PC capture of the same symptom (out/rdc/mua2_renut_gameplay_200s.rdc: the
    colour-grading LUT from zeroed guest memory) and the logs' counters stand in: the console noted the LUT page
    ("resolve destination at page 112AA read as a texture of another dimension") but made 0 LUT readbacks, where the
    PC makes them every frame ("small resolve readback ... 1024x32 to guest 112AA000"). The difference: deko3d's colour
    hand-over (banjo_deko3d_color_handover, Switch only: 618 resolves a 10 s left in the target's image, 0 on the PC)
    took the 1024x32 resolve, and a handed-over resolve never reaches QueueResolveReadbackLocked.
  - Fix (draw.cpp, the hand-over's kind test): a LUT destination (mua2_renut_lut_readback) is never handed over; a
    texture handed over before the page was noted is taken back at its next whole resolve.
  - The console compiled 92 variants (avg 460 ms each). Merged cache (tools/deko3d_variant_cache.py --generic, the PC's
    and the console's pipeline lists, --merge the console's deko3d_shaders.bin; out/renut_switch_merge1/merge.log):
    3,054 pipelines, 999 variants prepared at start, 1,007 in the cache (10.9 MB), 0 failed; a superset of the
    console's (634) and of the shipped one (538). Installed in out/renut_switch (the old pair kept in
    out/renut_switch_merge1/previous_*).
  - DLC (the user's two packs in C:\MUA2-nx\assets: Juggernaut Playable Character, More Awesome Characters; title
    4156082F, content type 2, LIVE packages holding dlc.pak, and spa.bin in the second): the base's DLC loader
    (renut_engine/dlc_install.cpp, rr6-nx's read-in-place) already serves them from <app folder>/dlc/. PC runs dlc1
    and dlc2: both registered, XamContentCreate opens both as root J, and the game opens dlc.pak inside each (the new
    "[stfs] open" line, sdk stfs_container_entry.cpp, the first 16 opens). Its probes of D:\packages\generated\dlc.pak
    and swb_map1_dlc.pak fail as on any disc without them. Whether the characters show up needs the team screen,
    later than the route goes: the console test checks it.
  - One staging folder for console tests (the user's request): tools/stage_switch_test.ps1 mirrors the newest
    package's SD files and the DLC packages into out\sd\switch\mua2-nx\ (BUILD.txt names the package and SHA-256).

- 09:05 to 09:20 First console test (package 2026-12-08_0412_second): it booted, prepared shaders in 1.1 s (538
  variants of 187 shaders, all from deko3d_shaders.bin, none compiled), showed the copyright screen, then crashed on
  the main thread at the first logo movie (gsbp_marvel.bik): "Unhandled guest access violation: read of guest
  0xFFFF0030" in sub_829C4308 (logs in out/sd/switchlogs; crash pc image+0x28242b4, addr2line on the package ELF).
  - Cause: a wrong hook. sub_829C4308 was mapped by hand as D3DSurface_UnlockRect (argument a surface, parent texture
    at +0x18), but its guest body reads the argument's own +0x30 and +0x20: it is the texture form
    (D3DArrayTexture_UnlockRect, TFU 822DA420). Called with the movie's texture (2048x1024 at B47D9000) the hook took
    its +0x18 field (0xFFFF0000, the initial flush value) as a texture and read 0xFFFF0020/30. The PC maps the whole
    4 GB guest space, so there the wrong read returned junk silently; the Switch arena ends at 0xFFDFF000.
  - Fix: hook 829C4308 with D3DArrayTexture_UnlockRect_hook (resource.cpp, tools/renut_hook_map_mua2_hand.txt).
    The other short hooked functions (8 under 9 instructions) were read against their hooks: all match.
  - Switch build clean (out/build_switch_unlock.log, 13 steps); package C:\MUA2-nx\out\builds\2026-12-08_0910_third
    (NRO SHA-256 f2704f4e...d345, only the NRO changed; personal-details check clean).
  - PC check (out/pc_runs/unlock1, 320 s, the route): the Marvel logo movie drawn right at 10 s, the first level at
    30.00 fps with its night grade at 301 s, no error lines.

- 04:11 to 04:40 The second package and the installer's release:
  - Switch build of 53901d21 (the blank-frame dump; out/build_switch_blank.log, clean) and the package
    C:\MUA2-nx\out\builds\2026-12-08_0412_second (NRO SHA-256 d4f6a0bf...59cb): the same mua2.toml, configs and
    deko3d_shaders.bin as the first; checked for personal details (the only address is the Karla font's own credit,
    in the first package too; the source snapshot has none). HANDOFFS points at it.
  - The release NRO rebuilt (out/build_switch_release2.log) and make_release.py run again: 546 variants (the PC's
    pipeline list grew by 8 in the long fights; a superset of the 538). check_release.py OK; the browser test again
    (546 variants in 47 s, a 7.16 GB zip in 158 s), check_zip.py OK. Installer commit 4353745.
  - The wait registry now records the host thread of each waiter and of each object's last set (the log's [tNNN]
    on the PC, libnx's handle on the Switch), and the [blank] dump prints both. PC build clean.
  - out/pc_runs/soak7 (900 s, that build): no stop (4 of 7 runs have stopped).
  - out/pc_runs/soak8 (that build): the stop at 04:43:18, about 70 s into the fight (5 of 8). The dump with thread
    ids: t128868 (the game's main loop: it reads the pad, and presents the blank frames after the stop) was the
    only setter of event 0xF8000054 (polled by four threads with 1 ms timeouts) and of semaphore 0xF800011C, and
    stopped setting both at the stop; the job-queue semaphore 0xF80000E4's three workers release it for each other.
    The render thread (t145264, every frame's Swap until then) is in no wait at all, and Windows' own thread times
    (5 s of the stopped run) show it using a whole core: 4,938 ms of CPU in 5,000 ms, Running. So the game's render
    thread is stuck in a busy loop, not blocked; the main loop goes on without it. Stopped at 04:44 by its id.
  - out/pc_runs/soak9 (900 s, the PC sampling profiler on, banjo_pc_profile_s = 10 at 250 Hz): no stop (5 of 9
    runs stopped). Its profile (out/pc_runs/soak9/pc_profile.log) names the render thread: the game's own
    "CDisplay Render Thread", busy about 11 % in normal play (half of its samples in ZwDelayExecution, then
    Renut's FlushDeferredVertices, SetStreamSource, SetTexture and game functions such as sub_82273878). In the
    stopped runs that thread uses a whole core. Next: the same profiler run until a stop (about one run in two), so
    the profile names the function it loops in; then compare it with this baseline.
  - out/pc_runs/soak10 (05:00 to 05:15, the same with the profiler): no stop either (5 of 10). Neither profiler
    run stopped, against 5 of 8 without it: the sampler suspends every thread 250 times a second, which may change
    the timing enough to hide it. Next time: the profiler at a lower rate (banjo_pc_profile_hz = 50), or a
    one-shot sample of only the looping thread when the blank-frame dump fires.
  - out/pc_runs/soak11 (05:17 to 05:32, the profiler at 20 Hz): no stop. With the profiler on, 0 of 3 runs
    stopped (250, 250 and 20 Hz); without it, 5 of 8. At about 60 % a run, three clean runs in a row is about a
    6 % chance: the stop looks like a timing race that any suspension of the threads disturbs. So the next step
    is the one-shot sample: when the blank-frame dump fires, suspend only the looping thread a few times and log
    its host PC (the generated function it is in). Out of time for this session.
- 03:00 to 03:30 Soak runs (Renut, the gameplay route to 278 s, then X every 3 s and both sticks wandering).
  - out/pc_runs/soak1 (900 s): 0 errors, private memory flat near 930 MB, 30 fps throughout. But from about 412 s
    (03:05:25) the screen is solid green (0,153,0) in every capture from 420 s to 840 s. The renderer's 10 s report
    shows 0 draws a window from then on while 300 frames a window are still presented, and it comes from another
    guest thread (t139872 instead of t144180, never seen before 03:05:30). XMA decoding stops 10 s later; file reads
    are only the small steady stream reads. Read as: the game's main thread stopped making frames (a hang or a wait
    that never ends) and another guest thread keeps calling Swap with nothing drawn. No error line, no thread dump on
    the PC (the stall watchdog is Switch-only), no stop of the process.
  - out/pc_runs/soak2 (600 s, the same input; meant for the emulated GPU, but banjo_renderer in the toml kept
    Renut): no stop. At about 490 s the game paused on the Healing Token tutorial popup (it waits for A), drawn
    right until the end. So soak1's stop does not repeat from the same input: timing-dependent.
  - out/pc_runs/soak3 (X and A alternating every 1.5 s so popups close): the same stop at about 354 s (03:34:30),
    after the 360 s capture's normal fight. The thread that had made every frame (t144728, the game's render thread)
    went silent; Swap then came from t140900, the thread that reads the pad (the game's main loop), with 0 draws, 30
    frames a second. The main loop still read the pad afterwards. Stopped at 03:36 (my own process, by its id).
  - So: reproduced in 2 of 3 runs, after 1 to 2.5 minutes of fighting. The game's render thread stops (cause not
    known: a wait that never ends, a guest code path, the kernel or Renut), its main loop keeps presenting blank
    frames. Diagnostic added (app/src/profiler/profiler.cpp, mua2_blank_frames_dump_seconds = 2): after 2 s of frames
    with no draw, every guest thread's call chain goes to the log once (PC and Switch), and the Switch stall watchdog
    treats such frames as no frame, so it dumps the guest waits too.
  - out/pc_runs/soak4 (600 s, the new build): no stop. out/pc_runs/soak5 (900 s): the stop at about 335 s
    (03:53:02); the dump fired 2 s later. Its call chains are empty: every saved-lr slot on the guest stacks reads 0
    or the 0xBEBEBEBE fill, since the generated code keeps the link register out of memory (elide_lr_stores). So
    the dump now also lists the guest waits blocked right now (the SDK's wait registry, turned on on the PC through
    a new waitreg::TurnOn, since the executable does not link the SDK's data symbols from the app): the object,
    its type, for how long, the waiting guest's LR, and whether the object was set after the wait began.
  - out/pc_runs/soak6 (that build): the stop at about 04:10:30, 90 s into the fight; the dump 2 s later listed 13
    blocked guest waits (stopped at 04:11 by its id, for the Switch build). The guest LRs are 0 here too. What they
    show:
    - three threads blocked for 2.0 s (since the stop) on semaphore 0xF80000E4, released 5,052,595 times before and
      last 2.0 s ago: a job queue whose workers went idle when their producer stopped (on the PC the semaphores
      are Win32's own, so a lost wake-up is unlikely; "released after one wait began" fits another waiter taking it);
    - four waits polling event 0xF8000054 with 1 ms timeouts: set 321,588 times (about 870 a second) and reset
      138,442 times, the last set 2.0 s ago, at the stop;
    - one wait on any of three events (0xF8000100, the first) that were never set;
    - long-idle waits from before the fight (a thread handle for 374 s, three semaphores for 196 to 317 s).
    So whatever sets event 0xF8000054 stopped with the render thread; the render thread itself is not in a
    registered wait (spinning, or polling that event). Next (handoffs): find who sets and who polls 0xF8000054
    (NtSetEvent / KeSetEvent callers by handle, then the guest functions), first on the PC with a breakpoint-style
    log of the last few setters.
- 02:56 to 02:59 The Bink logo movies with Renut (out/pc_runs/bink1, a picture every 2 s for 40 s): drawn right
  (Marvel's logo at 12 s, Activision's animation at 22 s). The black movies noted on 2026-12-07 are the emulated GPU's
  only; PACKAGE_NOTES.txt (dist and the first package's copy) no longer lists them as a known fault, and console test 1
  asks whether they play with their pictures.
- 02:50 to 02:55 kernel_handle_lookup_striped's PC check run (out/pc_runs/striped1): clean (0 errors, the same route
  and picture, 30 fps); off in the first package until the console (docs/mua2-near-exact.md, handoff 1).
- 02:46 to 02:48 Audio stereo check (the prompt's step 5), PC runs with audio_channel_census = true:
  out/pc_runs/inst1 (the default speaker config 0x00010001, 32 windows of 10 s) and out/pc_runs/stereo1
  (audio_speaker_config = 1, analog stereo only, 15 windows). Both: FL, FR, RL and RR carry sound in every frame from
  the menus on, C in some windows, LFE never. MUA2 mixes 5.1 whatever the console reports, so the stereo-only value
  saves nothing; the default stays (exact, Xenia's) and the port's fold to stereo (sdk/src/audio/downmix.cpp) keeps
  the rear channels in both speakers.
- 02:39 to 02:45 Gameplay on the PC from the web installer's output (out/pc_runs/inst1): the browser test's zip,
  game_root extracted to C:\MUA2-nx\out\installer_game (its sounds/*.pak as .lz4b), Renut, the route to 330 s. Every
  .lz4b opened by the SDK's reader ("[lz4b] ... blocks of 256 KB"); the first level drawn with its grade and HUD
  (captura_010_0300s.png); 30.00 fps (1 % low 21.3 fps).
- 02:27 to 02:42 The web installer, end to end (C:\MUA2-nx\mua2-nx-installer, commit ebf5d77):
  - The release NRO (app/out/switch_release, BANJO_RENUT_RELEASE_SHADERS=ON: no game shader inside, 62.5 MB, 17 min
    with 6 jobs); make_release.py with the records, the PC's pipeline list (--variant-arg=--generic: 538 variants,
    the package's list) and mua2.toml / deko3d_prepare.txt as release files.
  - test/browser.html in a headless Chrome (scratch profile) over serve.py: 264 shaders made from the game's own
    files, 538 variants compiled in 44 s, a 7.07 GB zip in 138 s; test/check_zip.py OK (every CRC, the release
    files, all 1,697 game files byte for byte, every LZ4 block; lz4 through a pure-Python stand-in in the scratch
    folder, since the PC has no lz4 package and downloads are off).
  - Three failed tries first: Chromium refused some of the test's own fetches at random points (1.17 GB, 1.78 GB,
    0.96 GB; none reached the server) on this PC short of memory (1.1 GB of 9.7 GB free). The test server's backlog
    raised to 128 and the test's reads and writes retried (6 writes retried in the passing run). The page itself
    reads Files and streams through its service worker, so it never takes those paths.
  - Packing measured and turned off: LZ4 took the sound archives from 1,087 MB to 1,004 MB (83 MB of 7.07 GB); at
    the console's ~590 MB/s LZ4 decode that is about 1.7 s of CPU to save about 0.9 s of SD reads.
- 02:07 Package C:\MUA2-nx\out\builds\2026-12-08_0207_first (tools/package_switch.ps1 -Name first): mua2-nx.nro
  64.0 MB, SHA-256 e1bf5a4823a885ad153670f7143d3e18f3463e42e8f2b7422a5d07432b5b9919, commit 57eee7d4; mua2.toml (the
  player's renut_play.toml), configs\, deko3d_shaders.bin (538 variants), deko3d_prepare.txt, the ELF, the source
  snapshot, README and PACKAGE_NOTES. Checked for personal details (the NRO, the ELF, the tomls, the notes and every
  file of the source snapshot outside thirdparty/): none (the only hits: function names such as CpuLowMarkMb, a font
  author's address in a third-party credit, the base's placeholder console IP).
- 01:58 to 02:06 Ryujinx (EmuDeck's stock build, C:\ryu-data\mua2): three runs, none reaches a picture.
  - Free commit memory was 10.1 GB (the user's own programs hold the rest); the script's 12 GB floor is this port's
    own margin, so the runs used -MinCommitGB 9 (4 GiB guest DRAM, expand_ram off) with a watcher that would have
    stopped the run's own process under 1.5 GB (lowest seen 9.2 GB).
  - emu1: "Unknown MRS 0xD53B2521" at 13.7 s: GCC 16.1's libgcc unwinder reads GCSPR_EL0 behind a chkfeat test
    (skipped on the console; ARMeilleure translates the skipped block and throws on the first C++ throw, even a caught
    one: renut-nx docs/deko3d-port-faq.md, Futari). emu2: the same for TPIDR2_EL0 (0xD53BD0AE).
  - For the emulator only, app/out/switch_emu/renut.nro is a copy with the five accesses replaced (2 mrs gcspr_el0
    and 2 mrs tpidr2_el0 to mov Xt, #0; msr tpidr2_el0, xzr to nop; the same counts as the ELF's disassembly). The
    package's NRO is the unpatched one: the console never runs those instructions.
  - emu3: the NRO loads, runs its C++ start-up, makes the display layer and writes deko3d_shaders.bin.idx, then
    rex::memory::Memory::Initialize fails at 15.3 s (Runtime::Setup, stack resolved with addr2line): Ryujinx answers
    "MapProcessCodeMemory() = InvalidHandle" to the current-process pseudo-handle the SDK passes when no loader gave a
    process handle. MUA-nx found the same on this PC (its progress log, 2026-12-04 emu2): only the base's patched
    Ryubing accepts it. Not fixable here without an emulator change: the console is the next test.
- 01:40 to 01:49 (during the Switch build; no source of the build touched) The web installer: a fork of the
  renut-ultimate installer at C:\MUA2-nx\mua2-nx-installer (local clone, commit 5275ada; the base installer is only
  read). tools/mua2_shader_records.py: all 264 shaders placed in the player's own copy, 3 in default.xex and 261 in
  27 entries of packages/generated/loosefiles.pak (0.4 MB read, 1.4 MB inflated). The page's new "iga" codec
  (lib/sources.js) checked in the built-in browser against those records over the fork's 127.0.0.1 test server: 261
  of 261 containers match their SHA-256, 230 ms. game.json packs only sounds/*.pak with LZ4 (a zlib-1 sample: sounds
  0.74 of their size, packages and movies 0.96, already compressed). The release shader files
  (tools/renut_release_shaders.py: the shader table without SPIR-V, app/out/renut_switch_release) made for the
  release NRO (BANJO_RENUT_RELEASE_SHADERS=ON), built after the package's everyday NRO. No Node.js on this PC (and no
  downloads), so the page is tested in the browser (test/browser.html) instead of test/full_node.mjs.
- 01:37 Switch build started (app/out/switch, first configure). Before it: uam and SPIRV-Cross staged
  (tools/deko3d_build_tools_local.sh), the deko3d GLSL package (tools/switch_shaders_local.ps1: 264 shaders, 264
  compiled with uam, 964 KB), the Switch shader cache (73 KB + 610 KB of SPIR-V) and the prebuilt DKSH cache from the
  PC run's pipeline list (out/renut_switch/deko3d_shaders.bin: 1,596 pipelines, 538 stage variants, 7.6 MB, 0 failed;
  deko3d_variants.txt for the start-up preparation).
- 00:58 to 01:32 Renut on the PC: gameplay drawn right (out/pc_runs/renut5, 30 fps). The 3D scene was black with the
  HUD drawn: RenderDoc capture out/rdc/mua2_renut_gameplay_200s.rdc (the in-app trigger banjo_renderdoc_game_s under
  renderdoccmd), read through renderdoccmd's zip.xml export (tools/rdc_xml_resources.py): the scene target right, the
  front buffer only the HUD. Cause: the colour-grading LUT, a 1024x32 resolve sampled as a 32x32x32 3D texture, came
  from zeroed guest memory. Fix: mua2_renut_lut_readback (commit cb4b31ff; docs/mua2-notes.md "PC status with
  Renut"). The first fixed run had red and blue exchanged in the LUT (Iron Man blue); destinations Renut stores in
  render order now get them exchanged back.
- 00:30 to 00:52 The Renut PC build links (Renut's two game calls moved: GetCurrentThreadId sub_829B2518, XMemFree
  sub_829BAE70, by shape and by D3DResource_Destroy's calls). First Renut run (out/pc_runs/renut1): the game's own D3D
  init ran (VdInitializeRingBuffer called, no device hook, no picture). Cause: tools/direct_calls.py had made the
  calls direct while the hooks still named Katamari's addresses, so CreateDevice's caller called the original past
  its hook. post_codegen rerun in full (direct_calls, flush_mode_flow, liveness and copies all read the hook set; 13 min, 145
  of 311 generated files changed). Dist tomls (tools/make_mua2_tomls.py), README and package script made for MUA2
  (commit ed9c0733).
- 00:25 PC build with Renut on started (app/out/pc reconfigured BANJO_RENUT_RENDERER=ON; the emulated GPU stays
  selectable). KATAMARI_RENUT_HOOKS renamed MUA2_RENUT_HOOKS.
- 00:13 to 00:22 Renut moved to MUA2 (commit 312c5f3a): 310 hooks remapped; device offsets applied in two composed
  steps and checked against N&B's values (MUA2's device is N&B's layout: docs/mua2-device-layout.md, Status); nine
  guest data addresses paired through the D3D functions (tools/mua2_guest_data_apply.py: state tables 0x82B3CE50 /
  0x82B3D310, format table 0x820CF1B0, full viewport 0x820CF080, D3DCAPS9 0x820CF868, build qword 0x82B3D458,
  VdGlobalDevice slot 0x82000604, HiZ owner 0x83317C08, XPhysicalAlloc's large-page flag 0x833178DC). The address
  sweep (tools/mua2_va_sweep.py) leaves only N&B features that are not built (widescreen.cpp, photo_capture.cpp,
  banjo_me_hooks.cpp) or off by default (mnk_controls, the native reverb).
- 00:12 Indirect call census in gameplay (out/pc/indirect_census.txt): 5,533 sites, 172,737 calls a second; 321 sites
  promoted (app/indirect_promotions.txt, 78.2 % of the calls).
- 23:55 CG-13 and near-exact censuses in gameplay: docs/mua2-near-exact.md (CG-13 1 of 41 windows, vector ops only;
  the near-exact set 0 everywhere; kernel_handle_lookup_striped cleared by the threading census).

## 2026-12-07

- 23:38 GAMEPLAY on the PC (Renut off, emulated GPU, D3D12 back end): boot19 with tools/run_pc_local.ps1 and the
  input route below reaches the intro cutscene (80 s) and the first level with the team on screen (281 s), 30 swaps a
  second in play (600 CP swaps every 20.0 s: the game's own 30 fps cap). Menus, HUD, characters and lighting look
  right in the screenshots (out/pc_runs/boot19/). Route (seconds from the first pad read, 'A@3r' = A held for three
  of the game's pad reads): 10 A, 14 START, 18 A, 22 START, 26 A (Play Game), 30 DOWN, 31.5 DOWN, 33 A (Begin
  Story), 37 DOWN, 38.5 A (Yes, begin a new game), then A every 6 s. "Continue" with no save leads to a "no saved
  games" dialog and back, so a route must pick Begin Story.
- 23:20 The black window explained: only the four Bink logo movies are black (pure zero pixels); the game renders the
  title and menus once they are skipped. RenderDoc capture out/rdc/mua2_xenos_s1500.rdc (swap 1500, D3D12, about 140
  draws a frame into 2x / 4x MSAA targets, two predicated tiles of 864 and 416 px resolved into front buffers
  0x102B0000 / 0x10648000, the same addresses VdSwap passes). qrenderdoc's scripted trigger (tools/rdc_trigger.py)
  never starts its script on this PC, so the capture was taken from inside the process: REX_RDC_SWAP=N in
  command_processor.cpp (also dumps the guest front buffer; it reads all zero because the emulated GPU keeps resolves
  in its GPU-side copy of memory, even with readback_resolve=full). Open: the Bink movies (next item for the PC).
- 23:00 VFS: relative paths ("movies\hd\eng\x.bik") now retried as game:\ + path (virtual_file_system.cpp); the four
  logo movies open. Ring diagnostics added (VdSwap / CP swap counts, CP write pointer, MMIO store counts, stuck
  WAIT_REG_MEM): the ring flows (about 950 write pointer updates a second, read keeps up, 0 missed MMIO stores).
- 22:36 First PC build (Renut off) failed to link: 12 Renut-only symbols (display_sync, frame_stats, per-mode
  MSAA / SMAA keys) called by always-built files. app/src/mua2_renut_off_stubs.cpp (the "off" answers, as mua-nx did)
  compiled only with BANJO_RENUT_RENDERER=OFF; rebuilding.
- 22:20 to 22:35 While the build compiled (no source edits): calling-convention censuses (docs/mua2-notes.md: both
  clean once read: the v0 entry reads are loop paths, the r0 exit reads the debug trap); Renut map extended by the
  reachability sweep (tools/mua2_d3d_sweep.py: BeginTiling / EndTiling raw hooks the map's pattern missed, the shader
  constant I setters), 310 hooks; device layout votes and hand checks (docs/mua2-device-layout.md); the IGA archive
  reader and shader dump (264 containers, 86 VS / 178 PS); media inventory (44 Bink 1 movies, 2,082 MiB: no H.265
  encoder here, kept); the input poll sub_822339F0.
- 22:13 post_codegen done (14 min); PC build started (the build runs post_codegen again itself, another 14 min).
- 22:00 Renut hook map composed for XDK 2.0.8276 (tools/mua2_hook_map.py plus the hand file
  tools/renut_hook_map_mua2_hand.txt): 306 placed (222 render and sampler state getters / setters by MUA2's tables
  0x82B3CE50 and 0x82B3D310, 84 others by TFU-nx-ult's hook lines, d3d_align pairs and opcode shapes), 0 open, 0
  duplicates. Not applied yet (no source edits while the build compiles).
- 21:58 to 22:10 glslang built; post_codegen running, then the first PC build (Renut off, emulated GPU).
- 21:57 Codegen with the register-diet keys (non_volatile_as_local, elide_lr_stores, non_argument_as_local with a keep
  list of 6,110 ENTRY / RET functions from tools/non_argument_audit.py); read_before_write.py: 40 reports, none a
  fragment (36 mfcr forms, two xor self-clears, the setjmp caller's env save, one infeasible path).
- 21:55 Katamari's game layer taken out (tools/strip_katamari_mua2.py): keys, tomls, built-in config renamed mua2_*,
  its stage diagnostic and WMV hook unbuilt, its hot / hand / promotion lists, function and override entries, PGO
  profiles, icon, forwarder files and dist folder removed. renut_config.toml without the register-diet keys for the
  first code generation.
- 21:45 First codegen: 24 unresolved tail jumps declared in renut_funcs.toml; pointer_fixpoint (94, no jump-table
  false positives) and gap_sweep (139) to a fixpoint; built_ptr_scan 0 candidates; switch_check 0 truncated / wrong /
  missed tables. setjmp 0x82A6CB60, longjmp 0x82A69B20.
- 21:40 Repo made from `git archive` of the base's HEAD f78a0420; port-local build and Ryujinx scripts from mua-nx
  (paths changed to this port). Ryujinx data folder C:\ryu-data\mua2 (the EmuDeck Ryujinx's system folder and
  bis\system firmware; no saves, no sdcard content; Config.json with file logging off, as mua-nx's).
- 21:35 Disc extracted (tools/extract_iso.py) into C:\MUA2-nx\game: 1,699 files, 6.6 GB; title ID 4156082F; XDK
  2.0.8276 (tools/xex_info.py).
- 21:28 Session start. Deadline 06:00 on 2026-12-08 (about 8.5 hours).
