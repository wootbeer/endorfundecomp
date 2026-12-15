"""Find the C run-time in ENDORF95.EXE: the functions of Visual C++'s LIBC.LIB, by their code.

    crt.py [--lib LIBC.LIB] [--write]

Reads every object of the library (a COFF archive), takes each external symbol in a code
section with the bytes up to the next symbol, and looks for those bytes in the EXE from the end
of the game's code (0x0041e9c0) to the end of .text, the relocated fields (4 bytes each) left
out of the comparison. Prints address, size, name and object of each function found once, and
how much of the run-time's code they cover. With --write the names are added to
decomp/crt_symbols.txt (the addresses only: no code or data from the library or the EXE).

MSVC_DIR must point at your own Visual C++ 2.x (LIBC.LIB in MSVC_DIR/LIB).
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(__file__))
import pe       # noqa: E402
import eftool   # noqa: E402
from match import trim_filler, ROOT   # noqa: E402

CRT_START = 0x0041e9c0


def archive_members(path):
    """[(name, bytes)] of a COFF archive's objects (the linker members left out)."""
    d = open(path, 'rb').read()
    if d[:8] != b'!<arch>\n':
        raise SystemExit('%s: not an archive' % path)
    pos, longnames, out = 8, b'', []
    while pos + 60 <= len(d):
        hdr = d[pos:pos + 60]
        name = hdr[:16].decode('latin-1').rstrip()
        size = int(hdr[48:58].decode().strip())
        body = d[pos + 60:pos + 60 + size]
        if name == '//':
            longnames = body
        elif name != '/':
            if name.startswith('/') and name[1:].isdigit():
                off = int(name[1:])
                end = min(i for i in (longnames.find(b'\0', off), longnames.find(b'/\n', off),
                                      len(longnames)) if i >= 0)
                name = longnames[off:end].decode('latin-1')
            out.append((name.rstrip('/'), body))
        pos += 60 + size + (size & 1)
    return out


def code_symbols(d):
    """name -> (bytes, relocation offsets) for every external symbol in a code section."""
    if len(d) < 20 or struct.unpack_from('<H', d, 0)[0] != 0x14c:
        return {}
    nsect, = struct.unpack_from('<H', d, 2)
    symptr, nsym = struct.unpack_from('<II', d, 8)
    opt, = struct.unpack_from('<H', d, 16)
    strtab = symptr + nsym * 18
    sects = []
    for i in range(nsect):
        o = 20 + opt + 40 * i
        size, raw, rel, _, nrel = struct.unpack_from('<IIIIH', d, o + 16)
        flags, = struct.unpack_from('<I', d, o + 36)
        sects.append((d[raw:raw + size] if raw else b'',
                      [struct.unpack_from('<I', d, rel + 10 * k)[0] for k in range(nrel)], flags))
    syms, i = [], 0
    while i < nsym:
        o = symptr + 18 * i
        raw = d[o:o + 8]
        if raw[:4] == b'\0\0\0\0':
            off, = struct.unpack_from('<I', raw, 4)
            sname = d[strtab + off:d.index(b'\0', strtab + off)].decode('latin-1')
        else:
            sname = raw.rstrip(b'\0').decode('latin-1')
        value, sec, typ, cls = struct.unpack_from('<IhHB', d, o + 8)
        syms.append((sname, value, sec, cls))
        i += 1 + d[o + 17]
    out = {}
    for sname, value, sec, cls in syms:
        if cls != 2 or sec <= 0 or not sects[sec - 1][2] & 0x20:
            continue
        code, rels, _ = sects[sec - 1]
        # up to the next label of any kind in the section (statics too)
        ends = sorted(v for s_, v, k, c in syms if k == sec and v > value and c in (2, 3, 6)
                      and not s_.startswith('.'))
        end = ends[0] if ends else len(code)
        out[sname] = (code[value:end], [r - value for r in rels if value <= r < end])
    return out


def find(text, base, start, code, rels):
    """Addresses in text (loaded at base) from start where code is, relocated fields aside."""
    mask = set()
    for r in rels:
        mask.update(range(r, r + 4))
    runs, cur = [], None
    for k in range(len(code)):
        if k in mask:
            cur = None
        elif cur is None:
            cur = [k, k + 1]
            runs.append(cur)
        else:
            cur[1] = k + 1
    if not runs:
        return []
    a, b = max(runs, key=lambda r: r[1] - r[0])
    if b - a < 6:
        return []
    needle = code[a:b]
    hits = []
    p = text.find(needle, start - base + a)
    while p >= 0:
        at = p - a
        if at + len(code) <= len(text) and all(text[at + k] == code[k] for k in range(len(code))
                                               if k not in mask):
            hits.append(base + at)
        p = text.find(needle, p + 1)
    return hits


def main():
    args = sys.argv[1:]
    lib = None
    if '--lib' in args:
        lib = args[args.index('--lib') + 1]
    if lib is None:
        msvc = os.environ.get('MSVC_DIR')
        if not msvc:
            raise SystemExit('set MSVC_DIR to your Visual C++ 2.x (or give --lib LIBC.LIB)')
        lib = os.path.join(msvc, 'MSVC20', 'LIB', 'LIBC.LIB')
        if not os.path.exists(lib):
            lib = os.path.join(msvc, 'LIB', 'LIBC.LIB')
    exe = pe.PE(eftool.game_file('ENDORF95.EXE'))
    text = next(s for s in exe.sections if s.name.startswith('.text'))
    base = text.va
    found = {}
    for member, body in archive_members(lib):
        for name, (code, rels) in code_symbols(body).items():
            code = trim_filler(code)
            if len(code) < 8:
                continue
            hits = find(text.raw, base, CRT_START, code, rels)
            if len(hits) == 1:
                at = hits[0]
                if at not in found or len(code) > found[at][1]:
                    found[at] = (name, len(code), member)
    end = base + len(text.raw)
    covered = set()
    for at, (name, size, member) in sorted(found.items()):
        covered.update(range(at, at + size))
        print('%08x %5d %-28s %s' % (at, size, name, member))
    print('%d functions; %d of %d bytes of the run-time area (0x%08x-0x%08x)'
          % (len(found), len(covered), end - CRT_START, CRT_START, end))
    if '--write' in args:
        path = os.path.join(ROOT, 'decomp', 'crt_symbols.txt')
        with open(path, 'w') as f:
            f.write('# The C run-time in ENDORF95.EXE: LIBC.LIB functions found by '
                    'decomp/tools/crt.py\n# address size name object\n')
            for at, (name, size, member) in sorted(found.items()):
                f.write('%08x %d %s %s\n' % (at, size, name, member))
        print('written to', path)
    return 0


if __name__ == '__main__':
    sys.exit(main())
