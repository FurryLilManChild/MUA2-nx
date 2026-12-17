#!/usr/bin/env python3
"""mua2-nx (2026-12-07): takes Beautiful Katamari's game layer out of the base's tree (run once, from the repo root).

Same steps as the sibling port mua-nx's commit 4ce385c, checked against this tree:
  - Katamari's keys file, built-in config header and tomls renamed to mua2_* (MUA2_BUILTIN_CONFIG, kMua2BuiltInConfig)
  - its game-state diagnostic and WMV movie hook (Katamari's addresses) no longer built
  - its tomls' generator, dist/switch/katamari-nx, icon, forwarder files, PGO profiles removed
  - its hot lists, hand list, indirect promotions and function / override entries emptied (headers kept)
"""
import os, re, shutil, subprocess, pathlib

R = pathlib.Path(__file__).resolve().parent.parent
os.chdir(R)

def git(*a):
    subprocess.run(["git", *a], check=True)

def sub(path, pairs):
    p = R / path
    s = p.read_text(encoding="utf-8")
    for a, b in pairs:
        if a not in s:
            raise SystemExit(f"{path}: not found: {a[:70]!r}")
        s = s.replace(a, b)
    p.write_text(s, encoding="utf-8", newline="\n")

# 1. renames
for a, b in [("app/katamari_switch.toml", "app/mua2_switch.toml"),
             ("app/katamari_switch_defaults.toml", "app/mua2_switch_defaults.toml"),
             ("app/src/katamari_keys.cpp", "app/src/mua2_keys.cpp"),
             ("app/src/katamari_builtin_config.h.in", "app/src/mua2_builtin_config.h.in")]:
    git("mv", a, b)

# 2. removals
for f in ["tools/make_katamari_tomls.py", "app/src/cpu/katamari_stage_diag.cpp", "app/src/cpu/katamari_wmv_ffmpeg.cpp",
          "tools/switch/icon/katamari_icon.jpg", "tools/forwarder/katamari_forwarder.json",
          "tools/forwarder/katamari_main.npdm", "app/icon/app.ico", "app/icon/app.rc", "app/icon/app.aps"]:
    if (R / f).exists():
        git("rm", "-q", f)
git("rm", "-r", "-q", "dist/switch/katamari-nx")
for d in ["pgo", "pgo-inplace"]:
    for f in sorted((R / d).iterdir()):
        if f.name.endswith(".gcda"):
            git("rm", "-q", str(f.relative_to(R)).replace("\\", "/"))

# 3. builtin config header
s = (R / "app/src/mua2_builtin_config.h.in").read_text(encoding="utf-8")
s = s.replace("KATAMARI_BUILTIN_TEXT", "MUA2_BUILTIN_TEXT").replace("KATAMARI_PLAYER_TEXT", "MUA2_PLAYER_TEXT")
s = s.replace("kKatamariBuiltInConfig", "kMua2BuiltInConfig").replace("kKatamariPlayerConfig", "kMua2PlayerConfig")
(R / "app/src/mua2_builtin_config.h.in").write_text(s, encoding="utf-8", newline="\n")

# 4. CMakeLists
cm = (R / "app/CMakeLists.txt").read_text(encoding="utf-8")
cm = cm.replace('set(RENUT_GAME_NAME "Beautiful Katamari")', 'set(RENUT_GAME_NAME "Marvel: Ultimate Alliance 2")')
cm = cm.replace("    src/katamari_keys.cpp\n",
                "    src/mua2_keys.cpp  # mua2-nx (2026-12-07): the base's katamari_keys.cpp (the unbuilt files' keys, the frame cap)\n")
cm = re.sub(r"    # katamari-nx \(2026-11-01\): diagnostic of the game state's stage fields.*?\n    src/cpu/katamari_stage_diag.cpp\n",
            "", cm, flags=re.S)
cm = re.sub(r"    # renut-ultimate \(2026-11-23\): the movies \(data/movie/\*\.wmv\).*?\n    src/cpu/katamari_wmv_ffmpeg.cpp\n",
            "    # mua2-nx (2026-12-07): Katamari's game-state diagnostic and WMV movie hook (its addresses) are not built;\n"
            "    # this game's movie player gets its own hook once its container is known (docs/mua2-notes.md).\n", cm, flags=re.S)
cm = cm.replace("list(APPEND RENUT_SOURCES icon/app.rc)", "# mua2-nx (2026-12-07): no PC icon yet (Katamari's app.ico taken out)")
cm = cm.replace('"/switch/katamari-nx/katamari-nx.nro"', '"/switch/mua2-nx/mua2-nx.nro"')
cm = cm.replace("KATAMARI_BUILTIN_CONFIG", "MUA2_BUILTIN_CONFIG").replace("KATAMARI_BUILTIN_TEXT", "MUA2_BUILTIN_TEXT")
cm = cm.replace("KATAMARI_PLAYER_TEXT", "MUA2_PLAYER_TEXT")
cm = cm.replace("katamari_switch_defaults.toml", "mua2_switch_defaults.toml").replace("katamari_switch.toml", "mua2_switch.toml")
cm = cm.replace("katamari_builtin_config.h", "mua2_builtin_config.h")
cm = cm.replace("tools/switch/icon/katamari_icon.jpg", "tools/switch/icon/mua2_icon.jpg")
cm = cm.replace('AUTHOR "ChanseyIsTheBest"', 'AUTHOR "FurryLilManChild"')
cm = re.sub(r'VERSION "1\.0\.\d+"', 'VERSION "0.1.0"', cm)
(R / "app/CMakeLists.txt").write_text(cm, encoding="utf-8", newline="\n")
left = [l for l in cm.splitlines() if re.search(r"katamari_(stage|wmv|keys|builtin|switch)|KATAMARI_", l)]
print("CMakeLists katamari build lines left:", left)

# 5. renut_app.h
ra = (R / "app/src/renut_app.h").read_text(encoding="utf-8")
ra = ra.replace("KATAMARI_BUILTIN_CONFIG", "MUA2_BUILTIN_CONFIG").replace("katamari_builtin_config.h", "mua2_builtin_config.h")
ra = ra.replace("kKatamariBuiltInConfig", "kMua2BuiltInConfig").replace("kKatamariPlayerConfig", "kMua2PlayerConfig")
ra = ra.replace("app/katamari_switch_defaults.toml and katamari_switch.toml", "app/mua2_switch_defaults.toml and mua2_switch.toml")
ra = re.sub(r"namespace katamari::stage_diag \{\nvoid Start\(\);[^\n]*\n\}\n",
            "// mua2-nx (2026-12-07): Katamari's game-state diagnostic (katamari::stage_diag) is not built.\n", ra)
ra = re.sub(r"\n[ \t]*katamari::stage_diag::Start\(\);", "", ra)
ra = ra.replace('"katamari.toml"', '"mua2.toml"').replace("sdmc:/switch/katamari-nx/", "sdmc:/switch/mua2-nx/")
(R / "app/src/renut_app.h").write_text(ra, encoding="utf-8", newline="\n")
print("renut_app.h katamari code left:", [l for l in ra.splitlines() if "katamari::" in l or "KATAMARI" in l])

# 6. game menu: the base's MSAA default (off), not Katamari's 4x
gm = (R / "app/src/game_menu.cpp").read_text(encoding="utf-8")
gm2 = re.sub(r"#if defined\(KATAMARI_BUILTIN_CONFIG\)\n  constexpr int kMsaaDefault = 2;\n#else\n  constexpr int kMsaaDefault = 0;\n#endif",
             "  // mua2-nx (2026-12-07): the base's default (off); the game's own sample count is the user's decision.\n"
             "  constexpr int kMsaaDefault = 0;", gm)
if gm2 == gm:
    raise SystemExit("game_menu.cpp: MSAA block not found")
(R / "app/src/game_menu.cpp").write_text(gm2, encoding="utf-8", newline="\n")

# 7. lists emptied (headers kept)
HDR = "# mua2-nx (2026-12-07): Katamari's entries taken out; this game's come from its own profiles.\n"
for f in ["app/src/cpu/hot/localized.txt", "app/src/cpu/hot/localized_bulk.txt", "app/src/cpu/hot/hand.txt"]:
    lines = (R / f).read_text(encoding="utf-8").splitlines(True)
    keep = [l for l in lines if l.startswith("#") or not l.strip()]
    # drop trailing comment blocks that describe Katamari's entries only after the first blank line following the header
    out, seen_entry_area = [], False
    for l in keep:
        out.append(l)
    (R / f).write_text(HDR + "".join(out), encoding="utf-8", newline="\n")
(R / "app/indirect_promotions.txt").write_text("# mua2-nx: indirect call promotions (none until a PC census of this game)\n",
                                             encoding="utf-8", newline="\n")
(R / "app/config/renut_funcs.toml").write_text(
    "# mua2-nx: named functions and function boundaries of Marvel: Ultimate Alliance 2 (docs/mua2-notes.md), each with\n"
    "# its evidence.\n[functions]\n", encoding="utf-8", newline="\n")
(R / "app/config/renut_hooks.toml").write_text("# mua2-nx: mid-asm hooks (none yet).\n", encoding="utf-8", newline="\n")
(R / "app/config/renut_crt.toml").write_text(
    "# mua2-nx: the SDK's native CRT is not used (not included in the codegen; read by tools/post_codegen.py).\n[rexcrt]\n",
    encoding="utf-8", newline="\n")
for f in ["app/config/hot_edges.txt", "app/config/hot_functions.txt", "app/config/locals_optout.txt"]:
    p = R / f
    lines = p.read_text(encoding="utf-8").splitlines(True)
    p.write_text("# mua2-nx (2026-12-07): Katamari's entries taken out.\n" +
                 "".join(l for l in lines if l.startswith("#") or not l.strip()), encoding="utf-8", newline="\n")
for f in ["app/config/lr_write_same_choice.json", "app/config/r1_local_choice.json"]:
    (R / f).write_text("{}\n", encoding="utf-8", newline="\n")
print("done")
