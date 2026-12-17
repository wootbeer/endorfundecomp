#!/usr/bin/env python3
"""Find the MATCH_PAD declarations that make a file's functions match.

    pad.py FILE.c [--max N] [--dry-run] [cl flags...]

cl 9.00 chooses registers by how many symbols were declared before a function (any name, any
type; macros and locals do not count), and a declaration changes that function and the ones
after it, never an earlier one. The original had other declarations than this C. So, going
through the file's functions in address order, for each one that differs this tries
MATCH_PAD(function, n) before it for n = 1..N (default 48) and keeps the smallest n that makes
it match; a function that already matches keeps its padding (or none), and one that matches with
no n keeps none. A function whose padding is changed is checked again with the ones after it.
Only matches the tool verifies are kept. See docs/MATCHING.md.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import match  # noqa: E402

PAD = re.compile(r'^MATCH_PAD\((\w+), (\d+)\)\n', re.M)


def definition(src, name):
    """Where the line before NAME's definition (and its leading comment) starts in src."""
    m = re.search(r'^[A-Za-z_][^;\n]*\b%s\s*\([^;]*?\)\s*\n\{' % re.escape(name), src, re.M | re.S)
    if not m:
        return None
    start = m.start()
    # take the comment just before it, if any
    head = src[:start]
    if head.endswith('*/\n'):
        c = head.rfind('/*')
        if c >= 0 and (c == 0 or head[c - 1] == '\n'):
            start = c
    return start


def set_pad(src, name, n):
    src = re.sub(r'^MATCH_PAD\(%s, \d+\)\n' % re.escape(name), '', src, flags=re.M)
    if n:
        at = definition(src, name)
        src = src[:at] + 'MATCH_PAD(%s, %d)\n' % (name, n) + src[at:]
    return src


def results(exe, path, flags):
    """{name: bytes differing (0 = match)} for every function of the file."""
    import io
    import contextlib
    out = io.StringIO()
    with contextlib.redirect_stdout(out):
        try:
            match.match_file(exe, path, flags)
        except SystemExit as e:
            return {'': str(e)}
    res = {}
    for line in out.getvalue().splitlines():
        m = re.match(r'MATCH\s+\S+ (\S+)', line)
        if m:
            res[m.group(1)] = 0
        m = re.match(r'DIFFER \S+ (\S+): (\d+) of', line)
        if m:
            res[m.group(1)] = int(m.group(2))
    return res


def main():
    import pe
    import eftool
    args = sys.argv[1:]
    if not args or args[0].startswith('-'):
        print(__doc__)
        return 2
    path = args.pop(0)
    top, dry = 48, False
    if '--max' in args:
        i = args.index('--max')
        top = int(args[i + 1])
        del args[i:i + 2]
    if '--dry-run' in args:
        args.remove('--dry-run')
        dry = True
    flags = args or match.DEFAULT_FLAGS
    exe = pe.PE(eftool.game_file('ENDORF95.EXE'))
    original = src = open(path).read()
    syms = match.symbols(all_kinds=True)
    try:
        res = results(exe, path, flags)
        if '' in res:
            raise SystemExit(res[''])
        start = sum(1 for v in res.values() if v == 0)
        names = sorted(res, key=lambda n: syms[n])
        for name in names:
            if res[name] == 0 or definition(src, name) is None:
                continue
            had = dict(PAD.findall(src)).get(name)
            found = None
            for n in range(0, top + 1):
                if n == int(had or 0):      # what it has now: known to differ
                    continue
                trial = set_pad(src, name, n)
                open(path, 'w').write(trial)
                r = results(exe, path, flags)
                if r.get(name) == 0:
                    found, src, res = n, trial, r
                    break
            open(path, 'w').write(src)
            if found is not None:
                print('%s: MATCH_PAD %d (was %s)' % (name, found, had or 0), flush=True)
        end = sum(1 for v in res.values() if v == 0)
        print('%s: %d of %d functions match (%d before)' % (os.path.basename(path), end, len(res), start))
    finally:
        open(path, 'w').write(original if dry else src)
    return 0


if __name__ == '__main__':
    sys.exit(main())
