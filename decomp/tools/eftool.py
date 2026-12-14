#!/usr/bin/env python3
"""Endorfun decomp tool.

  eftool.py check              check the game files against the known SHA-1s
  eftool.py funcs              find every function in ENDORF95.EXE -> decomp/functions.txt
  eftool.py list [-b] [ADDR|NAME...]  annotated disassembly -> build/endorf95.lst (or the functions
                               named to stdout, -b with their bytes)
  eftool.py res                extract the resources -> build/res/
  eftool.py strings            strings in .data and .rdata with their addresses
  eftool.py xref ADDR          every instruction that refers to ADDR (a global or a function)

The game files are looked for in $ENDORFUN_DIR, then gamefiles/ in the repository.
Needs Python 3 and capstone (pip install capstone) for funcs, list and xref.
"""
import hashlib
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..'))
sys.path.insert(0, HERE)
from pe import PE  # noqa: E402

GAME_FILES = {
    'ENDORF95.EXE': '24262a44ea1ab6dca1808834865c2341eee74fdc',
    'ENDORFUN.EXE': 'dc2f433b8707e96844ffd8e4231deef035ba0f47',
}
FUNCS = os.path.join(ROOT, 'decomp', 'functions.txt')
SYMS = os.path.join(ROOT, 'decomp', 'symbols.txt')
BUILD = os.path.join(ROOT, 'build')

# The incremental-link thunk table (ILT) at the start of .text: one `jmp func` per function
ILT_START, ILT_END = 0x401000, 0x401b59
# The Microsoft C run-time (LIBC.LIB) starts here; everything before it is the game
CRT_START = 0x41e9c0


def game_dir():
    for d in (os.environ.get('ENDORFUN_DIR'), os.path.join(ROOT, 'gamefiles')):
        if d and os.path.isdir(d):
            return d
    sys.exit('game files not found: set ENDORFUN_DIR or put them in gamefiles/')


def game_file(name):
    d = game_dir()
    for f in os.listdir(d):
        if f.upper() == name:
            return os.path.join(d, f)
    sys.exit(f'{name} not found in {d}')


def load_pe():
    return PE(game_file('ENDORF95.EXE'))


def cmd_check(_):
    d = game_dir()
    present = {f.upper(): os.path.join(d, f) for f in os.listdir(d)}
    bad = 0
    for name, sha in GAME_FILES.items():
        if name not in present:
            print(f'{name:12} missing')
            bad += 1
            continue
        got = hashlib.sha1(open(present[name], 'rb').read()).hexdigest()
        print(f'{name:12} {"ok" if got == sha else "DIFFERENT " + got}')
        bad += got != sha
    sys.exit(1 if bad else 0)


def disasm():
    import capstone
    return capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def load_symbols():
    sym = {}
    if os.path.exists(SYMS):
        for line in open(SYMS):
            line = line.split('#')[0].split()
            if len(line) >= 3 and line[1] in ('func', 'data'):
                sym[int(line[0], 16)] = line[2]
            elif len(line) >= 2:
                sym[int(line[0], 16)] = line[1]
    return sym


# --- functions --------------------------------------------------------------------------

# Filler the compiler puts between functions to align them to 16 bytes
FILLERS = [b'\x8d\xa4\x24\x00\x00\x00\x00', b'\x8d\x9b\x00\x00\x00\x00', b'\x8d\x64\x24\x00',
           b'\x8d\x49\x00', b'\x8b\xc0', b'\x8b\xff', b'\x90', b'\xcc', b'\x05\x00\x00\x00\x00',
           b'\x00']

# reached only through tables the finder doesn't follow: found by hand
EXTRA_FUNCS = []


def ilt_target(pe, a):
    if ILT_START <= a < ILT_END:
        b = pe.read(a, 5)
        if b[0] == 0xe9:
            return (a + 5 + struct.unpack('<i', b[1:])[0]) & 0xffffffff
    return a


def _imm_refs(op):
    """Immediate values in an operand string, leaving out those inside [ ] (memory operands)."""
    return [int(m, 16) for m in re.findall(r'0x([0-9a-f]{6})\b', re.sub(r'\[[^]]*\]', '', op))]


def _walk(pe, md, f, lo, hi):
    """Disassemble the function at f, staying inside [lo, hi). Returns (covered end, calls,
    jumps out of the range, jump tables)."""
    todo, vis, end, calls, outs, tables = [f], set(), f, set(), set(), []
    while todo:
        a = todo.pop()
        if a in vis:
            continue
        if not (lo <= a < hi):
            outs.add(a)
            continue
        for ins in md.disasm(pe.read(a, 16), a, count=1):
            vis.add(a)
            end = max(end, a + ins.size)
            m, op = ins.mnemonic, ins.op_str
            if m == 'call' and op.startswith('0x'):
                calls.add(ilt_target(pe, int(op, 16)))
            elif m.startswith('j') and op.startswith('0x'):
                tg = int(op, 16)
                if ILT_START <= tg < ILT_END:
                    calls.add(ilt_target(pe, tg))       # tail call through the ILT
                else:
                    todo.append(tg)
            elif m == 'jmp' and '*4 + 0x' in op:         # switch: jmp dword ptr [reg*4 + table]
                tb = int(op.split('+ 0x')[1].rstrip(']'), 16)
                k = 0
                while tb + 4 * k in pe.relocs and lo <= pe.u32(tb + 4 * k) < hi:
                    todo.append(pe.u32(tb + 4 * k))
                    k += 1
                tables.append((tb, k))
                end = max(end, tb + 4 * k) if tb >= a else end
            elif m == 'mov' and re.search(r'byte ptr \[\w+ \+ 0x', op) and \
                    any(r in pe.relocs for r in range(a, a + ins.size)):   # switch index table
                tb = int(re.search(r'byte ptr \[\w+ \+ 0x([0-9a-f]+)\]', op).group(1), 16)
                if lo <= tb < hi:
                    tables.append((tb, -1))
            elif m in ('push', 'mov') and any(r in pe.relocs for r in range(a, a + ins.size)):
                for v in _imm_refs(op):                  # address of a function: a callback
                    if pe.section(v) and pe.section(v).is_code:
                        calls.add(ilt_target(pe, v))
            if m not in ('ret', 'jmp', 'int3', 'hlt'):
                todo.append(a + ins.size)
    return end, calls, outs, tables


def find_functions(pe):
    """Every function start, from the entry points, the ILT, function pointers in data and
    the calls between functions. Returns {start: (end of its code, [jump tables])}."""
    t = pe.sect('.text')
    t0, t1 = t.va, t.va + len(t.raw)
    md = disasm()
    starts = {pe.entry} | set(pe.exports) | set(EXTRA_FUNCS)
    for a in range(ILT_START, ILT_END, 5):
        starts.add(ilt_target(pe, a))
    for r in pe.relocs:                     # function pointers in data
        v = pe.u32(r)
        if t0 <= v < t1 and not (t0 <= r < t1):
            starts.add(ilt_target(pe, v))
    starts = {s for s in starts if ILT_END <= s < t1}
    while True:
        order = sorted(starts)
        new, funcs = set(), {}
        for i, f in enumerate(order):
            hi = order[i + 1] if i + 1 < len(order) else t1
            end, calls, outs, tables = _walk(pe, md, f, f, hi)
            funcs[f] = (end, tables)
            new |= {c for c in calls | outs if ILT_END <= c < t1}
            # the run-time has library functions nothing calls: whatever follows a function
            # (after the filler) is the next one
            if f >= CRT_START and not any(k < 0 for _, k in tables):
                g = skip_filler(pe, end, hi)
                if g < hi:
                    new.add(g)
        if new <= starts:
            return funcs
        starts |= new


def skip_filler(pe, a, limit):
    while a < limit:
        for f in FILLERS:
            if pe.read(a, len(f)) == f:
                a += len(f)
                break
        else:
            break
    return a


def cmd_funcs(_):
    pe = load_pe()
    funcs = find_functions(pe)
    sym = load_symbols()
    t = pe.sect('.text')
    t1 = t.va + len(t.raw)
    addrs = sorted(funcs)
    with open(FUNCS, 'w') as f:
        f.write('# Every function of ENDORF95.EXE, found by eftool.py funcs\n')
        f.write('# address  size  part  name (from symbols.txt)\n')
        f.write('# part: game = the game (src/game), crt = the Microsoft C run-time (LIBC.LIB, not converted)\n')
        gaps = 0
        for i, a in enumerate(addrs):
            nxt = addrs[i + 1] if i + 1 < len(addrs) else t1
            end = funcs[a][0]
            # the function's bytes run to the next function, less the alignment filler
            real = max(end, a)
            bytetabs = [tb for tb, k in funcs[a][1] if k < 0 and tb >= real]
            if bytetabs:
                real = nxt              # a byte table runs from its start to the filler
            if skip_filler(pe, real, nxt) != nxt:
                gaps += 1
                real = nxt
            part = 'crt' if a >= CRT_START else 'game'
            f.write(f'{a:08x} {real - a:5x}  {part:4}  {sym.get(a, "")}\n'.rstrip() + '\n')
    ng = sum(1 for a in addrs if a < CRT_START)
    print(f'{len(addrs)} functions ({ng} game, {len(addrs) - ng} crt), {gaps} with unexplained bytes after them -> {FUNCS}')


def read_functions():
    out = []
    for line in open(FUNCS):
        line = line.split('#')[0].split()
        if line:
            out.append((int(line[0], 16), int(line[1], 16), line[2]))
    return out


# --- listing ----------------------------------------------------------------------------

def make_lister(pe, show_bytes=True):
    sym = load_symbols()
    fs = {a: s for a, s, _ in read_functions()}

    def name(a):
        a = ilt_target(pe, a)
        if a in sym:
            return sym[a]
        if a in fs:
            return f'sub_{a:06x}'
        return None

    def dstr(a):
        s = pe.section(a)
        if not s or s.name not in ('.data', '.rdata'):
            return None
        b = pe.cstr(a, 120)
        if b and len(b) >= 2 and all(32 <= c < 127 or c in (9, 10, 13) for c in b):
            return repr(b.decode())
        return None

    md = disasm()

    def lines(a, b):
        for ins in md.disasm(pe.read(a, b - a), a):
            ann = []
            op = ins.op_str
            for mm in re.finditer(r'0x([0-9a-f]{6,8})\b', op):
                v = int(mm.group(1), 16)
                if v in pe.imports:
                    ann.append('.'.join(pe.imports[v]))
                    continue
                n = name(v)
                if n:
                    ann.append('-> ' + n)
                    continue
                if v in sym:
                    ann.append(sym[v])
                s = dstr(v)
                if s:
                    ann.append(s)
            op = op.replace('dword ptr ', 'd ').replace('word ptr ', 'w ').replace('byte ptr ', 'b ').replace('qword ptr ', 'q ')
            bts = f'{ins.bytes.hex():16} ' if show_bytes else ''
            yield f'{ins.address:06x}  {bts}{ins.mnemonic:6} {op}' + ('   ; ' + ' '.join(ann) if ann else '')
    return name, lines


def cmd_list(args):
    pe = load_pe()
    fs = read_functions()
    out = sys.stdout
    want = None
    show = '-b' in args or not [x for x in args if x != '-b']
    args = [x for x in args if x != '-b']
    name, lines = make_lister(pe, show)
    if args:
        sym = {v: k for k, v in load_symbols().items()}
        want = {sym.get(x) or int(x, 16) for x in args}
    else:
        os.makedirs(BUILD, exist_ok=True)
        out = open(os.path.join(BUILD, 'endorf95.lst'), 'w')
    for a, size, part in fs:
        if want is not None and a not in want:
            continue
        out.write(f'\n;================ {name(a)}  ({a:08x}, {size} bytes, {part})\n')
        for line in lines(a, a + size):
            out.write(line + '\n')
    if not args:
        print(f'-> {out.name}')


def cmd_xref(args):
    pe = load_pe()
    want = int(args[0], 16)
    fs = read_functions()
    md = disasm()
    name, _ = make_lister(pe)
    ilts = {a for a in range(ILT_START, ILT_END, 5) if ilt_target(pe, a) == want}
    pat = re.compile('|'.join(f'0x{v:x}\\b' for v in {want} | ilts))
    for a, size, _ in fs:
        for ins in md.disasm(pe.read(a, size), a):
            if pat.search(ins.op_str):
                print(f'{ins.address:08x} in {name(a)}: {ins.mnemonic} {ins.op_str}')


# --- resources --------------------------------------------------------------------------

def cmd_res(_):
    pe = load_pe()
    out = os.path.join(BUILD, 'res')
    os.makedirs(out, exist_ok=True)
    for t, n, lang, b in pe.resources():
        base = os.path.join(out, f'{t}_{n}')
        with open(base + '.bin', 'wb') as f:
            f.write(b)
        if t == 'DIALOG':
            with open(base + '.txt', 'w') as f:
                f.write(dump_dialog(b))
        if t == 'MENU':
            with open(base + '.txt', 'w') as f:
                f.write(dump_menu(b))
        if t == 'STRING':
            with open(base + '.txt', 'w') as f:
                f.write(dump_strings(b, n))
    print(f'-> {out}')


def _wstr(b, p):
    e = p
    while b[e:e + 2] != b'\0\0':
        e += 2
    return b[p:e].decode('utf-16le'), e + 2


def _id_or_wstr(b, p):
    if b[p:p + 2] == b'\xff\xff':
        return struct.unpack_from('<H', b, p + 2)[0], p + 4
    return _wstr(b, p)


def _align4(p):
    return (p + 3) & ~3


def dump_dialog(b):
    style, exstyle, n, x, y, w, h = struct.unpack_from('<IIHhhhh', b, 0)
    p = 18
    menu, p = _id_or_wstr(b, p)
    cls, p = _id_or_wstr(b, p)
    cap, p = _wstr(b, p)
    out = [f'DIALOG {x},{y},{w},{h} style={style:#x} ex={exstyle:#x} menu={menu!r} class={cls!r} caption={cap!r}']
    if style & 0x40:
        pt = struct.unpack_from('<H', b, p)[0]
        face, p = _wstr(b, p + 2)
        out.append(f'FONT {pt} {face}')
    for _ in range(n):
        p = _align4(p)
        st, ex, x, y, w, h, cid = struct.unpack_from('<IIhhhhH', b, p)
        p += 18
        klass, p = _id_or_wstr(b, p)
        if isinstance(klass, int):
            klass = {0x80: 'BUTTON', 0x81: 'EDIT', 0x82: 'STATIC', 0x83: 'LISTBOX', 0x84: 'SCROLLBAR',
                     0x85: 'COMBOBOX'}.get(klass, hex(klass))
        text, p = _id_or_wstr(b, p)
        extra = struct.unpack_from('<H', b, p)[0]
        p += 2 + extra
        out.append(f'  {klass:10} id={cid:<5} {x},{y},{w},{h} style={st:#x} {text!r}')
    return '\n'.join(out) + '\n'


def dump_menu(b):
    out = []

    def items(p, depth):
        while True:
            fl = struct.unpack_from('<H', b, p)[0]
            p += 2
            if fl & 0x10:
                text, p = _wstr(b, p)
                out.append('  ' * depth + f'POPUP {text!r}')
                p = items(p, depth + 1)
            else:
                mid = struct.unpack_from('<H', b, p)[0]
                text, p = _wstr(b, p + 2)
                out.append('  ' * depth + (f'ITEM {mid} {text!r}' if text or mid else 'SEPARATOR')
                           + (f' flags={fl & ~0x80:#x}' if fl & ~0x80 else ''))
            if fl & 0x80:
                return p
    items(4, 0)
    return '\n'.join(out) + '\n'


def dump_strings(b, block):
    out, p = [], 0
    for i in range(16):
        n = struct.unpack_from('<H', b, p)[0]
        s = b[p + 2:p + 2 + 2 * n].decode('utf-16le')
        p += 2 + 2 * n
        if n:
            out.append(f'{(block - 1) * 16 + i:5} {s!r}')
    return '\n'.join(out) + '\n'


def cmd_strings(_):
    pe = load_pe()
    for s in pe.sections:
        if s.name not in ('.data', '.rdata'):
            continue
        for m in re.finditer(rb'[\x20-\x7e\t\r\n]{3,}\0', s.raw):
            print(f'{s.va + m.start():08x}  {m.group()[:-1].decode()!r}')


def main():
    import signal
    signal.signal(signal.SIGPIPE, signal.SIG_DFL)
    cmds = {'check': cmd_check, 'funcs': cmd_funcs, 'list': cmd_list, 'res': cmd_res,
            'strings': cmd_strings, 'xref': cmd_xref}
    if len(sys.argv) < 2 or sys.argv[1] not in cmds:
        sys.exit(__doc__)
    cmds[sys.argv[1]](sys.argv[2:])


if __name__ == '__main__':
    main()
