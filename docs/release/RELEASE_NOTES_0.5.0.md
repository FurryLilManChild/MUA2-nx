# mua2-nx 0.5.0

The first release of Marvel: Ultimate Alliance 2 for the Nintendo Switch. It is 0.5.0 because only a small part of
the game has been played on this port so far.

## Highlights

- The whole game, recompiled to native Switch code (ReXGlue), drawn with the Renut renderer on deko3d.
- 30 fps in menus and fights: at stock clocks in most places, with four-core mode from a Sphaira forwarder.
- Auto CPU and GPU boost (on by default): in a busy scene that drops under 30 fps, the clock that holds it back is
  raised step by step (CPU up to 1785 MHz, GPU up to 768 MHz, the Switch's own clocks), and back to normal when the
  scene passes, when you press HOME and when the game closes. Limits in the port menu.
- Frame generation (LSFG, off by default): 30 x2, 25 x2 or 20 x2, with the shared LSFG cache made from your own
  Lossless.dll (not included). With the GPU boost, 30 x2 shows close to 60 in busy fights.
- A web installer that makes the package from your own disc, game shaders included: the release carries no game
  data. The game's DLC packages are taken too, if you have them.
- Shaders compiled ahead: the installer compiles every shader variant recorded in console play (over 5,500), so the
  game starts without compile stutters in the places tested.
- Port menu ((+) and (-) together): frame rate cap, FPS counter, shadow size, auto CPU and GPU boost, frame
  generation, edge smoothing, button layout and remapping, Joy-Con sideways play, menu look.
- Louder sound: the whole mix is 6 dB up, with a soft limit so the loudest moments do not clip.

## Known issues

- Leaving to the main menu from a game in progress crashes the game: quit from the Home menu instead.
- With the auto CPU boost off, the busiest fights can drop to the low 20s fps.
- If the game crashes while boosted, the CPU or GPU can stay at the boosted clock until the next game starts or the
  console restarts.
- The sound can now and then crackle or turn choppy during busy action (seen once, not reproduced since). Logs
  are on in this release: please send the `logs` folder with any report.
- A shader no recorded play met still compiles the first time it appears (a short stutter, once).

See README.md for the install steps.
