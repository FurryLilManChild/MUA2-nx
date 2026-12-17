# The Direct3D device's layout at XDK 2.0.8276 (MUA2)

mua2-nx, 2026-12-07. Renut's `native::off` constants (app/src/renut_engine/gpu/d3d/d3d_native.h) and the literal
offsets in its sources hold Katamari's layout (XDK 2.0.5632). TFU-nx-ult (read only) moved them to XDK 2.0.6534 with
`tools/tfu_device_offsets.py` (its zones, Katamari -> TFU: +8 from 10944, +16 from 13181, +24 from 13461, +28 from
21601, +36 from 22256; the allocation 0x5700 -> 0x5780). This file is the second step, TFU -> MUA2.

**Device size: 0x5E00** (CreateDevice 829BBFB8: `li r3,24064`, alignment 128). TFU 0x5780, Katamari 0x5700.

## How

1. Pairs: `tools/d3d_align.py` TFU 822D4000:822F7000 against MUA2 829BB000:829E0000 (ratio 0.6 or more, 300) plus
   the 304 hook pairs of the map (TFU's hook line address against `tools/renut_hook_map_mua2.txt`):
   out/renut_map/pairs_all.txt.
2. `tools/d3d_field_votes.py C:/TFU-nx-ult/app/generated app/generated out/renut_map/pairs_all.txt`
   (out/renut_map/field_votes_all.txt): each aligned load or store is a vote "TFU offset -> MUA2 offset".
3. `tools/mua2_device_offsets.py` turns the votes into a proposal per `native::off` name
   (out/renut_map/device_offsets_mua2.txt).
4. By hand where the votes are thin (below).

## Zones, TFU -> MUA2 (votes)

| TFU range | Delta | Votes |
| --- | --- | --- |
| 0x28D8 - 0x2ABF (register shadow, fences, flags) | 0 | unanimous, up to 33/33 (DepthControl), 15/16 (Flags) |
| 0x2AFC - 0x2B00 | +4 | 4 votes |
| 0x2E2C | +4 | 1 vote |
| 0x2E38 - 0x31CC (stream sources, render targets, textures, predication, tiling surfaces, TileCount) | +8 | 34/34 at 0x2E48; D3D_SetSurfaceClip 829BC090 reads TileCount at 0x31D4 (TFU 0x31CC) |
| 0x3214 (InitializeApiState 829CDD28 store, 1 vote) - 0x3A58 (ring 0x33B0, command buffer 0x34CC, auto surfaces 0x39E8-0x39F0, fence ring bits 0x3A48) | 0 | KickOff 829C3A20 and KickOffSegment 829C3898 read 0x33B0 as TFU's: the 8 bytes come back between 0x31D4 and 0x3214 (to settle by hand: the tile rects) |
| 0x34D4 / 0x34D8, 0x34E0 / 0x34E4 | swapped pairs | 3/6 and 2/4: two words exchanged, to check |
| 0x4144 - 0x4158 (side buffer) | 0 | 6/6 |
| 0x5424 - 0x549C (presentation parameters, Swap's fields) | +12 / 0 / +4 / +8 / -4 | 1 to 2 votes each, from InitializePresentationParameters 829CE038, 829CE390, 829D3068, 829D0F70, 829D2B50: to settle by hand (Swap 829C6A98 does not align: 61 against 66 displacements) |
| 0x5700 - 0x571C (gamma, BehaviorFlags) | +1680 (0x690) | 9/9 at 0x571C, 6/6 at 0x5704 |

Below 0x2000 (the state call tables, fetch constants) the votes say nothing (d3d_field_votes counts from 0x2000);
the ring header (Ring, RingLimit, RingGuarantee at 0x30 / 0x34 / 0x38 in TFU) is to check by hand in KickOff as
mua-nx did for its XDK (it found the header 8 bytes shorter there).

## By hand

- **Ring header unchanged** (TFU's 0x30 / 0x34 / 0x38): KickOff 829C3A20 is TFU's 822D9BE8 instruction for
  instruction (0x2A90, 0x33B0, 0x2ABC, the command buffer at 0x34CC, the ring allocator 829C2B58 = TFU 822D8F38);
  Swap 829C6A98 reads 0x30 and 0x38 as TFU's Swap 822E9340 does.
- **Swap's own fields** (out/renut_map/dispdiff.py sub_822E9340 sub_829C6A98): TFU 0x5470 / 0x5474 / 0x5478 ->
  0x5478 / 0x547C / 0x5480 (+8; 0x5474 -> 0x547C five times); TFU 0x54A4 -> 0x5B34, 0x5704 -> 0x5D94, 0x5718 ->
  0x5DA8, 0x571C -> 0x5DAC (all +0x690). So the device's growth (0x680 of it) sits between TFU 0x5480 and 0x54A4;
  TFU 0x5490 - 0x549C (-4, one function, 829D2B50) is inside that gap and stays open.
- TFU 0x5424 - 0x5438: +4 (829CE390 and 829D3068 agree; InitializePresentationParameters 829CE038's stores come in
  another order and its votes are not used).

- **Tiling** (BeginTiling TFU 822F36E0 against MUA2 829C9780): TileCount 0x31CC -> 0x31D4, TileRects 0x31D0 ->
  0x31D8 (the rect loop stores at r10 - 4 from 0x31D4 in TFU, at r10 + 4 from 0x31D4 here), TileOrigins 0x32C0 ->
  0x32C8: still +8. TFU then writes 0x3374 / 0x3378 (TilingExtent area) where MUA2 writes three words at 0x3384 /
  0x3388 / 0x338C: open. 0x33B0 (ring / KickOff) is unchanged, so the +8 ends between 0x32C8 and 0x33B0; the single
  0x3214 vote (+0) is inside the origins' range by these numbers and is not trusted.

## Status (2026-12-08 00:55: applied)

**MUA2's device is Nuts & Bolts' layout** (XDK 2.0.7978, renut-nx read only): the composition Katamari -> TFU -> MUA2
gives N&B's value for every named constant both Renut trees have (IndexBuffer ... SideBuffer +16 / +24 from Katamari,
VertexDeclaration +12, VerticesRingEnd +16, SwapCount +24, BehaviorFlags 0x5DAC, the allocation 0x5E00).

Applied by `tools/mua2_device_offsets_apply.py` (TFU-nx-ult's zones, then: TFU 0x2AFC - 0x2E2F +4, 0x2E30 - 0x338F
+8, 0x3390 - 0x5423 0, 0x5424 - 0x546F +4, 0x5470 - 0x54A3 +8, 0x54A4 on +0x690). Two rows were settled by N&B's
values the base keeps in its own `katamari-nx: <N&B>-><Katamari>` notes: XenonGpu_Initialize's qword (N&B 0x2E38, so
the +8 starts at TFU 0x2E30) and BeginTiling's clear colour / Z / stencil (N&B 0x3390 / 0x33A0 / 0x33A4, so the +8
ends at TFU 0x338F). `tools/mua2_offsets_nb_check.py`: 140 rewritten literals agree with N&B, 0 differ; the 13
without an N&B note (Viewport 0x3170 and the debug print beside it, the device's own declaration 0x2FA8) follow the
same +16 band. No literal fell in a band still open (TFU 0x2AC0 - 0x2AFB, 0x5481 - 0x54A3).
