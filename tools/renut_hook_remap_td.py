#!/usr/bin/env python3
"""td-nx (2026-12-10): moves Renut's hook table (app/src/renut_engine/gpu/d3d/hooks/*.cpp, at Beautiful Katamari's
addresses, XDK 2.0.5632) to The Darkness's functions (D3D library 2.0.5632 too: its build qword 0002000016004000 at
0x82A49050; kernel import library 2.0.5759). Sources, by Katamari address through the names of
tools/xdk_2.0.5632_renut_sigs.json:
  1. FIXES below (hand-read corrections of wrong leads);
  2. tools/renut_hook_map_td_missing.txt (the 38 names xdk_sigmatch did not find; `-` = not linked here);
  3. out/renut_map/sig5632.txt (xdk_sigmatch leads; the 222 render/sampler state hooks among them all equal the
     game's state tables at 0x82A2C180 / 0x82A2C640).
A hook line no source places becomes BANJO_RENUT_UNHOOKED_HOOK(...) (compiled, registers nothing); RAW hooks are
moved too. Two hooks may not share an address: the second stays unhooked. Lines already carrying `td-nx:` are skipped.

  python -I tools/renut_hook_remap_td.py [--dry-run]
Writes out/renut_map/td_remap_report.txt.
"""
import argparse
import json
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HOOKS = os.path.join(ROOT, 'app', 'src', 'renut_engine', 'gpu', 'd3d', 'hooks')
LINE = re.compile(r'^(\s*)BANJO_RENUT_(UNHOOKED_)?(HOOK|HOOK_SHARED|HOOK_RAW|HOOK_RAW_SHARED)\(sub_([0-9A-F]{8})([,)])(.*)$')

FIXES = {
    # Lead 828A7C88 is game code; 82864B78 is 6 instructions (Katamari 6), shifts the arguments, li r4,0 and
    # branches to Lock2DSurface, right after GetSurfaceLevel as in Katamari.
    'D3DLineTexture_LockRect': ('82864B78', 'hand: 6 insns, tail to Lock2DSurface 828644A0'),
    # xdk_sigmatch gave both gamma setters 82861CF8; 82861DC0 (50 insns) calls the gamma helper 82870658 and
    # InitializePresentationParameters 8286F970 calls it.
    'D3DDevice_SetGammaRamp': ('82861DC0', 'hand: called by InitializePresentationParameters 8286F970'),
    'D3DDevice_SetPWLGamma': ('82861CF8', 'hand: the other gamma setter'),
}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--dry-run', action='store_true')
    a = ap.parse_args()
    table = json.load(open(os.path.join(ROOT, 'tools', 'xdk_2.0.5632_renut_sigs.json'), encoding='utf-8'))
    name_of = {v['address']: n for n, v in table.items()}
    td = {}
    for line in open(os.path.join(ROOT, 'out', 'renut_map', 'sig5632.txt'), encoding='utf-8'):
        m = re.match(r'(\S+)\s+([0-9A-F]{8})\s', line)
        if m:
            td[m.group(1)] = (m.group(2), 'xdk_sigmatch lead (2.0.5632 table)')
    for line in open(os.path.join(ROOT, 'tools', 'renut_hook_map_td_missing.txt'), encoding='utf-8'):
        f = line.split(None, 6)
        if len(f) >= 5 and not line.startswith('#'):
            td[f[0]] = (None if f[2] == '-' else f[2].upper(), 'neighbours: ' + (f[5].strip() if len(f) > 5 else f[3]))
    td.update(FIXES)
    used, report = {}, []
    counts = {'moved': 0, 'unhooked': 0}
    for fname in sorted(os.listdir(HOOKS)):
        if not fname.endswith('.cpp'):
            continue
        path = os.path.join(HOOKS, fname)
        text = open(path, encoding='utf-8', newline='').read()
        nl = '\r\n' if '\r\n' in text else '\n'
        lines = text.split(nl)
        changed = False
        for k, line in enumerate(lines):
            m = LINE.match(line)
            if not m or 'td-nx:' in line:
                continue
            indent, un, kind, kat, sep, rest = m.groups()
            name = name_of.get(kat)
            target, why = (td.get(name) or (None, 'no source')) if name else (None, 'not in the 2.0.5632 table')
            if un and not target:
                report.append('%-14s %s %-40s stays unhooked' % (fname, kat, name or '?'))
                continue
            if target and target in used:
                why, target = '%s already taken by %s' % (target, used[target]), None
            if target:
                used[target] = name
                counts['moved'] += 1
                base = kind.replace('_SHARED', '') if un else kind
                new = '%sBANJO_RENUT_%s(sub_%s%s%s  // td-nx: Katamari sub_%s, %s' % (indent, base, target, sep, rest,
                                                                                   kat, why)
            else:
                counts['unhooked'] += 1
                base = 'HOOK_RAW' if kind.startswith('HOOK_RAW') else 'HOOK'
                new = '%sBANJO_RENUT_UNHOOKED_%s(sub_%s%s%s  // td-nx: not hooked (%s)' % (indent, base, kat, sep, rest,
                                                                                         why)
            report.append('%-14s %s -> %-9s %-40s %s' % (fname, kat, target or '-', name or '?', why))
            if new != line:
                lines[k] = new
                changed = True
        if changed and not a.dry_run:
            open(path, 'w', encoding='utf-8', newline='').write(nl.join(lines))
    out = os.path.join(ROOT, 'out', 'renut_map')
    os.makedirs(out, exist_ok=True)
    open(os.path.join(out, 'td_remap_report.txt'), 'w', encoding='utf-8').write('\n'.join(report) + '\n')
    print(counts)


if __name__ == '__main__':
    main()
