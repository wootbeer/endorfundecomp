#!/usr/bin/env python3
"""Compile a C file with Visual C++ 2.x under Wine and compare its functions with ENDORF95.EXE.

    match.py FILE.c FUNCTION [cl flags...]    one function: MATCH, or the differences
    match.py FILE.c --all [cl flags...]       every function of the file: a line each
    match.py --status [cl flags...]           every file of src/game: decomp/match/STATUS.md

MSVC_DIR must point at your own Visual C++ 2.x (CL.EXE in MSVC_DIR/BIN). The functions'
addresses come from decomp/symbols.txt. Relocated fields (4-byte call/data operands) are
ignored when comparing, and so is the filler after a function's last instruction. The game's C
is compiled against the compiler's own SDK through decomp/match/include/win32.h. See
docs/MATCHING.md.
"""
import os
import shutil
import struct
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)

DEFAULT_FLAGS = ['/Ox']    # /O2 less /Gf /Gy: see docs/MATCHING.md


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


def symbols(all_kinds=False):
    out = {}
    for line in open(os.path.join(ROOT, 'decomp', 'symbols.txt')):
        parts = line.split()
        if len(parts) >= 3 and (parts[1] == 'func' or (all_kinds and parts[1] == 'data')):
            out[parts[2]] = int(parts[0], 16)
    return out


def own_label(by_number, si, sec, value, end):
    """A relocation to a label inside the function itself (a switch's jump-table entries, and
    the jump through the table): ('+', offset from the function's start), else None."""
    if si not in by_number:
        return None
    lname, lvalue, lsec, ltyp, lcls, _ = by_number[si]
    if lcls == 6 and lsec == sec and value <= lvalue < end:
        return ('+', lvalue - value)
    return None


def coff_functions(obj):
    """Every function in a COFF object: name -> (bytes, relocation offsets)."""
    d = open(obj, 'rb').read()
    nsect, = struct.unpack_from('<H', d, 2)
    symptr, nsym = struct.unpack_from('<II', d, 8)
    opt, = struct.unpack_from('<H', d, 16)
    strtab = symptr + nsym * 18
    sects = []
    for i in range(nsect):
        o = 20 + opt + 40 * i
        size, raw, rel, _, nrel = struct.unpack_from('<IIIIH', d, o + 16)
        flags, = struct.unpack_from('<I', d, o + 36)
        sects.append((d[raw:raw + size] if raw else b'', [struct.unpack_from('<IIH', d, rel + 10 * k)
                                                         for k in range(nrel)], flags))
    syms = []
    by_index = {}
    i = 0
    while i < nsym:
        o = symptr + 18 * i
        raw = d[o:o + 8]
        if raw[:4] == b'\0\0\0\0':
            off, = struct.unpack_from('<I', raw, 4)
            sname = d[strtab + off:d.index(b'\0', strtab + off)].decode()
        else:
            sname = raw.rstrip(b'\0').decode()
        value, sec, typ, cls = struct.unpack_from('<IhHB', d, o + 8)
        syms.append((sname, value, sec, typ, cls, i))
        # external symbols by their C names; statics and sections stay unresolved (None)
        by_index[i] = sname if cls == 2 else None
        i += 1 + d[o + 17]
    by_number = {s_[5]: s_ for s_ in syms}
    out = {}
    for sname, value, sec, typ, cls, _ in syms:
        if sec <= 0 or typ != 0x20 or not sects[sec - 1][2] & 0x20:
            continue
        code, rels, _ = sects[sec - 1]
        ends = sorted(v for s_, v, k, t, c, _ in syms if k == sec and v > value and t == 0x20)
        end = ends[0] if ends else len(code)
        name = (sname[1:] if sname.startswith('_') else sname).split('@')[0]   # stdcall: _name@n
        out[name] = (code[value:end], [(r - value, own_label(by_number, si, sec, value, end)
                                        or by_index.get(si), t) for r, si, t in rels
                                       if value <= r < end])
    return out


def trim_filler(code):
    """The function without the alignment filler cl puts after it (int 3 or lea/mov no-ops)."""
    fillers = [b'\xcc', b'\x90', b'\x8b\xc0', b'\x8d\x49\x00', b'\x8d\x64\x24\x00',
               b'\x8d\xa4\x24\x00\x00\x00\x00', b'\x8d\x9b\x00\x00\x00\x00',
               b'\x05\x00\x00\x00\x00', b'\x8d\x49\x00']
    changed = True
    while changed:
        changed = False
        for f in fillers:
            if len(code) > len(f) and code.endswith(f):
                code = code[:-len(f)]
                changed = True
    return code


def winpath(p):
    return p if os.name == 'nt' else 'Z:' + os.path.abspath(p).replace('/', '\\')


def compile_c(src, flags):
    msvc = os.environ.get('MSVC_DIR')
    if not msvc:
        raise SystemExit('MSVC_DIR is not set to a Visual C++ 2.x folder: see docs/MATCHING.md')
    bin_dir = os.path.join(msvc, 'BIN') if os.path.exists(os.path.join(msvc, 'BIN')) else \
        os.path.join(msvc, 'MSVC20', 'BIN')
    base = os.path.dirname(bin_dir)
    if not os.path.exists(os.path.join(bin_dir, 'CL.EXE')):
        raise SystemExit('no CL.EXE in %s: see docs/MATCHING.md' % bin_dir)
    if os.name != 'nt' and not shutil.which('wine'):
        raise SystemExit('wine is not installed')
    out = os.path.join(ROOT, 'build', 'match')
    os.makedirs(out, exist_ok=True)
    obj = os.path.join(out, os.path.splitext(os.path.basename(src))[0] + '.obj')
    if os.path.exists(obj):
        os.remove(obj)
    include = ';'.join(winpath(p) for p in (os.path.join(ROOT, 'decomp', 'match', 'include'),
                                             os.path.join(base, 'INCLUDE')))
    # Wine 9.0 crashes at start when TMPDIR is set: run it with a small environment
    env = {'PATH': os.environ.get('PATH', '/usr/bin:/bin'), 'HOME': os.environ.get('HOME', '/'),
           'WINEDEBUG': '-all', 'INCLUDE': include, 'LIB': winpath(os.path.join(base, 'LIB'))}
    for k in ('WINEPREFIX', 'DISPLAY'):
        if k in os.environ:
            env[k] = os.environ[k]
    if os.name == 'nt':
        env = dict(os.environ, INCLUDE=include)
    cmd = ([] if os.name == 'nt' else ['wine']) + [os.path.join(bin_dir, 'CL.EXE'), '/c', '/nologo'] + \
        flags + ['/I' + winpath(os.path.join(ROOT, 'src', 'game')), '/Fo' + winpath(obj), winpath(src)]
    r = subprocess.run(cmd, env=env, capture_output=True, text=True)
    text = '\n'.join(l for l in (r.stdout + r.stderr).splitlines()
                     if l.strip() and l.strip() != os.path.basename(src) and
                     not l.strip().endswith('\\' + os.path.basename(src)))
    if r.returncode or not os.path.exists(obj):
        raise SystemExit(text or 'cl failed')
    return obj, text


def c_name(sym):
    """A COFF symbol's C name: _name, _name@n (stdcall), __imp__name@n."""
    imp = sym.startswith('__imp_')
    if imp:
        sym = sym[6:]
    if sym.startswith('_'):
        sym = sym[1:]
    return sym.split('@')[0], imp


def check_reloc(exe, syms, addr, mine, off, sym, typ):
    """Whether a relocated field holds what the object's relocation says: True, False, or None
    when the target cannot be known (statics, string literals, the C library)."""
    if sym is None:
        return None
    if isinstance(sym, tuple):   # a label in the function: the same place in the EXE's copy
        target = sym[1] + struct.unpack_from('<i', mine, off)[0]
        have, = struct.unpack('<I', exe.read(addr + off, 4))
        return have == (addr + target) & 0xffffffff if typ == 6 else None
    name, imp = c_name(sym)
    addend, = struct.unpack_from('<i', mine, off)
    have, = struct.unpack('<I', exe.read(addr + off, 4))
    if imp:
        return exe.imports.get(have, (None, None))[1] == name if typ == 6 else None
    if name not in syms:
        return None
    if typ == 6:      # DIR32: the address, or (a function's) its incremental linker's jmp thunk
        if have == (syms[name] + addend) & 0xffffffff:
            return True
        if addend == 0 and exe.read(have, 1) == b'\xe9':
            return (have + 5 + struct.unpack('<i', exe.read(have + 1, 4))[0]) & 0xffffffff == syms[name]
        return False
    if typ == 0x14:   # REL32: through the incremental linker's jmp thunk, or straight
        dest = (addr + off + 4 + struct.unpack('<i', exe.read(addr + off, 4))[0]) & 0xffffffff
        if dest == syms[name]:
            return True
        if exe.read(dest, 1) == b'\xe9':
            return (dest + 5 + struct.unpack('<i', exe.read(dest + 1, 4))[0]) & 0xffffffff == syms[name]
        return False
    return None


def compare(exe, syms, addr, mine, rels, theirs):
    """The differing byte offsets (relocated fields: when their targets differ), and the number
    of relocated fields that could not be checked."""
    skip = set()
    bad = []
    unknown = 0
    for off, sym, typ in rels:
        skip.update(range(off, off + 4))
        ok = check_reloc(exe, syms, addr, mine, off, sym, typ)
        if ok is None:
            unknown += 1
        elif not ok:
            bad.append(off)
    return sorted(bad + [i for i in range(len(mine)) if i not in skip and mine[i] != theirs[i]]), unknown


def disasm(code, addr):
    try:
        import capstone
    except ImportError:
        return ['%08x: %s' % (addr, code.hex())]
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    return ['%08x: %-24s %s %s' % (i.address, i.bytes.hex(), i.mnemonic, i.op_str)
            for i in md.disasm(code, addr)]


def shape(mine, theirs, addr):
    """', same instructions' when the two differ only in operands (registers, offsets): the
    same mnemonics in the same order."""
    try:
        import capstone
    except ImportError:
        return ''
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    a = [i.mnemonic for i in md.disasm(mine, addr)]
    b = [i.mnemonic for i in md.disasm(theirs, addr)]
    return ', same instructions' if a == b else ''


def match_file(exe, src, flags, func='--all', quiet=False):
    """Compile src and compare its functions: [(address, name, size, unchecked relocations)]
    of those that match, and the number compared."""
    obj, text = compile_c(src, flags)
    syms = symbols(all_kinds=True)
    funcs = coff_functions(obj)
    fsyms = symbols()
    names = sorted((n for n in funcs if n in fsyms), key=lambda n: syms[n]) if func == '--all' else [func]
    matched = []
    for name in names:
        if name not in funcs:
            raise SystemExit('%s not found in %s' % (name, obj))
        if name not in syms:
            raise SystemExit('%s is not in decomp/symbols.txt' % name)
        code, rels = funcs[name]
        mine = trim_filler(code)
        theirs = exe.read(syms[name], len(mine))
        diffs, unknown = compare(exe, syms, syms[name], mine, rels, theirs)
        if not diffs:
            matched.append((syms[name], name, len(mine), unknown))
            if not quiet:
                print('MATCH  0x%08x %s (%d bytes%s)' % (syms[name], name, len(mine),
                      ', %d relocated fields not checkable' % unknown if unknown else ''))
            continue
        if quiet:
            continue
        print('DIFFER 0x%08x %s: %d of %d bytes, first at +0x%x%s' % (
            syms[name], name, len(diffs), len(mine), diffs[0], shape(mine, theirs, syms[name])))
        if func != '--all':
            a, b = disasm(mine, syms[name]), disasm(theirs, syms[name])
            for k in range(max(len(a), len(b))):
                l = a[k] if k < len(a) else ''
                rgt = b[k] if k < len(b) else ''
                print('%s %-60s | %s' % (' ' if l.split(':')[1:] == rgt.split(':')[1:] else '*', l, rgt))
    return matched, len(names)


def write_status(exe, flags):
    files = sorted(f for f in os.listdir(os.path.join(ROOT, 'src', 'game')) if f.endswith('.c'))
    rows, done, total = [], [], 0
    for f in files:
        try:
            matched, n = match_file(exe, os.path.join(ROOT, 'src', 'game', f), flags, quiet=True)
        except SystemExit as e:
            print('%s: %s' % (f, str(e).splitlines()[-1] if str(e) else 'failed'))
            continue
        print('%s: %d of %d' % (f, len(matched), n))
        rows.append((f, len(matched), n))
        done += matched
        total += n
    done.sort()
    out = ['Verified matches', '================', '',
           'Written by `decomp/tools/match.py --status` (do not edit). Each function below was '
           'compiled from',
           'the C in `src/game` by Visual C++ 2.0 (CL 9.00) with `%s` and compared by the tool with'
           % ' '.join(flags),
           'ENDORF95.EXE: every byte the same, and every relocated field pointing at the same '
           'function,',
           'global or import, except fields whose target the tool cannot know (statics, string '
           'literals,',
           'the C library), which are counted. See docs/MATCHING.md.', '',
           '**%d of %d functions match.**' % (len(done), total), '',
           '| File | Matching | Functions |', '|---|---|---|']
    out += ['| %s | %d | %d |' % r for r in rows]
    out += ['', '| Address | Function | Bytes | Unchecked fields |', '|---|---|---|---|']
    out += ['| 0x%08x | `%s` | %d | %s |' % (a, n, size, u or '') for a, n, size, u in done]
    path = os.path.join(ROOT, 'decomp', 'match', 'STATUS.md')
    open(path, 'w').write('\n'.join(out) + '\n')
    print('%d of %d functions match; written to %s' % (len(done), total, path))


def main():
    import pe
    import eftool
    if len(sys.argv) >= 2 and sys.argv[1] == '--status':
        exe = pe.PE(eftool.game_file('ENDORF95.EXE'))
        write_status(exe, sys.argv[2:] or DEFAULT_FLAGS)
        return 0
    if len(sys.argv) < 3:
        print(__doc__)
        return 2
    src, func = sys.argv[1], sys.argv[2]
    flags = sys.argv[3:] or DEFAULT_FLAGS
    exe = pe.PE(eftool.game_file('ENDORF95.EXE'))
    matched, n = match_file(exe, src, flags, func)
    if func == '--all':
        print('%d of %d functions match' % (len(matched), n))
    return 0 if len(matched) == n else 1


if __name__ == '__main__':
    sys.exit(main())
