mua2-nx: Marvel: Ultimate Alliance 2 (Xbox 360, title 4156082F) on the Nintendo Switch
======================================================================================

A ReXGlue static recompilation, built from the renut-ultimate base (Beautiful Katamari's port, itself from
banjo-nx, Banjo-Kazooie: Nuts & Bolts' port): its SDK fork, its post-codegen CPU passes and reNut's Direct3D-level
renderer on plume's deko3d back end (no NVK, no PM4 ring, no EDRAM model). Your own game files are needed; nothing of
the game is in this package except the recompiled code.

Credits: reNut's renderer by masterspike52 (its author permits its reuse in these ports), banjo-nx, sa2-nx (input,
CPU items), NetherSX2_nx by NaGaa95 (the four-core layout, MIT), battd_nx (the GPU arena), bejeweled3-nx and the zuma
ports (the hot-function method), TFU-nx (the Direct3D map this port's was paired from), renut-ultimate (the base).
GPL-3.0 where the sources are.

STATUS: an untested first Switch build. The PC build of the same code reaches gameplay; this NRO has not been run on
a console. See PACKAGE_NOTES.txt for what to test and what to send back.

SD card layout
--------------
sdmc:/switch/mua2-nx/mua2-nx.nro      the program
sdmc:/switch/mua2-nx/mua2.toml        settings, the only toml the NRO reads (see "The tomls")
sdmc:/switch/mua2-nx/game_root/       the disc's files: default.xex, data/, movies/, packages/ and the rest
                                      (extract your ISO; the ISO itself is not read; 6.6 GB)
sdmc:/switch/mua2-nx/deko3d_shaders.bin   the prebuilt shader cache, when the package has one

Launch through title takeover (hold R while opening a game), not the Album applet: the game needs the full memory.

The tomls
---------
The NRO reads one file: mua2.toml next to it. A toml under any other name does nothing and gives no log, so to use
one of these, copy it over mua2.toml.

In configs/:
renut.toml        logs, profiler and diagnostics on: Renut on deko3d, 720 lines handheld and 1080 docked, every
                  exact enhancement on, the items measured slower on the console in banjo-nx off.
renut_play.toml   the same with the render-thread diagnostics off and the profiler's call counter off
                  (switch_perf_count_calls = false). The package's mua2.toml is this one.
renut_ab.toml     the same with an in-run A/B list, 30 s halves, target 1 as the do-nothing control. Stand still in
                  one place for 10+ minutes; the log's "[renut A/B]" lines give each target.

A console profile ("turning on a console profile")
--------------------------------------------------
Copy configs/renut.toml over mua2.toml: it turns the CPU sampler and the GPU marks on. Play the scene to measure for
5 minutes or more, then send sdmc:/switch/mua2-nx/logs/ (rex_profile.log and the rest). The ELF in the package
(mua2-nx.elf) maps the profile's offsets to functions.

Cores
-----
The port runs on the three cores a homebrew launch gets. Four cores are optional and off (banjo_forwarder_program_id
in mua2.toml, NetherSX2_nx's layout).
