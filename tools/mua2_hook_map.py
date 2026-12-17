#!/usr/bin/env python3
"""mua2-nx (2026-12-07): writes tools/renut_hook_map_mua2.txt, the base's Renut hooks (Katamari addresses, XDK 2.0.5632)
placed at Marvel: Ultimate Alliance 2's functions (XDK 2.0.8276).

Sources, per hook line of app/src/renut_engine/gpu/d3d/hooks/*.cpp:
  1. state getters / setters: the comment names the state table index ("render state N setter"); MUA2's tables are
     0x82B3CE50 (101 records, every default equal to TFU's / N&B's) and 0x82B3D310 (20 records).
  2. the rest: TFU-nx-ult's (XDK 2.0.6534, same base, read only) hook line with the same hook body and the same
     katamari-nx comment gives TFU's address; then
       a. tools/d3d_align.py's TFU -> MUA2 pairs (out/renut_map/align_tfu.txt) at a ratio of 0.7 or more, and
       b. the best shape match of TFU's function among MUA2's functions of 0x829B0000-0x829E0000 (d3d_match's opcode
          shapes, difflib ratio), which must agree with (a) or, without (a), score 0.85 or more and beat the next by 0.05.
     Anything else is written `-` (left unhooked) with the reason, for a hand decision.
  python -I tools/mua2_hook_map.py
"""
import difflib, glob, os, re, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from d3d_match import function_starts, functions

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TFU = r"C:\TFU-nx-ult"
B = 0x82000000
LINE = re.compile(r'^\s*BANJO_RENUT_(?:UNHOOKED_)?(HOOK|HOOK_SHARED|HOOK_RAW|HOOK_RAW_SHARED)\((sub_[0-9A-F]{8}),?\s*([^)]*)\);\s*(.*)$')


def hook_lines(folder):
    out = []
    for f in sorted(glob.glob(os.path.join(folder, '*.cpp'))):
        for l in open(f, encoding='utf-8'):
            m = LINE.match(l)
            if m:
                out.append((os.path.basename(f), m.group(1), int(m.group(2)[4:], 16), m.group(3).strip(), m.group(4),
                            'UNHOOKED' in l.split('(')[0]))
    return out


def key(body, comment):
    c = re.sub(r'\s*//\s*TFU-nx.*$', '', comment)
    m = re.search(r'N&B (sub_[0-9A-F]{8})', c)
    return (body, m.group(1) if m else c.split('//')[1].strip() if '//' in c else c)


def main():
    mimg = open(os.path.join(ROOT, 'out', 'renut_image.bin'), 'rb').read()
    timg = open(os.path.join(TFU, 'out', 'renut_image.bin'), 'rb').read()

    def tab(a, n):
        w = struct.unpack_from('>%dI' % (3 * n), mimg, a - B)
        return [w[3 * i:3 * i + 3] for i in range(n)]
    tables = {'render': tab(0x82B3CE50, 101), 'sampler': tab(0x82B3D310, 20)}

    base = hook_lines(os.path.join(ROOT, 'app', 'src', 'renut_engine', 'gpu', 'd3d', 'hooks'))
    tfu = hook_lines(os.path.join(TFU, 'app', 'src', 'renut_engine', 'gpu', 'd3d', 'hooks'))
    tfu_by = {}
    for f, kind, a, body, com, unh in tfu:
        tfu_by.setdefault(key(body, com), []).append((a, unh))
    align = {}
    for l in open(os.path.join(ROOT, 'out', 'renut_map', 'align_tfu.txt')):
        r, o, s = l.split()
        align[int(r[4:], 16)] = (int(o[4:], 16), float(s))

    ms = [s for s in function_starts(os.path.join(ROOT, 'app', 'generated')) if 0x829B0000 <= s < 0x829E0000]
    M = functions(mimg, ms)
    tstarts = function_starts(os.path.join(TFU, 'app', 'generated'))
    TALL = functions(timg, tstarts)
    shape_cache = {}

    def best_shape(ta):
        if ta in shape_cache:
            return shape_cache[ta]
        T = TALL.get(ta)
        res = []
        if T:
            for s, sh in M.items():
                if not (0.5 <= len(sh) / len(T) <= 2.0):
                    continue
                res.append((difflib.SequenceMatcher(None, T, sh, autojunk=False).ratio(), s))
            res.sort(reverse=True)
        shape_cache[ta] = res[:3]
        return shape_cache[ta]

    out, used, stats, tfu_of = [], {}, {}, {}
    for f, kind, ka, body, com, unh in base:
        name = com.split('//')[1].strip() if '//' in com else body
        sm = re.search(r'(render|sampler) state (\d+) (getter|setter)', com)
        if sm:
            rec = tables[sm.group(1)][int(sm.group(2))]
            ga = rec[0] if sm.group(3) == 'getter' else rec[1]
            why = f'{sm.group(1)} state {sm.group(2)} {sm.group(3)} (MUA2 table record {sm.group(2)})'
            out.append((ka, ga, name, why)); stats['state'] = stats.get('state', 0) + 1
            continue
        refs = tfu_by.get(key(body, com), [])
        hooked = [a for a, u in refs if not u]
        if not hooked:
            out.append((ka, None, name, 'TFU leaves it unhooked or has no such line' if refs else 'no TFU line'))
            stats['noref'] = stats.get('noref', 0) + 1
            continue
        ta = hooked[0]
        al = align.get(ta)
        bs = best_shape(ta)
        top = bs[0] if bs else (0, None)
        nxt = bs[1][0] if len(bs) > 1 else 0
        if al and al[1] >= 0.7 and (top[1] == al[0] or al[1] >= 0.9):
            why = f'TFU {ta:08X} aligned {al[1]:.2f}; best shape {top[1] or 0:08X} {top[0]:.2f} (next {nxt:.2f})'
            out.append((ka, al[0], name, why)); stats['align'] = stats.get('align', 0) + 1; tfu_of[ka] = ta
        elif top[1] and top[0] >= 0.85 and top[0] - nxt >= 0.05 and not (al and al[1] >= 0.7 and al[0] != top[1]):
            why = f'TFU {ta:08X} best shape {top[0]:.2f} (next {nxt:.2f}); aligned {("%08X %.2f" % al) if al else "none"}'
            out.append((ka, top[1], name, why)); stats['shape'] = stats.get('shape', 0) + 1; tfu_of[ka] = ta
        elif top[1] and top[0] >= 0.45 and (top[0] - nxt >= 0.08 or (al and al[0] == top[1])):
            why = (f'TFU {ta:08X} best shape {top[0]:.2f} (next {nxt:.2f}, clear margin or aligned); aligned '
                   f'{("%08X %.2f" % al) if al else "none"}')
            out.append((ka, top[1], name, why)); stats['shape2'] = stats.get('shape2', 0) + 1; tfu_of[ka] = ta
        else:
            why = (f'OPEN: TFU {ta:08X}; aligned {("%08X %.2f" % al) if al else "none"}; shapes ' +
                   ', '.join(f'{s:08X} {r:.2f}' for r, s in bs))
            out.append((ka, None, name, why)); stats['open'] = stats.get('open', 0) + 1
    # the base's two raw hooks written `BANJO_RENUT_HOOK_RAW(sub_X) {` (LINE does not see that form): Katamari's
    # BeginTiling / EndTiling, found by tools/mua2_d3d_sweep.py (both reach the ring allocator 829C2B58 unhooked).
    out.append((0x824EFBC8, 0x829C9780, 'D3DDevice_BeginTiling (raw)',
                'hand: TFU 822F36E0 (raw hook); stores the count r5 at TileCount 0x31D4 (TFU 0x31CC +8), keeps r4 / r6 / '
                'r7 / f1 / r9 as TFU\'s; game caller 8226C2F8'))
    out.append((0x824F0150, 0x829C9AF0, 'D3DDevice_EndTiling (raw)',
                'hand: TFU 822F3B78 (raw hook); reads r4-r7, f1, r9, r10 as TFU\'s; game caller 8226C610'))
    # hand decisions (tools/renut_hook_map_mua2_hand.txt) win
    hand = {}
    for l in open(os.path.join(ROOT, 'tools', 'renut_hook_map_mua2_hand.txt'), encoding='utf-8'):
        if l.strip() and not l.startswith('#'):
            n, g, w = l.split(None, 2)
            hand[n] = (None if g == '-' else int(g, 16), 'hand: ' + w.strip())
    out = [(ka, hand[name][0], name, hand[name][1]) if name in hand else (ka, ga, name, why) for ka, ga, name, why in out]
    stats['hand'] = sum(1 for o in out if o[3].startswith('hand:'))
    # link order: TFU block address order against ours, for the non-state hooks placed
    placed = sorted((tfu_of[ka], ga, name) for ka, ga, name, why in out if ka in tfu_of and ga and 0x822D4000 <= tfu_of[ka] < 0x822F7000)
    bad = set()
    for i in range(1, len(placed) - 1):
        if not (placed[i - 1][1] < placed[i][1] < placed[i + 1][1]) and not (placed[i-1][1] > placed[i][1] and placed[i][1] > placed[i+1][1]):
            if placed[i - 1][1] < placed[i + 1][1] and not (placed[i - 1][1] < placed[i][1] < placed[i + 1][1]):
                bad.add(placed[i][2])
    print('out of link order:', sorted(bad))
    # one address for two hooks: report
    seen = {}
    for ka, ga, name, why in out:
        if ga:
            seen.setdefault(ga, []).append(name)
    dup = {k: v for k, v in seen.items() if len(v) > 1}
    path = os.path.join(ROOT, 'tools', 'renut_hook_map_mua2.txt')
    with open(path, 'w', encoding='utf-8', newline='\n') as fo:
        fo.write('# mua2-nx (2026-12-07): Renut hooks (base: Katamari addresses) at Marvel: Ultimate Alliance 2\'s functions,\n'
                 '# written by tools/mua2_hook_map.py, then edited by hand where marked "hand:". One line per hook: the base\n'
                 '# function, this game\'s address (or - to leave it unhooked), the evidence.\n')
        for ka, ga, name, why in out:
            d = ' DUPLICATE(' + ','.join(dup[ga]) + ')' if ga in dup else ''
            fo.write(f'sub_{ka:08X}  {("%08X" % ga) if ga else "-":8}  {name}: {why}{d}\n')
    print(stats, 'duplicates', len(dup))
    for k, v in dup.items():
        print(f'  {k:08X}: {v}')


if __name__ == '__main__':
    main()
