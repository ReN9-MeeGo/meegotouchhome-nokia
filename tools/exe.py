"""Pointer resolution for a non-PIC, prelinked ET_EXEC.

Nothing in the file says which words are pointers: .rel.dyn only has the COPY relocs. A
word is taken for a pointer when it is an address in a mapped section. Imported data is
reached through its .dynbss copy, imported functions through their PLT entry."""
import bisect
import struct

R_ARM_COPY = 20
PLT_HEADER, PLT_ENTRY = 20, 12
DATA = ('.rodata', '.data', '.bss', '.init_array')


class Image:
    def __init__(self, elf):
        self.elf = elf
        self.dsyms = d = elf.dynsyms()
        plt = elf.by_name['.plt']['addr']
        self.plt = {plt + PLT_HEADER + k * PLT_ENTRY: d[s]['name']
                    for k, (_, s, _) in enumerate(elf.rels('.rel.plt'))}
        self.copies = sorted((off, d[s]['size'], d[s]['name'])
                             for off, s, t in elf.rels('.rel.dyn') if t == R_ARM_COPY)
        self._starts = [c[0] for c in self.copies]
        t = elf.by_name['.text']
        self.lo, self.hi = t['addr'], t['addr'] + t['size']
        self.secs = [(elf.by_name[n]['addr'], elf.by_name[n]['addr'] + elf.by_name[n]['size'], n)
                     for n in DATA if n in elf.by_name]

    def copy_at(self, v):
        """(symbol, offset) of the .dynbss copy that holds address v."""
        k = bisect.bisect_right(self._starts, v) - 1
        if k >= 0 and v < self.copies[k][0] + max(self.copies[k][1], 1):
            return self.copies[k][2], v - self.copies[k][0]
        return None

    def import_at(self, v):
        """Name of the imported function or data at address v."""
        c = self.copy_at(v)
        return c[0] if c else self.plt.get(v)

    def section(self, v):
        if self.lo <= v < self.hi:
            return '.text' if v % 4 == 0 else None
        for lo, hi, n in self.secs:
            if lo <= v < hi:
                return n
        return None

    def data_pointers(self):
        """location -> (imported symbol or None, 2 or 23, value), like a PIE's .rel.dyn."""
        out = {}
        for n in ('.rodata', '.data', '.init_array', '.fini_array'):
            if n not in self.elf.by_name:
                continue
            s = self.elf.by_name[n]
            b = self.elf.sec_bytes(n)
            for o in range(-s['addr'] % 4, len(b) - 3, 4):
                v, = struct.unpack_from('<I', b, o)
                nm = self.import_at(v)
                if nm:
                    out[s['addr'] + o] = (nm, 2, v)
                elif self.section(v):
                    out[s['addr'] + o] = (None, 23, v)
        return out
