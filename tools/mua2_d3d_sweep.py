#!/usr/bin/env python3
"""mua2-nx (2026-12-07; from mua-nx's tools/mua_d3d_sweep.py): the Direct3D reachability sweep (switch-port rule:
before the first Renut boot, every D3D function the game reaches through unhooked code is hooked or explained). From
out/renut_map/cg.pkl (the generated tree's call graph: (callees, callers) by address), the hooked set
(tools/renut_hook_map_mua2.txt) and the D3D block below: every D3D function called from outside the block that is
not hooked (an entry), and what its unhooked subtree reaches: KickOff 829C3A20 / KickOffSegment 829C3898 / the ring
allocator 829C2B58 (ring writes Renut would never see), or nothing.

  python -I tools/mua2_d3d_sweep.py > out/renut_map/d3d_sweep.txt
"""
import collections
import pickle

RANGES = [(0x829BB000, 0x829E0000)]
RING = {0x829C3A20: 'KickOff', 0x829C3898: 'KickOffSegment', 0x829C2B58: 'ring-alloc 829C2B58'}


def inr(x):
    return any(lo <= x < hi for lo, hi in RANGES)


callees, callers = pickle.load(open('out/renut_map/cg.pkl', 'rb'))
C = collections.defaultdict(set, {k: set(v) for k, v in callees.items()})
P = collections.defaultdict(set, {k: set(v) for k, v in callers.items()})
hooked = {}
for line in open('tools/renut_hook_map_mua2.txt', encoding='utf-8'):
    p = line.split()
    if len(p) > 2 and p[0].startswith('sub_') and p[1] != '-':
        hooked[int(p[1], 16)] = p[2].rstrip(':')
entries = sorted(a for a in set(C) | set(P) if inr(a) and a not in hooked and any(not inr(c) for c in P[a]))
n_ring = 0
for e in entries:
    seen, stack, hits = {e}, [e], set()
    while stack:
        f = stack.pop()
        for c in C[f]:
            if c in RING:
                hits.add(RING[c])
            if c in seen or c in hooked or not inr(c):
                continue
            seen.add(c)
            stack.append(c)
    if e in RING:
        hits.add(RING[e] + ' (itself)')
    out = sorted(c for c in P[e] if not inr(c))
    n_ring += bool(hits)
    print(f"{e:08X} {'RING' if hits else 'quiet'} subtree {len(seen)} outside callers {len(out)} "
          f"({' '.join('%08X' % c for c in out[:4])}) {' '.join(sorted(hits))}")
print(f'# {len(entries)} unhooked D3D functions called from outside, {n_ring} reach ring writes; hooked set {len(hooked)}')
