#!/usr/bin/env python3
"""mua2-nx (2026-12-08): which functions of a generated tree reference a guest data address (lis + addi / load /
store, as tools/renut_data_refs.py reads them), and the data references of a function, in order: for the addresses
whose functions are not in the pair lists (CreateDevice's XDK build qword, XPhysicalAlloc's large-page flag).

  python tools/mua2_data_ref_users.py --tree <generated> --want 0x82F43EE8,0x82FBDB04
  python tools/mua2_data_ref_users.py --tree <generated> --func sub_829BBFB8
"""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from renut_sigmatch import load_tree  # noqa: E402
from renut_data_refs import refs  # noqa: E402


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--tree', required=True)
    ap.add_argument('--want', default='')
    ap.add_argument('--func', default='')
    a = ap.parse_args()
    tree = load_tree(a.tree)
    if a.func:
        for f in a.func.split(','):
            print(f, ' '.join(hex(x) for x in refs(tree[f][4])))
    if a.want:
        want = {int(x, 16) for x in a.want.split(',')}
        for name, rec in sorted(tree.items()):
            hit = [hex(x) for x in refs(rec[4]) if x in want]
            if hit:
                print(name, hit)


if __name__ == '__main__':
    main()
