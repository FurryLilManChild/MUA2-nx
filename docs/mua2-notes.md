# Marvel: Ultimate Alliance 2: port notes

Game-specific findings and fixes of mua2-nx (the Switch and PC port on renut_nx_ultimate_base f78a0420). Newest
facts are added in their section; the time-ordered record is docs/progress-log.md.

## The game

- Disc: `Marvel - Ultimate Alliance 2 (USA, Europe).iso` (7,838,695,424 bytes), extracted with the base's
  `tools/extract_iso.py` into `C:\MUA2-nx\game` (1,699 files, 6.6 GB). Game data is never committed.
- default.xex: **title ID 4156082F**, media ID 39B3E2C9, version 0.0.0.1, disc 1 of 1, image base 0x82000000, entry
  point 0x829AD7F0, image size 21,102,592 bytes (0x1420000), original PE name `Alliance-xenon-fin.pe`.
- **XDK 2.0.8276** for every static library (D3D9, XAUDIO2, XMCORE, ...; `tools/xex_info.py`); kernel and XAM imports
  2.0.8276 (min 2.0.7371). Between the base's Katamari (2.0.5632), N&B's title update (2.0.7978) and Angry Birds
  (2.0.9407).
- Title update and DLC: none.

## PC status (emulated GPU, 2026-12-07 23:38)

- Boots to gameplay with `--gpu_plugin=xenos` (D3D12 back end): title, menus, intro cutscene, first level, 30 fps
  (the game's cap: 600 swaps every 20 s). The route for test runs is in the progress log (23:38).
- Known faults: the four Bink logo movies show black on this emulated-GPU path (they play: audio streams, the files
  open; the picture is pure zero). With Renut they are drawn right (2026-12-08, out/pc_runs/bink1: a picture every
  2 s, Marvel's logo at 12 s, Activision's at 22 s), and the Switch uses Renut, so this one is not chased. Expected failed opens (probes, files not on the disc): `D:\packages\generated\maps\package\menus\ng_movie.pkgb`,
  `D:\data\review_paths.xmlb`.
- Fixes this game needed: relative paths resolved as `game:\` (VFS fallback); the RENUT=OFF stubs
  (`app/src/mua2_renut_off_stubs.cpp`).
- PC diagnostics: `REX_RDC_SWAP=N` (env) dumps the guest front buffer at swap N and makes an attached RenderDoc
  capture swaps N to N+2 into `app/out/pc/rdc/` (`tools/run_pc_rdc_local.ps1` starts the game under renderdoccmd);
  `tools/png_stats.py` measures screenshots without Pillow; the first 300 resolves and every 2000th are logged with
  their destination.

## PC status with Renut (2026-12-08 01:32)

- `--banjo_renderer=renut` (D3D12): title, menus and the first level with the team, HUD and the night colour grade
  as the emulated GPU draws them (out/pc_runs/renut5 against out/pc_runs/boot19), 30 fps (the cap), render thread
  4.5 ms and GPU 8.3 ms a frame.
- Three things were needed: Renut's two game calls at MUA2's addresses (GetCurrentThreadId sub_829B2518, XMemFree
  sub_829BAE70); post_codegen rerun after the hook remap (direct_calls had sent CreateDevice's caller past its hook:
  the game's own D3D init ran and nothing drew); and the colour-grading LUT readback (below).
- The black 3D scene (RenderDoc capture out/rdc/mua2_renut_gameplay_200s.rdc, read with tools/rdc_xml_resources.py
  after `renderdoccmd convert -c zip.xml`, since qrenderdoc's script mode does not start here): the 1040x624 scene
  target held the right picture (out/rdc/renut_scene_1886_x3.png), the front buffer only the HUD. The grade renders a
  1024x32 LUT, resolves it into a 2D texture (base 112AA000, tiled 8_8_8_8, 8in32) and samples that memory as a
  32x32x32 3D texture; Renut kept the resolve on the host, the 3D texture came from zeroed memory and the grade gave
  black. `mua2_renut_lut_readback` (draw.cpp, default on) writes such a resolve back to guest memory (the ssasr
  small-readback path, widened: per-entry row pitch, up to 1024x64, red and blue exchanged for destinations stored in
  render order, store cards cleared). Not exact in time: the LUT the 3D texture reads is one or two frames old (it
  changes only with the scene's grade). Console cost: one 128 KB copy and readback a frame.
- Renut's own diagnostics that helped: `banjo_renut_diag_resolve_trace` (one frame every 30 s of resolves, clears and
  target changes), `banjo_renderdoc_game_s=N` (a RenderDoc capture N seconds after the first game frame, under
  renderdoccmd), the `[flash]` warnings.

## The game's files (step 8's measurement, and where the shaders are)

6.6 GB in 1,699 files (2026-12-07):

| Kind | Files | Size | What |
| --- | --- | --- | --- |
| `.pak` (packages/generated, sounds) | 1,608 | 4,649.6 MiB | IGA archives (magic 1A 41 47 49, version 4): 90,556 entries, 7,906.9 MiB inflated |
| `.bik` (movies) | 44 | 2,081.8 MiB | Bink videos |
| default.xex, system update, nxeart, xml / xmlb | 47 | 20 MiB | |

**IGA layout** as read on this disc (tools/mua2_shader_dump.py): entry count at 0x0C, N name hashes from 0x30, then N
entries of (offset, uncompressed size, first chunk index); entry data in 0x8000-byte chunks, each on a 0x800 sector:
a big-endian u16 length, then raw deflate. Two chunk tables follow the entries (u16 and u8 sector offsets, high bit =
compressed; the u8 one for the smaller entries). The names table (entry at 0x800 in the first file read) is
compressed the same way and holds little-endian words. 60,676 chunks did not inflate and were read as stored
(sound data, by the counts; to confirm when the media work reads them).

**Shaders**: XDK 2.0.8276's container (magic 0x102A1100 pixel / 0x102A1101 vertex), the form the base reads. 264
unique: 86 vertex and 178 pixel, 261 of them in `packages/generated/loosefiles.pak` (one shader library) and 3 in
default.xex; written to out/renut_shader_dump as {vs,ps}_<xxh3>.bin with where.txt (game data, never committed).
Run with Python 3.11 (xxhash; not isolated, since xxhash is in its user site-packages).

**Media compression (step 8), decision 2026-12-07 22:50**: the movies are 44 RAD Bink 1 files (`BIKi`, 1280x720,
2,081.8 MiB, movies/hd/<language>/), the path blur-nx and kameo-nx took to H.265 (docs/media-compression.md
section 5, `bik_hevc_pack.py`, about 22 % of Bink's size). This PC has no ffmpeg or H.265 encoder and the run allows no
downloads, so no movie is re-encoded in this run; the measured sizes are recorded for the installer's H.265 path. The
IGA packages are already deflate-compressed (7,906.9 MiB inflated from 4,649.6 MiB), so LZ4 / ZXC repacking would
grow them; sound banks (sounds/*.pak, 1.1 GB) hold XMA, whose Opus path needs an encoder this PC lacks too. Nothing in
the package is changed from the disc's bytes.

Measured 2026-12-08 (the web installer's browser test): LZ4 HC in 256 KB blocks takes the sound banks from 1,087 MB
to 1,004 MB (8 %; 83 MB of the 7.07 GB package; music_definitions.pak 96.5 %, common_bank.pak 71.6 %). At the
console's ~590 MB/s LZ4 decode that is about 1.7 s of CPU to save about 0.9 s of SD reads, so the installer packs
nothing either. The SDK's .lz4b reader works for MUA2 (the PC played the first level from those files).

## Known fault: the render thread stops in long fights (2026-12-08, PC)

- In 5 of 11 soak runs (out/pc_runs/soak1 to soak11: the route into the first level, then X and A pressed every
  1.5 to 3 s with both sticks wandering) the picture went solid green (0,153,0) after 1 to 2.5 minutes of fighting
  and stayed so at 30 fps, with no error and no crash. The thread that presented every frame (the game's render
  thread) goes silent; Swap then comes from another guest thread (in soak3 the one that reads the pad, the game's
  main loop) with 0 draws; sound effects stop being decoded within 10 s.
- The blank-frame dump (mua2_blank_frames_dump_seconds, default 2; app/src/profiler/profiler.cpp) fires after 2 s
  of frames with no draw: every guest thread's call chain (empty in this build: no return addresses in guest
  memory) and the guest waits blocked now (the SDK's wait registry, turned on for it through waitreg::TurnOn). On
  the Switch the stall watchdog also counts such frames as no frame and writes its own dump.
- soak6's waits: the job-queue semaphore 0xF80000E4's three workers idle since the stop; four polls (1 ms timeouts)
  of event 0xF8000054, set about 870 times a second until the stop; no registered wait for the render thread. Cause
  not known yet (the game, the kernel layer or Renut); next: log the setters and pollers of that event.
- soak8 (thread ids in the dump, d8facf09): the main loop was that event's only setter; the render thread, the
  game's "CDisplay Render Thread" (named by the PC profiler in soak9), is in no wait and uses a whole core
  (Windows' thread times: 4,938 ms of CPU in 5 s). It is stuck in a busy loop. Next: the PC profiler
  (banjo_pc_profile_s = 10) on until a stop, to name the function; out/pc_runs/soak9/pc_profile.log is the
  normal-play baseline (about 11 % busy).
- Not a picture fault: the stopped frames have no draws, so no RenderDoc capture was taken.

## Switch, emulator and installer status (2026-12-08 02:50)

- Switch NRO (app/out/switch, 64.0 MB, commit 57eee7d4): builds clean with devkitA64 GCC 16.1, deko3d only, no Opus
  (REX_NO_OPUS); package C:\MUA2-nx\out\builds\2026-12-08_0207_first. Never run on a console yet.
- Ryujinx (EmuDeck's stock build): does not get past the guest memory arena (MapProcessCodeMemory with the
  current-process pseudo-handle is refused; the base tests in a patched Ryubing). Before that, two stops in libgcc's
  unwinder (mrs GCSPR_EL0 and TPIDR2_EL0, skipped on hardware by chkfeat, translated anyway by ARMeilleure): an
  emulator-only copy (app/out/switch_emu) has the five accesses replaced; the console NRO keeps them.
- Web installer: C:\MUA2-nx\mua2-nx-installer (a fork of the base's; its README "mua2-nx-installer"). The release
  NRO (app/out/switch_release, no game shader) plus the page make the package from the player's disc: all 264
  shaders from the disc's own files (tools/mua2_shader_records.py, the page's "iga" codec), 538 variants. Tested end
  to end in a headless Chrome; the PC played from its output. Not published.
- Audio: MUA2 mixes 5.1 whatever XAudioGetSpeakerConfig reports (FL, FR, RL, RR in every frame, C sometimes, LFE
  never); the port folds it to stereo with the rear channels. audio_speaker_config stays at the default.

## Console status (2026-12-08 10:17, package 2026-12-08_0938_fourth)

- Boots, prepares 999 shader variants in 1.6 s (none compiled at start), plays the movies, menus and the first level
  with its colour grade; sound and input right; the DLC characters (Juggernaut, More Awesome Characters) on the
  pause menu's team page (the user's report; logs/renut_005.log: both packages read in place, dlc.pak opened).
- Menus: 60 game frames a second. Gameplay, handheld (CPU 1020 MHz, GPU 460.8 MHz): 15 to 21 fps in the first level
  (10.6 at worst, 44 in light moments). Per frame: GPU 30 to 36 ms, Renut's render thread 18 to 22 ms, about 1,200 to
  1,400 draws; the game's main thread about 72 % busy (rex_profile.log), so the GPU and the main thread are both over
  the 33.3 ms of 30 fps. uam compiled 54 variants during play (avg about 460 ms each, the hitches); merged since
  (out/renut_switch_merge2: 1,278 variants, a superset of both console caches).

## saulob's PC port of the same game, read 2026-12-08

github.com/saulob/marvel-ultimate-alliance-bundle-recompiled (v0.2.0, pushed 2026-10-29): MUA1, Gold and MUA2 for
Windows and Linux on stock ReXGlue 0.10 (its official runtime binaries plus 180 patches) and the SDK's EMULATED GPU
(D3D12 / Vulkan), with DLSS, FSR, a launcher and cheats. Its MUA2 is the same default.xex as ours (SHA-256 2613DC17...,
12,664,832 bytes), so its guest addresses apply here as they are. NO LICENSE on the project's own code: we take
facts and ideas and write our own code; nothing is copied.

Not a reason to change our approach: our CPU side is further along (codegen speed options, post-codegen, 1,017
copies, skip_msr with native compare-and-swap) and our GPU side is Renut on deko3d, not the emulated GPU its graphics
patches tune. What it tells us:

| Finding (its file) | For mua2-nx |
|---|---|
| Native memcpy sub_82A616F0, memset sub_82A61C20, memmove sub_82A65700 (crt_native.cpp) | memset is our console profile's 2nd hottest function (536 samples), memcpy 19th (127): hand natives (exact: the same bytes; guest memory only, never MMIO) |
| Alchemy semaphore wait sub_822E7400 is the Havok allocator's lock around every allocation and free (guest_semaphore.cpp; count kept at +24, kernel handle at +20) | explains the semaphore traffic (11,661 releases a second in the PC census) and part of the main thread's 28 % kernel waits: a user-space fast path for it is the next step of the threading target |
| High frame rates (frame_limiter.cpp, swap_hooks.cpp, frame_pacing.cpp): the D3D present callback sub_829C6410 carries the swap interval in bits 8-11 of r3 (cleared = flip at once); a host limiter in VdSwap; the game steps by a variable wall-clock delta (World + 1676, World::Update sub_826011D8); the game clock sub_827ECB38 floors its step at 10 ms (midasm 0x827ECCB0, f0), which only matters above 100 fps; options init sub_82533548 keeps max_fps's interval at options + 24 | a 60 fps option is a small, known change; the PC port ships 60 as its default, so the game logic copes. On the Switch it only helps once the CPU side reaches about 16 ms a frame (now 58) |
| Atomic sections of the job scheduler (sub_822EB1E0 and others) as native atomics without the interrupt lock (overrides.toml) | already so here: skip_msr and the guest compare-and-swap (app/generated/hot/n_822EB1E0.h) |
| Alchemy reference counts, matrix helpers, IsOfType (alchemy_native.cpp) | only 8228F638 is in our profile (46 samples): low |
| Redundant D3D state sets dropped (d3d_state_filter.cpp) | for the emulated GPU's register uploads; Renut binds by content already; the guest render thread waits 70 % of its samples: low |
| Skip intro (midasm 0x8252A72C, r31) | a player option later, not speed |

## Port menu buttons (2026-12-08)

- A+B+X+Y+L+R (input_menu_combo) or + and - together (input_menu_combo_also = "PLUS+MINUS", mua2-nx's second combo)
  open the game menu; + closes it. With + and -, a single one pressed alone reaches the game 80 ms late
  (input_menu_combo_also_wait_ms), so pressing them a little apart does not also pause the game; held together
  neither reaches the game. Not yet seen on the console.

## The base's optimisation steps, checked against mua2-nx (audit, 2026-12-08 11:40)

The base's guides (docs/porting-a-360-game-prompt.md steps 1 to 10, render-thread-turn-offs.md,
shader-variant-predictor.md, hand-and-machine-optimising-guide.md, optimising-functions.md, off-by-default.md) are
the checklist for every performance round. Each row: what the base says, where mua2-nx stands, the evidence.

| Base step | mua2-nx now | Next |
|---|---|---|
| Codegen options + post-codegen steps (step 1) | on: "optimised codegen (non-volatile locals, non-argument locals, fp mode lookahead, CPU rounds 1-3)", 148 of 158 enhancements active (renut_005.log) | none |
| Calling-convention censuses (step 2) | done (this file, "Calling-convention censuses") | none |
| Near-exact switches with censuses (step 7) | done for the cleared set (docs/mua2-near-exact.md) | stack-frame elisions census not run |
| MSAA (step 3: the game's own count is the user's decision) | DECIDED 2026-12-08 (the user: "Off with SMAA"): msaa_level = 1 in the built-in settings and the player template. Before: app/mua2_switch_defaults.toml still carries Katamari's `msaa_level = 4` (a Katamari user decision of 2026-11-24, copied with the template, never revisited). MUA2's scene is 1040x624, which at 2 samples fills the Xbox 360's 10 MB EDRAM exactly, so the console very likely draws the scene with 2x MSAA | the user's call: game's own 2x (as now) or 1x with SMAA, per mode (msaa_level_handheld / _docked, menu rows exist) |
| SMAA only after the final composite (step 3) | was idle (0 frames: the base's value was N&B's shader). Now banjo_renut_smaa_after_ps = C534DB18E122AEC9, MUA2's composite (PC draw log out/pc_runs/drawlog, frames 6007-6008: one full-screen draw into the 1280x720 target after the 1040x624 scene, the 320x180 / 160x90 bloom and the 1024x32 LUT, before the HUD's D472E62743BBB1BC draws) | the console's SMAA line must count frames |
| Render-thread turn-offs (step 5, render-thread-turn-offs.md) | sasrt_gpu_skip_inert_draws false (0 in all windows), switch_perf_count_calls false. The other three print no line in renut_005.log (inherit_same, tags_check, stream_redeem) | stream_redeem false since 2026-12-08 (all three test tomls); the other two: check why their lines are absent |
| Measurements off in a player's build | FIXED 2026-12-08 (switch_profile_stacks false in renut_play.toml). Before: renut_play.toml (the test mua2.toml) has switch_profile_stacks = true and renut_gpu_profile = 10: the console's 15 to 21 fps were measured WITH the sampler pausing every thread | the play toml: sampler off; profiles from configs/renut.toml sessions only |
| Audio stereo check (step 5) | DONE 2026-12-08 (PC; this row was left stale until 2026-12-10): out/pc_runs/inst1 (0x00010001) and stereo1 (audio_speaker_config = 1) both fill FL, FR, RL, RR every frame, C in some windows, LFE never: MUA2 mixes 5.1 whatever it is told, so the setting saves nothing and the default stays. The game's own mixer runs on its 8232AFC0 threads (2026-12-10 fusion profile: #12B 29.5 % of a core in fights, sub_822F9240 a scalar float multiply-add mixer 44.5 % of it, plus XMA kicks and fallback decodes; #125 12.9 %, vector PCM packing sub_82384348). A stereo mixer patch (blur-nx tools/stereo_mix.py) is not exact: a player option, after the placement result | the placement test (next row); then measure the mixer patch's possible share |
| Hot functions, machine track (step 6: every sampled function, every session) | 2026-12-08: 1,017 copies in the seventh package (1,022 from the two console profiles, 5 kept out after the PC guard: scratch registers only; the fight-only copies not reached on the PC) (switch_hot_bulk.py --min-samples 1 --merge; 507 under 40 instructions and 64 tiny leaves left out by its rules). Before: NONE: app/src/cpu/hot/localized.txt is empty. A console profile exists (logs/rex/rex_profile.log of renut_005, mapped by package 2026-12-08_0938_fourth's ELF) | localize_native.py + switch_hot_bulk.py --merge from that profile and a PC profile; run_pc_verify 0 differences |
| Copies' checks after every merge or base sync (the user's standing rule, 2026-12-14) | 2026-12-14: MISSED on run E's merge (+101 copies): no PC guard, and the base's idea 119 skipped a member's call of itself (run E's boot crash, 17 copies wrong). Now: tools/member_writeback_check.py --guest after every post_codegen.py must report 0 returns; then the PC guard (tools/run_pc_verify.ps1 on a guard-forms PC build) on the new copies before the console | member_writeback_check.py --guest (ours); run_pc_verify.ps1 / build_switch_guard.bat (the base's) |
| Threading keys (step 7 k, ports 400-404) | DONE 2026-12-08, NO GAIN: the eighth package (ports 400, 401, 402 on) gave 21.2 fps over its heavy windows against 22.9 (seventh) and 23.9 (sixth), within the run-to-run spread; no thread stuck, no crash. Kept on (not shown slower). The waits are real dependencies, not slow wakes. Before (16:30): The console's main thread spends 28 % of its gameplay samples waiting in the kernel (fourth package's profile, 15.3 fps window: NtWaitForSingleObjectEx 11 %, NtReleaseSemaphore 7 %, RtlEnterCriticalSection 5.7 %, NtPulseEvent 3 %). The seventh package: 17.3 fps, GPU 27 ms, render thread 19 ms, frame 57.8 ms: the CPU side sets the rate. kernel_handle_lookup_striped cleared on the PC (docs/mua2-near-exact.md) but never turned on; REX_THREADING_HORIZON_WAITS (port 400, Sleeping Dogs' round 22.6 -> 31.4 fps with it) off; kernel_critsec_direct_futex off (the PC census's 4 waits a second, but the console's main thread shows contended critical sections) | one build with port 400 + 401 + 402: PC check run of the gameplay route (0 errors, no thread stuck, same picture), then the console: an in-run A/B where the key allows it, otherwise the previous package as the control |
| Base ports in the Horizon threading file (REX_THREADING_HORIZON_WAITS, the 2026-12-15 audit) | FIXED IN CODE 2026-12-15, NOT BUILT: ports 674 (thread_condition_lock_spin) and 727 (thread_suspend_tokens) were in the base's threading_posix.cpp only; MUA2 compiles threading_posix_horizon_waits.cpp, so it never had them. Both added. New thread_semaphore_spin (0; 200 staged for the A/B): main-thread semaphore F80000E4 waits about 18,500 times a second. Re-check this file on every base sync: a base port to threading_posix.cpp does not reach it | port 674, 727 |
| Thread placement (ultimate-fixes port 109 switch_thread_priorities / switch_thread_cores; four-core mode banjo_system_core_xma) | 2026-12-10 11:50: the audio threads' move to core 3 REVERTED (core 3 4-5 % idle in fights, crackles on every dip); compiles and JQ Workers 3-4 stay on core 3. APPLIED 2026-12-09 (the console showed it: core 3 idle 57 % to about 35 % in fights; its own gain folded into the PGO + LTO result). 2026-12-10, staged: the game's audio threads (@8232AFC0, about 42 % of a core) to core 3 at 0x3A, JQ Workers 3-4 at 0x3A, the compile threads on core 3 below them (sasrt_compile_threads_core = 3) | the console run: heavy-fight fps against 28.8, audio by ear |
| Fusion-attack dips: runtime shader compiles (shader-variant-predictor.md; sasrt_compile_threads_core) | CAUSE FOUND 2026-12-10 10:30, NOT COMPILES: the Main XThread's own work is 33-38 ms a frame in fusions at 1020 MHz (26 ms in fights); every other game thread waits 73-95 % of the hitch frames; GPU 27-31 ms. Broad growth (physics 4.5 -> 7.0 ms a frame on the main thread, the rest +5.6 ms over hundreds of functions). The 09:41 session had 2 compiles, both on core 3, and still dipped to 24-25 fps. Fix: CPU clock (the user's decision); no exact code target of that size. The compile placement below stays (it does no harm). Earlier text: The profiled fusion run (renut_011.log, 06:31 to 06:35, configs/renut.toml) showed banjo_system_core_uam never applied: sasrt_compile_threads_core (default 2) places every compile thread and overrides it unless -2, so the uam thread ran on core 2 (mask 0x4). 18 compiles (avg 1.34 s, all fragment, all prebuild-waited). Profile windows with a compile running: 21.3-28.5 fps (Main XThread 84-96 %, uam 9-44 %); fight windows without one: 30.5-33.0 fps. Main-thread samples (1,076 in six fusion windows against 1,199 in seven fight windows, addr2line on the 2026-12-09_1531_pgo_lto ELF): flat in both, the same leaders (sub_8221BB30 4.6 % against 3.9, sub_8295CAF8 4.3 against 3.0, sub_82979638 2.0 against 1.5); the largest fusion-only one, sub_82717FB8, 1.6 %. No main-thread code target in fusions worth a PGO session. Now: sasrt_compile_threads_core = 3 (compile threads pinned to core 3) and JQ Workers 3-4 at 0x3A above them; the session merged in: 5,439 variants, 0 failed (out/renut_switch_merge8; previous7_* kept). Before: (2026-12-09 16:20). The PGO + LTO run's dips (18.8, 26.0, 28.1 fps profile windows) all hold a uam compile (81, 22, 77 % of core 2) beside a near-full Main XThread (87 % in the 18.8 window): 27 compiles (avg 1.24 s, all "the prebuild waited for", none a draw) of variants no session had recorded. predict_curve.py with the five earlier lists as the sample and this session as the truth: the sample has 290 of 304 stage variants, the prediction adds 1 (95.7 %); --extra --neighbours 30 --states 4 adds nothing more: the predictor cannot see the fusions' shaders. The console keeps each compiled variant (DKSH cache 27 added), so each stutters once per console. Now: banjo_system_core_uam = true (compiles on core 3, 36 % idle in fights; the generic variant draws meanwhile) and the session merged in | the console run with fusions; then sessions that use every fusion once to grow the shipped list |
| Hand natives | DECLINED 2026-12-10 by the gate (condition 5, switch_hot_pcs.py on the fusion profile, 2026-12-09_1531_pgo_lto ELF): the main thread's leaders are already copies and their samples are not a cost a rewrite removes. sub_8221BB30 (3.9 %): load latency in a linked walk (ldr w5,[x5,#12] then cbz; ldr w17,[x20,x7]) and NEON compare/select/fmla math. sub_8295CAF8 (2.7 %, physics): a halfword index loop toggling bytes (ldrb, eor, strb) bound by its loads. Prefetching measured neutral or slower in the base | none unless a later profile shows a removable cost |
| Shader variants (shader-variant-predictor.md) | 2026-12-08: the predictor on the three recorded lists (934 records, 53 of 178 pixel shaders drawn: 3,054 pipelines predicted) with --code-copy 4:6 --res-copies --res-odd-heights, kept --generic (not --shipped-only: the console's records were not checked for generics yet): out/renut_switch_merge3. No version 2 cache: it needs Python 3.14 (compression.zstd), not installed here (a download). Before: the plain merge only (`--generic`): recorded lists, no predictor, no --res-copies, version 1 cache. 54 compiles in one console session (avg 1.18 s each) | the predictor on the recorded lists (--predicted, --shipped-only after checking the console's records are not generics, --code-copy 4:6 --res-copies --res-odd-heights), calibrate with predict_curve.py, then the version 2 cache (--dksh-dict) |
| Shader variants below 720 lines (dynamic resolution, 2026-12-15) | TOOL DONE, NOT BUILT: run E2 compiled 113 variants mid-play (2.2 s each) because 926 bit 31 is set only at scale 1.0. tools/deko3d_variant_cache.py --sub-one-x makes each listed pipeline's sub-720 forms (bit 31 clear, 1401 / 926 0x140 clear): merge 12 counted at 4,947 variants (+596) | compile merge 12 and build, on the user's green light; merge every console list after each run |
| Auto CPU boost (the user's idea, 2026-12-15; a player option, not a base step) | CONSOLE-TESTED, CPU and GPU (CPU 317f1fd8, runs G to I; GPU steps 52363e96, run J 2026-12-16: 614.4 and 768 MHz taken when the GPU was 88 to 106 % of the frame, LSFG 30 x2 at 59 to 60 shown with LSFG's own 5.0 to 5.7 ms; released at HOME and at the exit request; the user: happy with it). In the 0.5.0 release (rebuilt 2026-12-17, build e0c36b5b8d): sdk/src/ui/switch_cpu_boost.cpp and the menu rows; on by default, limit 1785 MHz. For the main-thread bound fights (run F: 36 to 49 ms of main-thread work a frame at 1020 MHz) | a console run: does it step up in the fight, does clkrst take, the minute's summary. Runs G to I: works for main-thread bound fights (run G heavy windows 29.75 fps, run F 26.70). Run I: with LSFG at stock the GPU (460.8 MHz) is the limit, so 2026-12-16 adds GPU steps (614.4, 768), LSFG's GPU time in the sum, the exit lock and a live focus check; WRITTEN, NOT BUILT |
| Media compression (step 8) | not started (Opus decoder not installed: a download) | later |
| PGO + LTO (step 9) | DONE, BIG GAIN (console 2026-12-09 15:51, renut_010.log): heavy windows 28.8 fps against the eighth's 21.2, render thread 10.2 ms against 17.7, GPU 25.0 against 28.2; 1 of 18 heavy windows under 25 fps (was 13 of 16). Must be trained again after any code change. Staged 2026-12-09 15:31 (package 2026-12-09_1531_pgo_lto, NRO 75.6 MB, SHA-256 74820469...): trained on the console 2026-12-09 14:52-15:02 (renut_009.log, 41 heavy windows; banjo_pgo_1.stream 9.6 MB -> 575 .gcda in pgo-inplace/: renut_recomp 147, renut 49, banjo_renut_gpu 45, SDK 330, plume 4), built in app/out/switch_pgouse from the training tree. Before: IN PROGRESS 2026-12-08 22:25 (the user: "Proceed with the LTO and PGO builds"). The largest measured CPU gain in the base (SASRT +9.2 % fps, game thread 29.8 -> 24.6 ms; hand-and-machine-optimising-guide.md); it was wrongly listed last as "only on the user's word", copied from the base prompt without asking. Recording build: app/out/switch_pgogen (-DBANJO_PGO=generate -DBANJO_SWITCH_LTO=ON, in place, profile folder pgo-inplace/), package 2026-12-08_2225_pgo_training, NRO SHA-256 3c09b245...; tree at 165087b6 | the console's pgo/ streams -> tools/pgo_merge.py <streams> pgo-inplace -> -DBANJO_PGO=use -DBANJO_SWITCH_LTO=ON build from the same tree; train again after any code change (hand natives) |

## Console GPU time by pass (renut_005.log, 2026-12-08, handheld, GPU 460.8 MHz)

The game draws its 3D scene at 1040x624 (its own size, as on the Xbox 360) and the HUD at 1280x720. In the first
level's heavy windows (Renut's GPU profile, 10 s each):

| Pass | 26.7 ms window | 36.6 ms window |
|---|---|---|
| scene 1040x624 colour+depth | 15.6 ms (123 draws) | 22.6 ms (746 draws) |
| HUD and full-screen 1280x720 | 2.1 ms | 3.3 ms |
| resolves + depth resolves | 3.2 ms | 3.4 ms |
| 1024x1024 colour (4 draws) | 2.0 ms | 2.1 ms |
| shadow depth 1024x512 / 1024x1024 | 1.9 ms | 3.4 ms |
| 320x180 + 160x90 colour (bloom chain) | 1.1 ms | 1.1 ms |
| present and overlays | 0.5 ms | 0.5 ms |

So the scene pass is about 60 % of GPU time and grows with the draw count (crowds of enemies); the fixed passes
(resolves, the 1024x1024 pass, bloom, present) are about 8 ms. Next: what the four 1024x1024 colour draws are, the
resolves' sizes, and a scene render scale (not exact: a player option, off by default) as the first GPU lever.

## Frame rate: what sets 30, and a 60 fps mode (investigation, 2026-12-08)

- The game's own vsync setting: Alchemy's igVSyncAttr apply, guest sub_8286EBB8, sets D3D render state 94
  (PresentInterval) from the attribute's mode (+16): 0 immediate, 1 one refresh (60), 2 two refreshes (30). MUA2's
  CreateDevice asks for interval 2 ("the game's presentation interval 00000002" in every log).
- Renut does not pace by that interval: the D3D functions that read it (SynchronizeToPresentationInterval 829C6668,
  InitializeApiState 829CDDD0, the getter 829BDBF8) are all Renut's, and frame_cap is "Off" in the player's toml. Yet
  the PC plays at 30.00 fps with frame times spread 28 to 37 ms ("frame pacing's bins") and menus run at 60 on the
  console: the game times its own frames in gameplay.
- Its sleeps: the kernel's KeDelayExecutionThread through xapi SleepEx 829B30F8 and Sleep 829AD428 (16 callers, all
  with constant times of 0 to 10 ms but one), and Alchemy's sleep-in-seconds 822CD230 (a platform object's +76;
  callers 825356F0, 8252A4A0 and 82902EE8 sleep a constant in loading loops; 825304F8 and 8293FB68 not read yet).
  The frame limiter itself is not found yet.
- Next: find the limiter (the main thread's time between frames: its timed waits and sleeps, on the PC), then a PC
  test with it set to 60, watching the game's speed (does a run across the first level take the same time, do
  animations and the intro cutscene keep their speed). A 60 fps mode is only worth it if the game's simulation
  follows the frame time (Alchemy's _timeStep); a fixed step per frame would run the game at double speed. Even if
  it works, the console needs about 4x today's gameplay speed for 60 (16.7 ms a frame against 30 to 36 ms of GPU
  now), so it would be a PC option, or docked at reduced resolution, after the performance work.

## Renut's D3D hooks at XDK 2.0.8276

- **Map**: tools/mua2_hook_map.py (state getters / setters by MUA2's tables 0x82B3CE50 and 0x82B3D310, the rest by
  TFU-nx-ult's hook lines, d3d_align pairs and opcode shapes) plus the hand file tools/renut_hook_map_mua2_hand.txt
  (37 decisions, each with its evidence), written to tools/renut_hook_map_mua2.txt. tools/renut_hook_remap_mua2.py
  (dry run, 2026-12-07 23:00): **310 hooked**, 15 hook lines unhooked (functions not linked or folded in this
  executable: hand file), no address twice. Applied after the first PC build (no source edits while it compiles).
- **Reachability sweep** (tools/mua2_d3d_sweep.py over out/renut_map/cg.pkl): of the D3D functions the game calls
  that were not hooked, three reached ring writes:
  - 829C9780 **BeginTiling** and 829C9AF0 **EndTiling** (game callers 8226C2F8, 8226C610): the base's two raw hooks
    `BANJO_RENUT_HOOK_RAW(sub_X) {` that the map's pattern missed; same argument registers as TFU's 822F36E0 /
    822F3B78 (count r5 stored at TileCount 0x31D4, flags r4, rects r6, colour r7, f1, r9, r10). Now in the map.
  - 829C3B20 **InsertFence** (TFU 822D9CE8, aligned 1.00): stores FenceTag into 0x2AB0 and calls KickOff, which is
    hooked; no hook needed (neither the base nor TFU hooks it).
  - 829C1950 / 829C19A0 **SetVertexShaderConstantI / SetPixelShaderConstantI** (quiet, but the game calls them from
    82273878): they write the device words Renut's hook bodies write (0x27A0 / 0x27E0 + 4 * start); hooked now (the
    base left them unhooked only for a weak Katamari signature).
  - 829C16E0 / 829C17B8 (the float constant fast paths, (start + 120) * 16 and (start + 376) * 16): they write the
    device's constant shadow, which Renut reads at draw time; no hook.
  - The other 29 quiet entries: the allocator pair's internals (829BB0C0-829BB4D8, called from 829BADD8 / 829BAE70 /
    829BAF30), helpers called by XG code (829DA810-829DFFF8), small getters; none writes the ring. To check again at the
    first Renut run against the picture.
- **Controller**: the game's input poll is sub_822339F0, which calls the XInputGetState wrapper sub_829AD238
  (XamInputGetState) twice. The base's late-input delay (banjo_late_input) works at the SDK's import, so it needs no
  game address.
- **Device layout**: docs/mua2-device-layout.md (device 0x5E00 bytes; zones from votes and by hand; not applied yet).

## Calling-convention censuses (step 2, 2026-12-07 22:40)

- `tools/cc_entry_census.py` (1 min): 29,207 pointer-reached functions; three read v0 on entry by
  reg_liveness's count: 823EF2C0, 8295CAF8, 8295BF68. In each, the first instruction that touches v0 writes it
  whole (`lvx128 v0,...`), so the reads are a path around a load (a loop carrying v0), not an argument. Decision: no
  change to reg_liveness; if one of the three ever gets a localized copy, its v0 stays in ctx. 86 call sites read a
  volatile vector register right after a direct call (v1-v13 mostly: return values and the vector argument registers).
- `tools/cc_exit_census.py` (44 s): 34,412 indirect call sites, 185 (in 74 functions) with an EXIT_DEAD register
  read after the call, all r0. The r0 readers in those 74 functions: the debug trap `twi 31,r0,22` (98; ppc_trap only
  logs, as Katamari's 6 sites), `mtctr r0` (22, every one a switch dispatch right after `lwzx r0,...`, which writes
  r0 first) and `lvx128 vX,r0,rY` (3, r0 there is the constant 0). So only the traps read r0 after a call. Decision: EXIT_DEAD unchanged.

## Decisions

- The base's internal project name "renut" is kept (generated/renut_*.h, targets, out/renut_image.bin); the NRO,
  SD folder and tomls are mua2-nx / mua2.toml.
- Port-local build scripts for this PC (`tools/*_local.*`), taken from the sibling port mua-nx (same PC): VS 2022
  Build Tools, LLVM 20.1.8, Python 3.13, devkitPro at C:\devkitPro, uam built with MSYS2 MinGW, the Vulkan SDK's
  spirv-cross. The Ryujinx scripts point at the EmuDeck portable Ryujinx and C:\ryu-data\mua2.

## Codegen options
