#!/usr/bin/env python3
"""mua2-nx (2026-12-08): rewrites Renut's Direct3D device offsets from Beautiful Katamari's layout (XDK 2.0.5632, the
base's) to Marvel: Ultimate Alliance 2's (XDK 2.0.8276) in two composed steps: TFU-nx-ult's zones (Katamari -> XDK
2.0.6534, its tools/tfu_device_offsets.py), then this game's (TFU -> MUA2, docs/mua2-device-layout.md). The result
equals the layout of Nuts & Bolts' XDK 2.0.7978 (renut-nx, read only) for every named constant both trees have
(IndexBuffer ... SideBuffer +16 / +24, VertexDeclaration +12, BehaviorFlags 0x5DAC, the allocation 0x5E00), the
check that settled it.

Every integer literal in code (not in comments or strings) of app/src/renut_engine that falls in 0x2AC0..0x5700 is
moved. Lines already moved carry `mua2-nx: offset` and are skipped. Literals in the bands still open are moved by the
nearest zone and listed in the report under OPEN for a hand check.

  python -I tools/mua2_device_offsets_apply.py [--dry-run]
"""
import argparse
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'app', 'src', 'renut_engine')
NUM = re.compile(r'(?<![0-9A-Za-z_.])(0x[0-9A-Fa-f]+|\d+)((?:u|U)?)(?![0-9A-Za-z_.])')
STR = re.compile(r'"(?:\\.|[^"\\])*"')

TFU_ZONES = [  # Katamari offset range (inclusive) -> delta (TFU-nx-ult)
    (10944, 13180, 8),
    (13181, 13460, 16),
    (13461, 21600, 24),
    (21601, 22255, 28),
    (22256, 22271, 36),
]
MUA2_ZONES = [  # TFU offset range (inclusive) -> delta, open flag (docs/mua2-device-layout.md)
    (0x2AC0, 0x2AFB, 0, True),     # no vote between the flags (0x2ABF, +0) and 0x2AFC (+4)
    (0x2AFC, 0x2E2F, 4, False),    # to VertexDeclaration (TFU 0x2E2C -> 0x2E30)
    (0x2E30, 0x338F, 8, False),    # from XenonGpu_Initialize's qword (N&B 0x2E38)    # to TilingExtent's third word (MUA2 0x338C)
    (0x3390, 0x33AF, 0, False),    # BeginTiling's clear colour / Z / stencil: N&B's 0x3390 / 0x33A0 / 0x33A4
    (0x33B0, 0x5423, 0, False),
    (0x5424, 0x546F, 4, False),    # 0x5458 - 0x546F not voted: taken with the +4 before it
    (0x5470, 0x5480, 8, False),
    (0x5481, 0x54A3, 8, True),     # the gap where the device grew (one function says -4 at 0x5490 - 0x549C)
    (0x54A4, 0x571F, 0x690, False),
]
EXPLICIT = {0x5700: 0x5E00}  # the device allocation: CreateDevice 829BBFB8 `li r3,24064`
KEEP = {
    0x2B00,   # Renut's own split of the Device struct (public part), not a guest field
    11776,    # a 64-byte chunk boundary of the replay delta compare
    0x3C00, 0x3FFF, 0x4000, 12000, 15000, 16000, 16383, 16384, 20000,  # masks, sizes and timings
}


def mua2_offset(v):
    if v in EXPLICIT:
        return EXPLICIT[v], False
    t = None
    for lo, hi, d in TFU_ZONES:
        if lo <= v <= hi:
            t = v + d
            break
    if t is None:
        return None, False
    for lo, hi, d, open_ in MUA2_ZONES:
        if lo <= t <= hi:
            return t + d, open_
    return t, True


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--dry-run', action='store_true')
    a = ap.parse_args()
    report, opens = [], []
    for root, _, files in os.walk(SRC):
        for f in sorted(files):
            if not f.endswith(('.cpp', '.h')):
                continue
            path = os.path.join(root, f)
            raw = open(path, encoding='utf-8', errors='surrogateescape', newline='').read()
            nl = '\r\n' if '\r\n' in raw else '\n'
            lines = raw.split(nl)
            changed = False
            in_block = False
            for i, line in enumerate(lines):
                if 'mua2-nx: offset' in line:
                    continue
                code = line
                if in_block:
                    end = code.find('*/')
                    if end < 0:
                        continue
                    in_block = False
                    code = ' ' * (end + 2) + code[end + 2:]
                start = code.find('/*')
                while start >= 0:
                    end = code.find('*/', start + 2)
                    if end < 0:
                        code = code[:start]
                        in_block = True
                        break
                    code = code[:start] + ' ' * (end + 2 - start) + code[end + 2:]
                    start = code.find('/*')
                cut = code.find('//')
                if cut >= 0:
                    code = code[:cut]
                code = STR.sub(lambda m: ' ' * len(m.group(0)), code)
                what, pieces, last = [], [], 0
                for m in NUM.finditer(code):
                    s = m.group(1)
                    hexa = s.lower().startswith('0x')
                    v = int(s, 16) if hexa else int(s)
                    if v in KEEP:
                        continue
                    if not (0x2AC0 <= v <= 0x5700):
                        continue
                    t, open_ = mua2_offset(v)
                    if t is None or t == v:
                        if open_:
                            opens.append(f'{os.path.relpath(path, SRC)}:{i + 1}: {s} (unchanged)')
                        continue
                    new = ('0x%X' % t) if hexa else str(t)
                    pieces.append(line[last:m.start(1)] + new)
                    last = m.end(1)
                    what.append(f'{s}->{new}')
                    if open_:
                        opens.append(f'{os.path.relpath(path, SRC)}:{i + 1}: {s}->{new}')
                if what:
                    pieces.append(line[last:])
                    new_line = ''.join(pieces)
                    note = 'mua2-nx: offset ' + ', '.join(what)
                    new_line += ('  // ' + note) if '//' not in line else ' (' + note + ')'
                    lines[i] = new_line
                    changed = True
                    report.append(f'{os.path.relpath(path, SRC)}:{i + 1}: {", ".join(what)}')
            if changed and not a.dry_run:
                open(path, 'w', encoding='utf-8', errors='surrogateescape', newline='').write(nl.join(lines))
    out = os.path.join(ROOT, 'out', 'renut_map', 'mua2_offsets_report.txt')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    open(out, 'w').write('\n'.join(report) + '\n\nOPEN\n' + '\n'.join(opens) + '\n')
    print(f'{len(report)} lines {"would change" if a.dry_run else "changed"}, {len(opens)} in open bands; report {out}')


if __name__ == '__main__':
    main()
