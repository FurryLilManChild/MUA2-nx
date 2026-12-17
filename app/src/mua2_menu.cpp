// mua2-nx (2026-12-08, the user: "could you add a port menu with an option for a FPS counter? if tracking against a
// target, I believe the target of the original game is 30FPS"): MUA2's own row on the game menu's Settings tab
// (game_menu.h, SetGameMenuRows; the menu itself is blur-nx's: A+B+X+Y+L+R opens it, + closes it).
//
// "FPS counter": banjo_show_fps (profiler/profiler.cpp), live. The counter (renut_engine/Fps.h) shows the game's frames
// a second against the target (Mua2FpsTarget: the frame cap when one is set, else the game's own presentation
// interval, MUA2's 30 in play), coloured by it, with the frame time in ms. Off by default.
#include <string>
#include <vector>

#include <rex/cvar.h>

#include "game_menu.h"
#include "game_menu_text.h"

namespace {

void Mua2MenuRows(std::vector<blur::GameMenuDialog::Setting>& rows, int /*language_row*/, const std::string& /*file*/) {
  // mua2-nx (2026-12-15, the user: "clean up the port menu and get rid of things we don't utilize"): no rows for the
  // right stick as an accelerator (a racing game's), the brightness (a too-bright game's) or MSAA (GPU time MUA2's
  // busiest fights do not have). Their keys still work in the file.
  for (size_t i = rows.size(); i-- > 0;) {
    const std::string& k = rows[i].key;
    if (k == "input_right_stick_throttle" || k == "ssasr_brightness" || k == "msaa_level" ||
        k == "msaa_level_handheld" || k == "msaa_level_docked")
      rows.erase(rows.begin() + long(i));
  }
  // The frame rate cap: 30 or Off only. MUA2 holds itself at 30 in play, so 35 to 55 changed only the menus, and "Game"
  // was the same as 30 here. Off is the default (the player's file) and what frame generation (LSFG) needs.
  for (auto& r : rows)
    if (r.key == "frame_cap") {
      r.choices = {{"30 fps", "30", "\"30\""}, {blur::GameMenuText(blur::C_OFF), "Off", "\"Off\""}};
      r.default_choice = 1;
      r.help = "30 fps: the game's own rate, held by the port. Off: the game paces itself (30 in play, 60 in menus); "
               "frame generation (LSFG) needs Off.";
    }
  if (!rex::cvar::GetFlagInfo("banjo_show_fps"))
    return;
  blur::GameMenuDialog::Setting s;
  s.label = "FPS counter";
  s.key = "banjo_show_fps";
  s.help = "Shows the game's frames a second in the top-left corner, against the target (30 in play, the game's own "
           "rate; the frame rate cap's when one is set): green at the target, yellow a little under it, red well "
           "under it; with the frame time in ms.";
  s.choices = {{blur::GameMenuText(blur::C_OFF), "false", "false"}, {blur::GameMenuText(blur::C_ON), "true", "true"}};
  s.default_choice = 0;
  s.always_in_file = true;
  // Under the frame rate row (the language row's next), else first.
  size_t at = 0;
  for (size_t i = 0; i < rows.size(); ++i)
    if (rows[i].key == "frame_cap") {
      at = i + 1;
      break;
    }
  rows.insert(rows.begin() + long(at), std::move(s));
  // mua2-nx (2026-12-14, the user: graphics options as XMOW-nx's port menu has): the sun shadows' size
  // (renut_engine/gpu/render/graphics_options.cpp, mua2_shadow_quality), applied from the next frame.
  if (rex::cvar::GetFlagInfo("mua2_shadow_quality")) {
    blur::GameMenuDialog::Setting sh;
    sh.label = "Shadows";
    sh.key = "mua2_shadow_quality";
    sh.help = "Console: the sun's shadows at the Xbox 360's size. Low: at two thirds of it, with softer edges and "
              "less than half the pixels for the GPU to draw (helps the busiest fights hold 30 fps).";
    sh.choices = {{"Console", "Console", "\"Console\""}, {"Low", "Low", "\"Low\""}};  // label, value, file form
    sh.default_choice = 0;
    sh.always_in_file = true;
    rows.insert(rows.begin() + long(at) + 1, std::move(sh));
  }
  // mua2-nx (2026-12-15, the user's auto CPU boost: switch_cpu_boost.cpp, mua2_keys.cpp's keys), live.
  size_t next = at + 1 + (rex::cvar::GetFlagInfo("mua2_shadow_quality") ? 1 : 0);
  if (rex::cvar::GetFlagInfo("mua2_cpu_boost")) {
    blur::GameMenuDialog::Setting b;
    b.label = "Auto CPU boost";
    b.key = "mua2_cpu_boost";
    b.help = "Raises the Switch's CPU clock in busy scenes that drop under the frame rate, up to the limit below, and "
             "brings it back to normal when they pass. Uses more battery while boosted. Off: the CPU stays at its "
             "normal clock.";
    b.choices = {{blur::GameMenuText(blur::C_OFF), "false", "false"}, {blur::GameMenuText(blur::C_ON), "true", "true"}};
    b.default_choice = 1;
    b.always_in_file = true;
    rows.insert(rows.begin() + long(next++), std::move(b));
  }
  if (rex::cvar::GetFlagInfo("mua2_cpu_boost_max_mhz")) {
    blur::GameMenuDialog::Setting m;
    m.label = "CPU boost limit";
    m.key = "mua2_cpu_boost_max_mhz";
    m.help = "The highest CPU clock the auto boost may use (the normal clock is 1020 MHz). 1785 MHz is the system's "
             "own boost clock; lower limits use less battery but help busy scenes less.";
    m.choices = {{"1224 MHz", "1224", "1224"}, {"1428 MHz", "1428", "1428"}, {"1581 MHz", "1581", "1581"},
                 {"1785 MHz", "1785", "1785"}};
    m.default_choice = 3;
    m.always_in_file = true;
    rows.insert(rows.begin() + long(next++), std::move(m));
  }
  // mua2-nx (2026-12-16): the boost's GPU steps (mua2_keys.cpp), live.
  if (rex::cvar::GetFlagInfo("mua2_gpu_boost_max_mhz")) {
    blur::GameMenuDialog::Setting g;
    g.label = "Auto GPU boost";
    g.key = "mua2_gpu_boost_max_mhz";
    g.help = "Raises the Switch's GPU clock in busy scenes where the GPU is what holds the frame rate back (this matters "
             "most with frame generation on), up to the clock chosen here, and brings it back to normal (460.8 MHz) "
             "when they pass. 768 MHz is the docked clock. Uses more battery while boosted.";
    g.choices = {{blur::GameMenuText(blur::C_OFF), "0", "0"}, {"Up to 614 MHz", "614", "614"},
                 {"Up to 768 MHz", "768", "768"}};
    g.default_choice = 2;
    g.always_in_file = true;
    rows.insert(rows.begin() + long(next), std::move(g));
  }
}

}  // namespace

void Mua2RegisterMenuRows() { blur::SetGameMenuRows(&Mua2MenuRows); }
