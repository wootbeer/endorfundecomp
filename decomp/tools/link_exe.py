#!/usr/bin/env python3
"""Build a whole ENDORF95.EXE from the C with Visual C++ 2.0 (CL 9.00, LINK 2.50) under Wine.

    MSVC_DIR=/path/to/msvc20 python3 decomp/tools/link_exe.py [--no-compile]

Compiles every file of src/game with the matching flags (as match.py does), in the order of
the original's objects, and links them incrementally, as the original was, with LIBC.LIB and
the system libraries, into build/match/endorf95.exe. Then compare it with
decomp/tools/pe_compare.py.

Made at build time in build/match (nothing from the game is written into the repository):
- exports.def: the EXE exports nine window and dialog procedures under their WindowsMAKER
  names; the names come from your EXE's export table, the C functions from decomp/symbols.txt.
- pending.c: the globals that no C file defines yet (as src/sys/gen_pending.c for the port).
- FILE_data.obj: the initialised tables marked EXE_DATA in FILE.c, with your EXE's bytes, in a
  .data section linked after FILE.obj (the C only declares them, so they would be zero, in
  .bss). Pointers in them get relocations to the functions and globals they point at.
- endorf95.res: your EXE's resources, for the linker (it runs CVTRES on it).
"""
import bisect
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(__file__))
import pe        # noqa: E402
import eftool    # noqa: E402
import match     # noqa: E402

ROOT = match.ROOT
OUT = os.path.join(ROOT, 'build', 'match')
FLAGS = match.DEFAULT_FLAGS
LIBS = ['libc.lib', 'kernel32.lib', 'user32.lib', 'gdi32.lib', 'comdlg32.lib', 'winmm.lib']


def object_order():
    """The C files in the order of their code in the original (from decomp/symbols.txt)."""
    first = {}
    for line in open(os.path.join(ROOT, 'decomp', 'symbols.txt')):
        p = line.split()
        if len(p) >= 4 and p[1] == 'func':
            first.setdefault(p[3], int(p[0], 16))
    return [f for f, _ in sorted(first.items(), key=lambda x: x[1])]


def common_sizes(objs):
    """The sizes of the uninitialised (COMMON) globals of the objects: C name -> bytes."""
    out = {}
    for path in objs:
        d = open(path, 'rb').read()
        symptr, nsym = struct.unpack_from('<II', d, 8)
        strtab = symptr + nsym * 18
        i = 0
        while i < nsym:
            o = symptr + 18 * i
            raw = d[o:o + 8]
            if raw[:4] == b'\0\0\0\0':
                off, = struct.unpack_from('<I', raw, 4)
                name = d[strtab + off:d.index(b'\0', strtab + off)].decode()
            else:
                name = raw.rstrip(b'\0').decode()
            value, sec, _, cls = struct.unpack_from('<IhHB', d, o + 8)
            if sec == 0 and cls == 2 and value:
                out[name] = max(out.get(name, 0), value)
            i += 1 + d[o + 17]
    return out


def coff_data_object(path, items, relocs):
    """Write a COFF object with one .data section. items: (bytes, [(symbol, offset)]);
    relocs: [(offset, symbol)], all DIR32."""
    data, syms = items
    names = sorted({s for s, _ in syms} | {s for _, s in relocs})
    index = {n: k + 1 for k, n in enumerate(names)}     # symbol 0 is the section
    strtab = b''
    symtab = b''

    def name_field(n):
        nonlocal strtab
        b = n.encode()
        if len(b) <= 8:
            return b.ljust(8, b'\0')
        off = 4 + len(strtab)
        strtab += b + b'\0'
        return struct.pack('<II', 0, off)
    defined = dict(syms)
    symtab += name_field('.data') + struct.pack('<IhHBB', 0, 1, 0, 3, 0)
    for n in names:
        if n in defined:
            symtab += name_field(n) + struct.pack('<IhHBB', defined[n], 1, 0, 2, 0)
        else:
            symtab += name_field(n) + struct.pack('<IhHBB', 0, 0, 0, 2, 0)
    rel = b''.join(struct.pack('<IIH', off, index[n], 6) for off, n in sorted(relocs))
    hdr_size = 20 + 40
    raw_at = hdr_size
    rel_at = raw_at + len(data)
    sym_at = rel_at + len(rel)
    head = struct.pack('<HHIIIHH', 0x14c, 1, 0, sym_at, 1 + len(names), 0, 0)
    sect = b'.data\0\0\0' + struct.pack('<IIIIIIHHI', 0, 0, len(data), raw_at, rel_at if rel else 0,
                                          0, len(relocs), 0, 0xC0300040)
    open(path, 'wb').write(head + sect + data + rel + symtab + struct.pack('<I', 4 + len(strtab)) + strtab)


def write_exe_data(exe, files):
    """FILE_data.obj for each C file with EXE_DATA tables in .data; their object names."""
    src = open(os.path.join(ROOT, 'src', 'sys', 'gen_exe_data.c')).read()
    tables = re.findall(r'\{0x([0-9a-f]{8}), &(\w+), sizeof \w+\}, /\* (\w+\.c) \*/', src)
    sizes = common_sizes([os.path.join(OUT, os.path.splitext(f)[0] + '.obj') for f in files])
    data = next(s for s in exe.sections if s.name == '.data')
    funcs = match.symbols()
    allsyms = sorted((a, n) for n, a in match.symbols(all_kinds=True).items())
    addrs = [a for a, _ in allsyms]

    def target(v):
        if 0x401000 <= v < 0x401b59 and exe.read(v, 1) == b'\xe9':      # through the ILT
            v = (v + 5 + int.from_bytes(exe.read(v + 1, 4), 'little', signed=True)) & 0xffffffff
            return next((('_' + n, 0) for n, a in funcs.items() if a == v), None)
        k = bisect.bisect_right(addrs, v) - 1
        if k >= 0 and v - addrs[k] < 0x10000:
            return '_' + allsyms[k][1], v - addrs[k]
        return None
    out, unresolved = [], 0
    by_file = {}
    for addr, name, f in tables:
        a = int(addr, 16)
        if not data.va <= a < data.va + len(data.raw):
            continue
        size = sizes.get('_' + name)
        if not size:
            continue
        by_file.setdefault(f, []).append((a, name, size))
    for f, items in by_file.items():
        blob, syms, rels = bytearray(), [], []
        for a, name, size in sorted(items):
            while len(blob) % 4:
                blob.append(0)
            at = len(blob)
            syms.append(('_' + name, at))
            blob += exe.read(a, size)
            for r in sorted(x for x in exe.relocs if a <= x < a + size):
                t = target(exe.u32(r))
                if t is None:
                    unresolved += 1
                    continue
                sym, addend = t
                struct.pack_into('<I', blob, at + r - a, addend)
                rels.append((at + r - a, sym))
        obj = os.path.splitext(f)[0] + '_data.obj'
        coff_data_object(os.path.join(OUT, obj), (bytes(blob), syms), rels)
        out.append((f, obj))
    if unresolved:
        print('EXE_DATA: %d pointers to things without a name left as they are' % unresolved)
    return dict(out)


def write_res(exe):
    """endorf95.res from the EXE's resource tree."""
    codes = {v: k for k, v in pe.RES_TYPES.items()}

    def ident(x):
        if isinstance(x, int):
            return struct.pack('<HH', 0xffff, x)
        return x.encode('utf-16le') + b'\0\0'
    out = bytearray(struct.pack('<IIHHHHIHHII', 0, 32, 0xffff, 0, 0xffff, 0, 0, 0, 0, 0, 0))
    for typ, name, lang, data in exe.resources():
        head = ident(codes.get(typ, typ)) + ident(name)
        if len(head) % 4:
            head += b'\0' * (4 - len(head) % 4)
        head += struct.pack('<IHHII', 0, 0x1030, lang, 0, 0)
        out += struct.pack('<II', len(data), 8 + len(head)) + head + data
        while len(out) % 4:
            out.append(0)
    open(os.path.join(OUT, 'endorf95.res'), 'wb').write(out)
    return 'endorf95.res'


def write_def(exe):
    syms = {a: n for n, a in match.symbols().items()}
    lines = ['EXPORTS']
    for addr, (name, ordinal) in sorted(exe.exports.items(), key=lambda x: x[1][1]):
        code = exe.read(addr, 5)
        if code[:1] == b'\xe9':       # through the incremental linker's jmp
            addr = (addr + 5 + int.from_bytes(code[1:], 'little', signed=True)) & 0xffffffff
        if addr not in syms:
            raise SystemExit('export %s: no C function at 0x%08x' % (name, addr))
        lines.append('    %s=%s @%d' % (name, syms[addr], ordinal))
    open(os.path.join(OUT, 'exports.def'), 'w').write('\n'.join(lines) + '\n')


def write_pending():
    src = open(os.path.join(ROOT, 'src', 'sys', 'gen_pending.c')).read()
    decls = [l for l in src.splitlines() if re.match(r'^[A-Za-z_][\w \*]*\b(g|sub)_[0-9a-f]+\b.*;$', l)]
    path = os.path.join(OUT, 'pending.c')
    open(path, 'w').write('/* made by decomp/tools/link_exe.py */\n' + '\n'.join(decls) + '\n')
    return path


def run(tool, args):
    msvc = os.environ['MSVC_DIR']
    bin_dir = os.path.join(msvc, 'BIN') if os.path.exists(os.path.join(msvc, 'BIN')) else \
        os.path.join(msvc, 'MSVC20', 'BIN')
    base = os.path.dirname(bin_dir)
    env = {'PATH': os.environ.get('PATH', '/usr/bin:/bin'), 'HOME': os.environ.get('HOME', '/'),
           'WINEDEBUG': '-all', 'LIB': match.winpath(os.path.join(base, 'LIB'))}
    for k in ('WINEPREFIX', 'DISPLAY'):
        if k in os.environ:
            env[k] = os.environ[k]
    if os.name == 'nt':
        env = dict(os.environ, LIB=env['LIB'])
    cmd = ([] if os.name == 'nt' else ['wine']) + [os.path.join(bin_dir, tool)] + args
    return subprocess.run(cmd, env=env, cwd=OUT, capture_output=True, text=True)


def main():
    if not os.environ.get('MSVC_DIR'):
        raise SystemExit('MSVC_DIR is not set to a Visual C++ 2.x folder: see docs/MATCHING.md')
    os.makedirs(OUT, exist_ok=True)
    exe = pe.PE(eftool.game_file('ENDORF95.EXE'))
    files = object_order()
    if '--no-compile' not in sys.argv:
        for f in files:
            match.compile_c(os.path.join(ROOT, 'src', 'game', f), FLAGS)
        match.compile_c(write_pending(), FLAGS)
    write_def(exe)
    for f in ('endorf95.exe', 'endorf95.ilk'):
        if os.path.exists(os.path.join(OUT, f)):
            os.remove(os.path.join(OUT, f))
    data_objs = write_exe_data(exe, files)
    objs = []
    for f in files:
        objs.append(os.path.splitext(f)[0] + '.obj')
        if f in data_objs:
            objs.append(data_objs[f])
    objs.append('pending.obj')
    objs.append(write_res(exe))
    r = run('LINK.EXE', ['/nologo', '/incremental:yes', '/subsystem:windows', '/def:exports.def',
                         '/out:endorf95.exe'] + objs + LIBS)
    text = '\n'.join(l for l in (r.stdout + r.stderr).splitlines() if 'Creating library' not in l
                     and 'performing full link' not in l)
    if r.returncode:
        raise SystemExit(text or 'link failed')
    if text:
        print(text)
    print('linked build/match/endorf95.exe from %d objects; compare with\n'
          '  python3 decomp/tools/pe_compare.py gamefiles/ENDORF95.EXE build/match/endorf95.exe'
          % len(objs))
    return 0


if __name__ == '__main__':
    sys.exit(main())
