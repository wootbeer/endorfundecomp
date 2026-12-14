"""Reader for 32-bit Windows PE executables (ENDORF95.EXE).

Sections, imports (IAT slot -> DLL.name), exports, base relocations (the
addresses of every absolute 32-bit pointer) and the resource tree.
Plain Python, no pefile needed.
"""
import struct

RES_TYPES = {1: 'CURSOR', 2: 'BITMAP', 3: 'ICON', 4: 'MENU', 5: 'DIALOG', 6: 'STRING',
             7: 'FONTDIR', 8: 'FONT', 9: 'ACCELERATOR', 10: 'RCDATA', 12: 'GROUP_CURSOR',
             14: 'GROUP_ICON', 16: 'VERSION'}


class Section:
    def __init__(self, name, va, vsize, raw, flags):
        self.name, self.va, self.vsize, self.raw, self.flags = name, va, vsize, raw, flags

    @property
    def end(self):
        return self.va + max(self.vsize, len(self.raw))

    @property
    def is_code(self):
        return bool(self.flags & 0x20)


class PE:
    def __init__(self, path):
        d = self.d = open(path, 'rb').read()
        pe = struct.unpack_from('<I', d, 0x3c)[0]
        if d[pe:pe + 4] != b'PE\0\0':
            raise ValueError(f'{path}: not a PE executable')
        machine, nsec, self.timestamp, _, _, optsize, self.characteristics = \
            struct.unpack_from('<HHIIIHH', d, pe + 4)
        opt = pe + 24
        self.linker = (d[opt + 2], d[opt + 3])
        self.entry_rva = struct.unpack_from('<I', d, opt + 16)[0]
        self.base = struct.unpack_from('<I', d, opt + 28)[0]
        self.entry = self.base + self.entry_rva
        ndirs = struct.unpack_from('<I', d, opt + 92)[0]
        self.dirs = [struct.unpack_from('<II', d, opt + 96 + 8 * i) for i in range(ndirs)]
        self.sections = []
        so = opt + optsize
        for i in range(nsec):
            name, vsize, va, rsize, rptr = struct.unpack_from('<8sIIII', d, so + 40 * i)
            flags = struct.unpack_from('<I', d, so + 40 * i + 36)[0]
            raw = d[rptr:rptr + rsize] if rptr else b''
            self.sections.append(Section(name.rstrip(b'\0').decode(), self.base + va, vsize, raw, flags))
        self.imports = self._imports()
        self.exports = self._exports()
        self.relocs = self._relocs()

    # --- addressing ---------------------------------------------------------------------
    def section(self, va):
        for s in self.sections:
            if s.va <= va < s.end:
                return s
        return None

    def sect(self, name):
        return next(s for s in self.sections if s.name == name)

    def read(self, va, n):
        s = self.section(va)
        if not s:
            return b''
        o = va - s.va
        b = s.raw[o:o + n]
        return b + b'\0' * (min(n, s.end - va) - len(b))

    def u32(self, va):
        return struct.unpack('<I', self.read(va, 4))[0]

    def cstr(self, va, limit=256):
        b = self.read(va, limit)
        e = b.find(b'\0')
        return b[:e] if e >= 0 else None

    # --- directories ---------------------------------------------------------------------
    def _imports(self):
        out = {}
        rva, size = self.dirs[1]
        if not rva:
            return out
        p = self.base + rva
        while True:
            ilt, _, _, name, iat = struct.unpack('<IIIII', self.read(p, 20))
            if not name:
                break
            dll = self.cstr(self.base + name).decode()
            k = 0
            while True:
                e = self.u32(self.base + (ilt or iat) + 4 * k)
                if not e:
                    break
                nm = f'#{e & 0xffff}' if e & 0x80000000 else self.cstr(self.base + e + 2).decode()
                out[self.base + iat + 4 * k] = (dll, nm)
                k += 1
            p += 20
        return out

    def _exports(self):
        out = {}
        rva, size = self.dirs[0]
        if not rva:
            return out
        e = self.base + rva
        _, _, _, _, name, obase, nfun, nnam, afun, anam, aord = struct.unpack('<IIHHIIIIIII', self.read(e, 40))
        self.export_name = self.cstr(self.base + name).decode()
        for i in range(nnam):
            nm = self.cstr(self.base + self.u32(self.base + anam + 4 * i)).decode()
            o = struct.unpack('<H', self.read(self.base + aord + 2 * i, 2))[0]
            out[self.base + self.u32(self.base + afun + 4 * o)] = (nm, o + obase)
        return out

    def _relocs(self):
        out = set()
        rva, size = self.dirs[5]
        p, end = self.base + rva, self.base + rva + size
        while p < end:
            page, bsize = struct.unpack('<II', self.read(p, 8))
            if not bsize:
                break
            for k in range(8, bsize, 2):
                e = struct.unpack('<H', self.read(p + k, 2))[0]
                if e >> 12 == 3:
                    out.add(self.base + page + (e & 0xfff))
            p += bsize
        return out

    def resources(self):
        """Yield (type, name, lang, bytes) for every resource."""
        rva, _ = self.dirs[2]
        root = self.base + rva

        def name_of(e):
            if e & 0x80000000:
                p = root + (e & 0x7fffffff)
                n = struct.unpack('<H', self.read(p, 2))[0]
                return self.read(p + 2, 2 * n).decode('utf-16le')
            return e

        def entries(p):
            _, _, _, _, nn, ni = struct.unpack('<IIHHHH', self.read(p, 16))
            for i in range(nn + ni):
                yield struct.unpack('<II', self.read(p + 16 + 8 * i, 8))

        for tn, tp in entries(root):
            t = name_of(tn)
            t = RES_TYPES.get(t, t)
            for nn, np_ in entries(root + (tp & 0x7fffffff)):
                for ln, lp in entries(root + (np_ & 0x7fffffff)):
                    drva, dsize, _, _ = struct.unpack('<IIII', self.read(root + lp, 16))
                    yield t, name_of(nn), ln, self.read(self.base + drva, dsize)
