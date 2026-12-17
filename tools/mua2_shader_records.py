#!/usr/bin/env python3
"""mua2-nx (2026-12-08): the shader records for the web installer (renut-ultimate installer's tools/make_release.py
--records): where each shader container of out/renut_shader_dump sits in the player's own copy of the game, so the page
finds them there and the release NRO (BANJO_RENUT_RELEASE_SHADERS=ON) carries none of the game's shaders.

One record per IGA entry that holds a container not yet placed (tools/mua2_shader_dump.py reads the same entries):
  { "file": <path in the game folder>, "offset": <the entry's offset>, "stored": <bytes from there to the end of its
    last chunk>, "size": <inflated size>, "codec": "iga", "containers": [{ "at", "length", "sha256" }] }
The "iga" codec (the installer fork's lib/sources.js) walks the entry's chunks as read_entry does: on each 0x800
sector a big-endian u16 length and that many bytes of raw deflate, or 0x8000 stored bytes when they do not inflate.
Containers in default.xex's image are left to make_release (it finds those itself).

Only names, offsets, sizes and SHA-256 sums go in the output: no game data.

  python -I tools/mua2_shader_records.py --game C:/MUA2-nx/game --image out/renut_image.bin
      --dump out/renut_shader_dump --out out/mua2_shader_records.json
"""
import argparse
import hashlib
import json
import os
import struct
import sys

import xxhash

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from renut_shader_dump import find_shader_headers  # noqa: E402
from mua2_shader_dump import iga_entries, read_entry, CHUNK, SECTOR  # noqa: E402


def stored_length(b, off, size):
    """Bytes read_entry consumes for this entry, from off to the end of its last chunk."""
    import zlib
    got, p = 0, off
    while got < size and p < len(b):
        want = min(CHUNK, size - got)
        n = struct.unpack_from('>H', b, p)[0]
        ok = False
        if 0 < n <= CHUNK + 0x100:
            try:
                d = zlib.decompressobj(-15).decompress(b[p + 2:p + 2 + n], want)
                ok = len(d) == want
            except zlib.error:
                ok = False
        end = p + 2 + n if ok else p + want
        got += want
        last_end = end
        p = (end + SECTOR - 1) & ~(SECTOR - 1)
    return last_end - off


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--game', required=True)
    ap.add_argument('--image', required=True)
    ap.add_argument('--dump', required=True)
    ap.add_argument('--out', required=True)
    a = ap.parse_args()
    wanted = {}
    for n in os.listdir(a.dump):
        if n.endswith('.bin') and n[:3] in ('vs_', 'ps_'):
            wanted[n[:-4]] = hashlib.sha256(open(os.path.join(a.dump, n), 'rb').read()).hexdigest()
    image = open(a.image, 'rb').read()
    placed = set()
    for h in find_shader_headers(image):  # make_release's own (aligned) check of the image
        virt, phys = struct.unpack_from('>II', image, h + 4)
        blob = image[h:h + virt + phys]
        kind = 'vs' if struct.unpack_from('>I', image, h)[0] & 1 else 'ps'
        name = f'{kind}_{xxhash.xxh3_64_hexdigest(blob)}'
        if name in wanted:
            placed.add(name)
    in_image = len(placed)
    records = []
    stats = {'stored': 0}
    for d, _, fs in os.walk(a.game):
        for f in sorted(fs):
            if not f.endswith('.pak'):
                continue
            p = os.path.join(d, f)
            b = open(p, 'rb').read()
            rel = os.path.relpath(p, a.game).replace('\\', '/')
            for off, size, _ in iga_entries(b):
                if off >= len(b) or size > 0x10000000:
                    continue
                data = read_entry(b, off, size, stats)
                conts = []
                for h in find_shader_headers(data, aligned=False):
                    virt, phys = struct.unpack_from('>II', data, h + 4)
                    blob = data[h:h + virt + phys]
                    if len(blob) != virt + phys:
                        continue
                    kind = 'vs' if struct.unpack_from('>I', data, h)[0] & 1 else 'ps'
                    name = f'{kind}_{xxhash.xxh3_64_hexdigest(blob)}'
                    if name in wanted and name not in placed:
                        placed.add(name)
                        conts.append({'at': h, 'length': len(blob), 'sha256': hashlib.sha256(blob).hexdigest()})
                if conts:
                    records.append({'file': rel, 'offset': off, 'stored': stored_length(b, off, size), 'size': size,
                                    'codec': 'iga', 'containers': conts})
    missing = sorted(set(wanted) - placed)
    with open(a.out, 'w', encoding='utf-8', newline='\n') as fo:
        json.dump(records, fo, indent=1)
        fo.write('\n')
    print(f'mua2_shader_records: {len(wanted)} shaders: {in_image} in default.xex, '
          f'{sum(len(r["containers"]) for r in records)} in {len(records)} records, {len(missing)} not found'
          + (': ' + ', '.join(missing[:8]) if missing else ''))
    return 1 if missing else 0


if __name__ == '__main__':
    sys.exit(main())
