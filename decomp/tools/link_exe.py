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

Not yet: the initialised data marked EXE_DATA (they land in .bss), the resources (.rsrc).
"""
import os
import re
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
    objs = [os.path.splitext(f)[0] + '.obj' for f in files] + ['pending.obj']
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
