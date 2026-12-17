#!/usr/bin/env python3
"""mua2-nx (2026-12-07): Marvel: Ultimate Alliance 2's shader containers for Renut's translator.

The game's files are IGA archives (magic bytes 1A 41 47 49, version 4, big-endian header), read here from their
layout as found on this disc (docs/mua2-notes.md, "The game's files"):
  0x0C  entry count N
  0x30  N name hashes (u32), then N entries of (offset, uncompressed size, first chunk index) from 0x30 + 4N
  each entry's data: chunks of 0x8000 uncompressed bytes, each starting on a 0x800 sector: a big-endian u16 length,
  then that many bytes of raw deflate (zlib wbits -15). The header's two chunk tables (u16 and u8 sector offsets,
  high bit = compressed) are not needed to read an entry in order; a chunk that does not inflate to its size is
  taken as stored (none seen so far: counted below).

Every entry is inflated and scanned for containers with the base's tools/renut_shader_dump.py checks
(find_shader_headers, unaligned); each is written whole as <out>/{vs,ps}_<xxh3_64 of the container>.bin, the name
Renut's renderer looks shaders up by. default.xex's image (out/renut_image.bin) is scanned too. Duplicates are
written once; <out>/where.txt lists where each was first found (names and offsets only).

Game data: the output stays in out/ (gitignored) and is never committed or shared.
Needs xxhash: Python 3.11 on this PC ("C:/Program Files/Python311/python.exe").

  python -I tools/mua2_shader_dump.py --game C:/MUA2-nx/game --image out/renut_image.bin --out out/renut_shader_dump
"""
import argparse
import os
import struct
import sys
import zlib

import xxhash

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from renut_shader_dump import find_shader_headers  # noqa: E402

CHUNK, SECTOR = 0x8000, 0x800


def iga_entries(b):
    if b[:4] != b'\x1aAGI':
        return []
    n = struct.unpack_from('>I', b, 0x0C)[0]
    base = 0x30 + 4 * n
    return [struct.unpack_from('>III', b, base + 12 * i) for i in range(n)]


def read_entry(b, off, size, stats):
    out, p = bytearray(), off
    while len(out) < size and p < len(b):
        want = min(CHUNK, size - len(out))
        n = struct.unpack_from('>H', b, p)[0]
        d = None
        if 0 < n <= CHUNK + 0x100:
            try:
                z = zlib.decompressobj(-15)
                d = z.decompress(b[p + 2:p + 2 + n], want)
                if len(d) != want:
                    d = None
            except zlib.error:
                d = None
        if d is None:
            stats['stored'] += 1
            d = b[p:p + want]
            p += want
        else:
            p += 2 + n
        out += d
        p = (p + SECTOR - 1) & ~(SECTOR - 1)
    return bytes(out)


def dump(data, where, out, seen, found, lines):
    for h in find_shader_headers(data, aligned=False):
        virt, phys = struct.unpack_from('>II', data, h + 4)
        blob = data[h:h + virt + phys]
        if len(blob) != virt + phys:
            continue
        kind = 'vs' if struct.unpack_from('>I', data, h)[0] & 1 else 'ps'
        name = '%s_%s.bin' % (kind, xxhash.xxh3_64_hexdigest(blob))
        found['copies'] += 1
        if name in seen:
            continue
        seen.add(name)
        found[kind] += 1
        open(os.path.join(out, name), 'wb').write(blob)
        lines.append(f'{name} {where} 0x{h:X} magic 0x{struct.unpack_from(">I", data, h)[0]:08X}')


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--game', required=True)
    ap.add_argument('--image', required=True)
    ap.add_argument('--out', required=True)
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    seen = {n for n in os.listdir(a.out) if n.endswith('.bin')}
    found = {'vs': 0, 'ps': 0, 'copies': 0}
    stats = {'stored': 0, 'files': 0, 'entries': 0, 'bytes': 0, 'bad': 0}
    lines = []
    dump(open(a.image, 'rb').read(), 'default.xex image', a.out, seen, found, lines)
    for d, _, fs in os.walk(a.game):
        for f in sorted(fs):
            if not f.endswith('.pak'):
                continue
            p = os.path.join(d, f)
            b = open(p, 'rb').read()
            ents = iga_entries(b)
            if not ents:
                stats['bad'] += 1
                continue
            stats['files'] += 1
            rel = os.path.relpath(p, a.game).replace('\\', '/')
            for i, (off, size, _) in enumerate(ents):
                if off >= len(b) or size > 0x10000000:
                    stats['bad'] += 1
                    continue
                data = read_entry(b, off, size, stats)
                stats['entries'] += 1
                stats['bytes'] += len(data)
                dump(data, f'{rel} entry {i}', a.out, seen, found, lines)
    with open(os.path.join(a.out, 'where.txt'), 'a', encoding='utf-8') as fo:
        fo.write('\n'.join(lines) + ('\n' if lines else ''))
    print(f"mua2_shader_dump: {stats['files']} IGA files, {stats['entries']} entries, "
          f"{stats['bytes'] / 1048576:.1f} MiB inflated, {stats['stored']} chunks taken as stored, {stats['bad']} bad; "
          f"new containers {found['vs']} vertex, {found['ps']} pixel ({found['copies']} copies seen); "
          f"{len(seen)} in {a.out}")


if __name__ == '__main__':
    sys.exit(main())
