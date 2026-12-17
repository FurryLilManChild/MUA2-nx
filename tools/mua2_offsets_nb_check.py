#!/usr/bin/env python3
"""mua2-nx (2026-12-08): checks the device offsets tools/mua2_device_offsets_apply.py wrote against Nuts & Bolts'
values, which the base keeps in its own notes: a line `katamari-nx: <N&B>-><Katamari>` records the N&B literal the
base replaced. MUA2's device layout is N&B's (XDK 2.0.7978 and 2.0.8276 agree on every named field), so each literal
the rewrite moved must come back to the N&B value of the same note. Prints every disagreement.

  python -I tools/mua2_offsets_nb_check.py
"""
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, 'app', 'src', 'renut_engine')
KAT = re.compile(r'katamari-nx: ((?:0x[0-9A-Fa-f]+|\d+)->(?:0x[0-9A-Fa-f]+|\d+)(?:, (?:0x[0-9A-Fa-f]+|\d+)->(?:0x[0-9A-Fa-f]+|\d+))*)')
OURS = re.compile(r'mua2-nx: offset ((?:0x[0-9A-Fa-f]+|\d+)->(?:0x[0-9A-Fa-f]+|\d+)(?:, (?:0x[0-9A-Fa-f]+|\d+)->(?:0x[0-9A-Fa-f]+|\d+))*)')


def pairs(s):
    return [tuple(int(x, 0) for x in p.split('->')) for p in s.split(', ')]


def main():
    good = bad = unchecked = 0
    for root, _, files in os.walk(SRC):
        for f in sorted(files):
            if not f.endswith(('.cpp', '.h')):
                continue
            path = os.path.join(root, f)
            for i, line in enumerate(open(path, encoding='utf-8', errors='replace'), 1):
                m = OURS.search(line)
                if not m:
                    continue
                k = KAT.search(line)
                nb = {kat: n for n, kat in pairs(k.group(1))} if k else {}
                for kat, new in pairs(m.group(1)):
                    if kat not in nb:
                        unchecked += 1
                        continue
                    if nb[kat] == new:
                        good += 1
                    else:
                        bad += 1
                        print(f'{os.path.relpath(path, SRC)}:{i}: Katamari {kat:#x} -> ours {new:#x}, N&B {nb[kat]:#x}')
    print(f'{good} agree with N&B, {bad} differ, {unchecked} with no N&B note')


if __name__ == '__main__':
    main()
