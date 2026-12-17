#!/usr/bin/env python3
"""mua2-nx (2026-12-08): moves the guest data addresses Renut hard-codes from Beautiful Katamari's image to Marvel:
Ultimate Alliance 2's. Each pair comes from TFU-nx-ult's value through the paired Direct3D functions
(tools/renut_data_refs.py over out/renut_map/pairs_all.txt, tools/mua2_data_ref_users.py for the unpaired ones):

  render / sampler state tables  InitializeApiState (TFU 822E1218 = MUA2 829CDDD0): 0x82B3CE50, 0x82B3D310
  format table                   SetTextureHeader and five more pairs: 0x820CF1B0
  full viewport                  TFU 822D7B68 = MUA2 829BEF30: 0x820CF080 (beside 0x820CF098 as TFU's)
  D3DCAPS9                       GetDeviceCaps TFU 822DE028 = MUA2 829C7598: 0x820CF868
  XDK build qword                CreateDevice's callee TFU 822E18E0 = MUA2 829CE4D0: 0x82B3D458
  VdGlobalDevice import slot     0x82000604 (the slot holds the same resolved value as TFU's 0x820008B0)
  HiZ owner word                 TFU 822DBB60 / 822DC130 = MUA2 829C59B0 / 829C5EF0: 0x83317C08
  XPhysicalAlloc's large pages   TFU 821CB658 = MUA2 829AE3A0 (both its only lis pair, the same shape): 0x833178DC

  python -I tools/mua2_guest_data_apply.py
"""
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
G = os.path.join(ROOT, 'app', 'src', 'renut_engine', 'gpu', 'd3d')
EDITS = [
    ('d3d_native_state.cpp', 'kRenderStateTable = 0x82AD8E48', 'kRenderStateTable = 0x82B3CE50'),
    ('d3d_native_state.cpp', 'kSamplerStateTable = 0x82AD9308', 'kSamplerStateTable = 0x82B3D310'),
    ('d3d_native_state.cpp', 'kFormatTable = 0x820FA9D0', 'kFormatTable = 0x820CF1B0'),
    ('hooks/resource.cpp', 'kFormatTable = 0x820FA9D0', 'kFormatTable = 0x820CF1B0'),
    ('hooks/draw.cpp', 'kFullViewport = 0x820FAEB4', 'kFullViewport = 0x820CF080'),
    ('hooks/device.cpp', 'kDeviceCapsVa = 0x820FC1F8', 'kDeviceCapsVa = 0x820CF868'),
    ('hooks/device.cpp', 'kGlobalQwordVa = 0x82AD93F8', 'kGlobalQwordVa = 0x82B3D458'),
    ('hooks/device.cpp', 'kVdGlobalDeviceImportSlot = 0x82000750', 'kVdGlobalDeviceImportSlot = 0x82000604'),
    ('hooks/resource.cpp', 'kHiZOwnerVa = 0x8315E830', 'kHiZOwnerVa = 0x83317C08'),
    ('hooks/resource.cpp', 'kGameNoLargePagesVa = 0x8315DFE0', 'kGameNoLargePagesVa = 0x833178DC'),
]


def main():
    for rel, old, new in EDITS:
        p = os.path.join(G, rel)
        s = open(p, encoding='utf-8', newline='').read()
        if new in s:
            continue
        assert s.count(old) == 1, (rel, old, s.count(old))
        i = s.index(old)
        end = s.index('\n', i)
        line = s[i:end].rstrip('\r')
        tail = '  // mua2-nx: ' + old.split(' = ')[1] + '->' + new.split(' = ')[1] + ' (tools/mua2_guest_data_apply.py)'
        s = s[:i] + line.replace(old, new) + tail + s[i + len(line):]
        open(p, 'w', encoding='utf-8', newline='').write(s)
        print(rel, new)


if __name__ == '__main__':
    main()
