#!/usr/bin/env python3
"""mua2-nx (2026-12-08): every guest image address literal (0x82000000-0x83FFFFFF) in the code of app/src (not in
comments or strings), with its file and line: the stale Katamari data and function addresses a new game must move
(state tables, globals, import slots, call sites). Writes out/va82_sweep.txt and prints a count per file.

  python -I tools/mua2_va_sweep.py [folder]
"""
import os
import re
import sys
from collections import Counter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NUM = re.compile(r'(?<![0-9A-Za-z_])0x(8[23][0-9A-Fa-f]{6})[uU]?(?![0-9A-Za-z_])')
STR = re.compile(r'"(?:\\.|[^"\\])*"')


def main():
    top = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, 'app', 'src')
    rows, per = [], Counter()
    for dp, _, fs in os.walk(top):
        for f in sorted(fs):
            if not f.endswith(('.cpp', '.h', '.inc')):
                continue
            p = os.path.join(dp, f)
            for i, line in enumerate(open(p, encoding='utf-8', errors='replace'), 1):
                code = STR.sub('""', line.split('//')[0])
                for m in NUM.finditer(code):
                    rows.append(f'{os.path.relpath(p, ROOT)}:{i}: 0x{m.group(1).upper()} | {line.strip()[:160]}')
                    per[os.path.relpath(p, ROOT)] += 1
    out = os.path.join(ROOT, 'out', 'va82_sweep.txt')
    open(out, 'w', encoding='utf-8').write('\n'.join(rows) + '\n')
    for p, n in per.most_common():
        print(f'{n:5} {p}')
    print(f'{len(rows)} literals in {len(per)} files -> {out}')


if __name__ == '__main__':
    main()
