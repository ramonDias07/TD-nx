#!/usr/bin/env python3
"""td-nx (2026-12-10): places the Renut hooks that tools/xdk_sigmatch.py could not find in The Darkness (XDK 2.0.5759)
by their neighbours. The XDK's D3D library is linked in the same order in every game, so a function Katamari
(XDK 2.0.5632) has between two matched functions A < X < B sits between A' and B' in The Darkness too. For every
not-found name this prints Katamari's offset from A and the size of the gap, and The Darkness's functions in the gap
with their instruction counts (Katamari's count from the table beside it).

  python -I tools/td_hook_propagate.py [--table tools/xdk_2.0.5632_renut_sigs.json] [--found out/renut_map/sig5632.txt]
"""
import argparse
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from d3d_anchor import Image  # noqa: E402


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--table', default=os.path.join(ROOT, 'tools', 'xdk_2.0.5632_renut_sigs.json'))
    ap.add_argument('--found', default=os.path.join(ROOT, 'out', 'renut_map', 'sig5632.txt'))
    a = ap.parse_args()
    table = json.load(open(a.table, encoding='utf-8'))
    kat = {n: int(v['address'], 16) for n, v in table.items()}
    cnt = {n: v['instructions'] for n, v in table.items()}
    td = {}
    for line in open(a.found, encoding='utf-8'):
        m = re.match(r'(\S+)\s+([0-9A-F]{8})\s', line)
        if m:
            td[m.group(1)] = int(m.group(2), 16)
    # Matched pairs must be monotonic to serve as anchors.
    pairs = sorted((kat[n], td[n], n) for n in td if n in kat)
    img = Image()
    for name in sorted((n for n in kat if n not in td), key=lambda n: kat[n]):
        k = kat[name]
        lo = max((p for p in pairs if p[0] < k), default=None)
        hi = min((p for p in pairs if p[0] > k), default=None)
        if not lo or not hi:
            print(f'{name}: no anchors')
            continue
        print(f'{name} (Katamari {k:08X}, {cnt[name]} insns): {lo[2]} +{k - lo[0]:X} / {hi[2]} -{hi[0] - k:X};'
              f' Katamari gap {hi[0] - lo[0]:X}, The Darkness gap {hi[1] - lo[1]:X}')
        s = lo[1]
        while s < hi[1]:
            n = img.size(s) // 4
            mark = ' <=' if n == cnt[name] else ''
            print(f'    {s:08X} +{s - lo[1]:5X} {n:4d}{mark}')
            nxt = s + img.size(s)
            if nxt <= s:
                break
            s = nxt


if __name__ == '__main__':
    main()
