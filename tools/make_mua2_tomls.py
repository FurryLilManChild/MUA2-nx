#!/usr/bin/env python3
"""mua2-nx (2026-12-08): the shipped tomls (dist/switch/mua2-nx/renut.toml, renut_play.toml, renut_ab.toml) made from
the base's katamari-nx ones (renut-ultimate base, dist/switch/katamari-nx/, read only):

  - the SD folder sdmc:/switch/katamari-nx becomes sdmc:/switch/mua2-nx, katamari.toml becomes mua2.toml;
  - Katamari's title-update / DLC paragraph and katamari_dlc_unlock_packs go (MUA2 is a disc game with no update here);
  - the katamari_hand_* lines are set false: those hand natives name Beautiful Katamari's functions, and MUA2 has no
    localized copies yet (app/src/cpu/hot/*.txt are empty), so nothing calls them; false says so plainly;
  - switch_perf_count_calls = false in renut_play.toml (the player's toml: the profiler's call counter costs time).

  python -I tools/make_mua2_tomls.py [--base <base dist/switch/katamari-nx>]
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASE = 'C:/renut-ultimate/base/dist/switch/katamari-nx'
OUT = os.path.join(ROOT, 'dist', 'switch', 'mua2-nx')

HEADER = ('# mua2-nx (Marvel: Ultimate Alliance 2 on the Switch, Renut\'s renderer on deko3d): {what}\n'
          '# Made by tools/make_mua2_tomls.py from the renut-ultimate base\'s katamari-nx tomls (2026-12-08). Copy over\n'
          '# mua2.toml next to the NRO, the only toml it reads. Credits: reNut\'s renderer (masterspike52, reuse\n'
          '# permitted), banjo-nx, sa2-nx, NetherSX2_nx (four-core layout), battd_nx (the GPU arena), bejeweled3-nx and the\n'
          '# zuma ports (hot functions), renut-ultimate (the base).\n')


def convert(text, name):
    lines = text.split('\n')
    first = lines[0]
    what = first.split('): ', 1)[1] if '): ' in first else 'settings'
    # drop the old four-line header (up to the first line that does not start a credit continuation)
    i = 0
    while i < len(lines) and lines[i].startswith('#') and ('katamari' in lines[i].lower() or 'Credits' in lines[i]
                                                          or lines[i].startswith('# ports') or i < 5 and
                                                          not lines[i].startswith('# banjo-nx test')):
        i += 1
    body = '\n'.join(lines[i:])
    # Katamari's title update / DLC paragraph (comment lines from "# Title update" to the guard note)
    body = re.sub(r'# Title update 3 .*?renut_guard\.toml[^\n]*\n', '', body, flags=re.S)
    body = re.sub(r'(?m)^katamari_dlc_unlock_packs[^\n]*\n', '', body)
    body = re.sub(r'(?m)^(katamari_hand_[a-z_]+) = true', r'\1 = false', body)
    body = body.replace('sdmc:/switch/katamari-nx', 'sdmc:/switch/mua2-nx').replace('katamari.toml', 'mua2.toml')
    hand_note = ('# katamari_hand_*: hand natives of Beautiful Katamari\'s functions; off (MUA2 has no localized copies '
                 'that call them).\n')
    body = re.sub(r'(?m)^(katamari_hand_matrix_copy = false)', hand_note + r'\1', body, count=1)
    # The start-up shader preparation (S4ep2-XBLA-nx's screen): the package ships the PC run's variants as
    # deko3d_prepare.txt (tools/package_switch.ps1), made ready from deko3d_shaders.bin before the game draws.
    anchor = re.search(r'(?m)^\[input_p1\]', body)
    body = (body[:anchor.start()] +
            '# Shaders made ready before the game ("Preparing shaders: N of M"), from deko3d_shaders.bin.\n'
            's4ep2_prepare_shaders_list = "deko3d_prepare.txt"\n\n'
            '# The porting prompt\'s log-decided keys (step 5), from the Renut PC run out/pc_runs/renut5 (2026-12-08):\n'
            '# sasrt_gpu_skip_inert_draws counted 0 in all 29 ten-second windows, gameplay included (MUA2 makes no draw\n'
            '# that writes nothing): false. ultimate_renut_replay_inherit_same, banjo_renut_tags_check and\n'
            '# banjo_renut_stream_redeem print their lines only on the console\'s paths: the base\'s defaults until a console\n'
            '# log decides them.\n'
            'sasrt_gpu_skip_inert_draws = false\n\n' + body[anchor.start():])
    if name == 'renut_play.toml':
        body = re.sub(r'(?m)^switch_perf_count_calls[^\n]*\n', '', body)
        anchor = re.search(r'(?m)^\[input_p1\]', body)
        add = ('# The player\'s toml: the profiler\'s per-call counter off (it costs game-thread time).\n'
               'switch_perf_count_calls = false\n\n')
        body = body[:anchor.start()] + add + body[anchor.start():]
    out = HEADER.format(what=what) + body
    assert 'katamari-nx' not in body, name
    return out


def main():
    base = sys.argv[sys.argv.index('--base') + 1] if '--base' in sys.argv else BASE
    os.makedirs(OUT, exist_ok=True)
    for name in ('renut.toml', 'renut_play.toml', 'renut_ab.toml'):
        text = open(os.path.join(base, name), encoding='utf-8', newline='').read().replace('\r\n', '\n')
        out = convert(text, name)
        open(os.path.join(OUT, name), 'w', encoding='utf-8', newline='\n').write(out)
        print(name, len(out.split('\n')), 'lines')


if __name__ == '__main__':
    main()
