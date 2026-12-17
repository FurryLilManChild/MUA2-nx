# Marvel: Ultimate Alliance 2 for Nintendo Switch (mua2-nx) 0.5.0

A homebrew port of the Xbox 360 game Marvel: Ultimate Alliance 2 to the Nintendo Switch, made with ReXGlue static
recompilation and the Renut renderer on deko3d (the renut_nx_ultimate_base). It holds 30 fps in menus and fights:
at stock clocks in most places, and with the auto CPU boost (on by default) in the busiest fights.

No game files are included. You need your own copy of the Xbox 360 disc. The web installer makes the whole Switch
package from it on your own computer, in your browser, including the game's shaders.

## What you need

- A Switch that runs custom firmware (Atmosphere).
- Your own Xbox 360 disc of Marvel: Ultimate Alliance 2, as an `.iso` or the folder it was extracted to (with
  `default.xex`, `packages/`, `sounds/` and `movies/`).
- Optional: the game's downloadable content (Juggernaut, More Awesome Characters) as the Xbox 360 packages you own.
- About 7 GB free on the SD card.
- A desktop browser for the installer (Chrome or Edge recommended).

## Install

1. Open the installer page (https://furrylilmanchild.github.io/mua2-nx-installer/) and choose your disc image or
   game folder, and your DLC packages if you have them.
2. Let it check your copy and build the package. It makes the shaders from your files, then writes a zip.
3. Unzip it to the root of your SD card. You get `switch/mua2-nx/` with `mua2-nx.nro`, the shader files and
   `game_root/` (the game's files).
4. Recommended: make a home-menu forwarder for `switch/mua2-nx/mua2-nx.nro` with Sphaira and start the game from it.
   The first start writes the forwarder's four-core setting; from the second start on, the game runs on four CPU
   cores, which it needs in busy fights.
5. Or start it from the Homebrew Menu through title takeover (hold R while opening any installed game, then choose
   mua2-nx). Starting it from the Album gives the game too little memory.

At every start the game prepares its shaders ("Preparing shaders: N of M", a few seconds). The settings file is
`switch/mua2-nx/mua2.toml`.

The game writes logs to `switch/mua2-nx/logs/` (one file per start, 1 to 2 MB each). Please include that folder when
you report a problem. You can delete it any time. To turn logging off, set `log_level = "off"` and
`log_file_writer = false` in `mua2.toml`.

## The port menu

Press (+) and (-) together in game to open it (or A+B+X+Y+L+R); (+) closes it. Changes apply at once.

- **Frame rate cap** (30 fps or Off; Off by default) and **FPS counter** (off by default; shows the game's frames a second against its 30).
- **Shadows**: Console (the Xbox 360's sun shadows, the default) or Low (two thirds of the size, softer edges, less
  GPU work in the busiest fights).
- **Auto CPU boost** (on by default) and **CPU boost limit** (1785 MHz by default): in busy scenes that drop under
  30 fps the CPU clock is raised step by step (from its normal 1020 MHz, up to the limit), and brought back to normal
  when the scene passes. It uses more battery while boosted. 1785 MHz is the clock the Switch itself uses when it
  boosts its CPU. Turn it off to keep the stock clock at all times.
- **Auto GPU boost** (up to 768 MHz by default; Off, up to 614 MHz or up to 768 MHz): the same for the GPU, in busy
  scenes where the GPU is what holds the frame rate back (it matters most with frame generation on). The normal
  handheld clock is 460.8 MHz; 768 MHz is the docked clock. It uses more battery while boosted.
- **Frame generation (LSFG)** (off by default; 30 x2, 25 x2 or 20 x2) and **LSFG quality** (Performance or Quality):
  one generated frame between every two real ones, so 60, 50 or 40 frames on screen. It needs the frame rate cap
  Off, and the LSFG shader cache made from your own copy of Lossless Scaling's `Lossless.dll`, in
  `sdmc:/config/lsfg/Cache/Deko3D/` (the shared folder other Switch ports and emulators with LSFG use). This package
  does not include it. With the auto GPU boost on, 30 x2 shows close to 60 in busy fights.
- Edge smoothing, button layout and remapping, Joy-Con sideways play, the menu's colour, font and background.

## Known issues

- Leaving to the main menu from a game in progress crashes the game. Quit from the Home menu instead and start it
  again.
- With the auto CPU boost off, the busiest fights (many enemies, fusions) can drop to the low 20s fps.
- If the game crashes while boosted, the CPU or GPU can stay at the boosted clock until the next game starts or the
  console restarts (they never go above 1785 MHz and 768 MHz, clocks the Switch itself uses).
- The sound can now and then crackle or turn choppy during busy action. It was seen once and has not come back;
  if it happens to you, please send the `logs` folder and say roughly when it started.
- A shader the recorded play never met is compiled the first time it appears: a short stutter, once.
- Only a small part of the game has been played on this port so far: please report problems further in.

## Credits and licences

The recompiler (ReXGlue), the SDK and the Switch layer, the Renut renderer (reNut by masterspike52, through banjo-nx,
sa2-nx and the renut_nx_ultimate_base), the shader translator (XenosRecomp by hedge-dev), plume, uam and deko3d
(devkitPro), and the web installer (renut_nx_ultimate_installer). `LICENSES.txt` in the package lists every part and
its licence; the source is at https://github.com/FurryLilManChild/MUA2-nx.

Marvel: Ultimate Alliance 2 is a trademark of Marvel and Activision. This project is not affiliated with or endorsed
by Marvel, Activision, Microsoft or Nintendo. Running homebrew requires custom firmware, which violates Nintendo's
terms of service.
