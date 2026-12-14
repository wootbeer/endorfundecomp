#!/usr/bin/env python3
"""Compile a C file with Visual C++ 2.x under Wine and compare one function with ENDORF95.EXE.

    match.py FILE.c FUNCTION [cl flags...]

MSVC_DIR must point at your own Visual C++ 2.x (CL.EXE in MSVC_DIR/BIN). The function's
address comes from decomp/symbols.txt. Relocated fields (4-byte call/data operands) are
ignored when comparing. See docs/MATCHING.md.
"""
import os
import shutil
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)

DEFAULT_FLAGS = ['/c', '/O2', '/Gz-', '/nologo']


def find_symbol(name):
    for line in open(os.path.join(ROOT, 'decomp', 'symbols.txt')):
        parts = line.split()
        if len(parts) >= 3 and parts[2] == name:
            return int(parts[0], 16)
    raise SystemExit('%s is not in decomp/symbols.txt' % name)


def coff_function(obj, name):
    """The bytes of a function in a COFF object, and the offsets of its relocations."""
    d = open(obj, 'rb').read()
    nsect, = struct.unpack_from('<H', d, 2)
    symptr, nsym = struct.unpack_from('<II', d, 8)
    opt, = struct.unpack_from('<H', d, 16)
    strtab = symptr + nsym * 18
    sects = []
    for i in range(nsect):
        o = 20 + opt + 40 * i
        size, raw, rel, _, nrel = struct.unpack_from('<IIIIH', d, o + 16)
        sects.append((d[raw:raw + size], [struct.unpack_from('<I', d, rel + 10 * k)[0]
                                           for k in range(nrel)]))
    syms = []
    i = 0
    while i < nsym:
        o = symptr + 18 * i
        raw = d[o:o + 8]
        if raw[:4] == b'\0\0\0\0':
            off, = struct.unpack_from('<I', raw, 4)
            sname = d[strtab + off:d.index(b'\0', strtab + off)].decode()
        else:
            sname = raw.rstrip(b'\0').decode()
        value, sec = struct.unpack_from('<Ih', d, o + 8)
        naux = d[o + 17]
        syms.append((sname, value, sec))
        i += 1 + naux
    for sname, value, sec in syms:
        if sname in (name, '_' + name) and sec > 0:
            code, rels = sects[sec - 1]
            ends = sorted(v for s, v, k in syms if k == sec and v > value)
            end = ends[0] if ends else len(code)
            return code[value:end], [r - value for r in rels if value <= r < end]
    raise SystemExit('%s not found in %s' % (name, obj))


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 2
    msvc = os.environ.get('MSVC_DIR')
    if not msvc or not os.path.exists(os.path.join(msvc, 'BIN', 'CL.EXE')):
        print('MSVC_DIR is not set to a Visual C++ 2.x folder (with BIN/CL.EXE): see docs/MATCHING.md')
        return 2
    if not shutil.which('wine') and os.name != 'nt':
        print('wine is not installed')
        return 2
    src, func = sys.argv[1], sys.argv[2]
    flags = sys.argv[3:] or DEFAULT_FLAGS
    out = os.path.join(ROOT, 'build', 'match')
    os.makedirs(out, exist_ok=True)
    obj = os.path.join(out, os.path.splitext(os.path.basename(src))[0] + '.obj')
    env = dict(os.environ, INCLUDE=os.path.join(msvc, 'INCLUDE'), LIB=os.path.join(msvc, 'LIB'),
               WINEDEBUG='-all')
    cmd = ([] if os.name == 'nt' else ['wine']) + [os.path.join(msvc, 'BIN', 'CL.EXE')] + flags + \
        ['/Fo' + obj, src]
    r = subprocess.run(cmd, env=env, capture_output=True, text=True)
    sys.stdout.write(r.stdout + r.stderr)
    if r.returncode:
        return 1
    mine, rels = coff_function(obj, func)
    import pe
    import eftool
    exe = pe.PE(eftool.game_file('ENDORF95.EXE'))
    addr = find_symbol(func)
    theirs = exe.read(addr, len(mine))
    skip = set()
    for r_ in rels:
        skip.update(range(r_, r_ + 4))
    diffs = [i for i in range(len(mine)) if i not in skip and mine[i] != theirs[i]]
    if not diffs:
        print('MATCH %s (%d bytes)' % (func, len(mine)))
        return 0
    print('DIFFER %s: %d of %d bytes, first at +0x%x' % (func, len(diffs), len(mine), diffs[0]))
    return 1


if __name__ == '__main__':
    sys.exit(main())
