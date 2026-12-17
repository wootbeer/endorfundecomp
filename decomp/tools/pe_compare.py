#!/usr/bin/env python3
"""Compare two Win32 (PE) executables section by section, for the matching decomp.

    python3 decomp/tools/pe_compare.py gamefiles/ENDORF95.EXE build/match/endorf95.exe
        [--section .text] [--from 401000 --to 41e9c0] [--max 20]

Compares the headers that the linker writes (linker version, entry point, image size), the
sections (address, sizes and contents), the imports and the exports. Bytes under base
relocations (absolute addresses) are left out on both sides unless --exact is given, so code
that only refers to things placed elsewhere still counts as the same. With one file it lists
the sections.
"""
import argparse
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
import pe   # noqa: E402


def masked(exe, sec, exact):
    mask = bytearray(max(len(sec.raw), sec.vsize))
    if not exact:
        for r in exe.relocs:
            if sec.va <= r < sec.va + len(mask):
                for k in range(4):
                    if r - sec.va + k < len(mask):
                        mask[r - sec.va + k] = 1
    return mask


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('original')
    ap.add_argument('built', nargs='?')
    ap.add_argument('--section', help='compare only this section (.text, .data, ...)')
    ap.add_argument('--from', dest='lo', help='start address (hex)')
    ap.add_argument('--to', dest='hi', help='end address (hex)')
    ap.add_argument('--max', type=int, default=20, help='differences to print per section')
    ap.add_argument('--exact', action='store_true', help='compare relocated bytes too')
    a = ap.parse_args()
    orig = pe.PE(a.original)
    if not a.built:
        for s in orig.sections:
            print('%-8s 0x%08x size 0x%05x raw 0x%05x flags 0x%08x' % (s.name, s.va, s.vsize,
                                                                    len(s.raw), s.flags))
        return 0
    built = pe.PE(a.built)
    bad = 0

    def head(what, x, y, fmt='%s'):
        nonlocal bad
        if x != y:
            bad += 1
            print(('%-16s ' + fmt + ', original ' + fmt) % (what, y, x))

    if not a.section:
        head('linker', '%d.%02d' % orig.linker, '%d.%02d' % built.linker)
        head('entry point', orig.entry, built.entry, '0x%08x')
        head('sections', [s.name for s in orig.sections], [s.name for s in built.sections])
        oi = sorted(set(orig.imports.values()))
        bi = sorted(set(built.imports.values()))
        if oi != bi:
            bad += 1
            print('imports: %d, original %d; missing %s; extra %s' % (
                len(bi), len(oi), [n for _, n in sorted(set(oi) - set(bi))][:10],
                [n for _, n in sorted(set(bi) - set(oi))][:10]))
        elif [orig.imports[k] for k in sorted(orig.imports)] != \
                [built.imports[k] for k in sorted(built.imports)]:
            bad += 1
            print('imports: the same %d, in another order' % len(oi))
        else:
            print('imports: the same %d in the same order' % len(oi))
        oe = sorted(v for v in orig.exports.values())
        be = sorted(v for v in built.exports.values())
        head('exports', oe, be)
    bnames = {s.name: s for s in built.sections}
    for s in orig.sections:
        if a.section and s.name != a.section:
            continue
        t = bnames.get(s.name)
        if t is None:
            print('%s: missing' % s.name)
            bad += 1
            continue
        if (s.va, s.vsize, len(s.raw)) != (t.va, t.vsize, len(t.raw)):
            print('%s: at 0x%08x size 0x%05x raw 0x%05x, original at 0x%08x size 0x%05x raw 0x%05x'
                  % (s.name, t.va, t.vsize, len(t.raw), s.va, s.vsize, len(s.raw)))
            bad += 1
        if s.name in ('.bss', '.reloc') or not s.raw:
            continue
        ms, mt = masked(orig, s, a.exact), masked(built, t, a.exact)
        lo = int(a.lo, 16) - s.va if a.lo else 0
        hi = int(a.hi, 16) - s.va if a.hi else max(len(s.raw), len(t.raw))
        same = shown = 0
        for i in range(max(lo, 0), hi):
            x = s.raw[i] if i < len(s.raw) else None
            y = t.raw[i] if i < len(t.raw) else None
            if x == y or (i < len(ms) and ms[i]) or (i < len(mt) and mt[i]):
                same += 1
                continue
            bad += 1
            if shown < a.max:
                print('  %s 0x%08x  original %s  built %s' % (
                    s.name, s.va + i, '--' if x is None else '%02X' % x,
                    '--' if y is None else '%02X' % y))
                shown += 1
        print('%s: %d of %d bytes the same (%.1f%%)' % (s.name, same, hi - max(lo, 0),
                                                       100.0 * same / max(1, hi - max(lo, 0))))
    print('MATCH' if not bad else 'differs')
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
