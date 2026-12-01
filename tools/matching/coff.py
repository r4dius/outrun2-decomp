"""Minimal i386 COFF object writer used to stub out unresolved symbols.

Every stub symbol gets its own 64 KiB slot in an uninitialised section, so a
map-file lookup of any address (plus offset) inside the slot names the symbol
the compiled code referenced.
"""
import struct

STUB_SPACING = 0x10000


def write_stub_obj(path, names):
    strtab = bytearray(b'\0\0\0\0')
    syms = bytearray()

    def name_field(n):
        b = n.encode('latin1')
        if len(b) <= 8:
            return b.ljust(8, b'\0')
        off = len(strtab)
        strtab.extend(b + b'\0')
        return struct.pack('<II', 0, off)

    size = max(1, len(names)) * STUB_SPACING
    for i, n in enumerate(names):
        syms += name_field(n) + struct.pack('<IhHBB', i * STUB_SPACING, 1, 0, 2, 0)
    struct.pack_into('<I', strtab, 0, len(strtab))

    hdr_size = 20 + 40
    sym_ptr = hdr_size
    out = bytearray()
    out += struct.pack('<HHIIIHH', 0x14c, 1, 0, sym_ptr, len(names), 0, 0)
    # .bss: uninitialised read/write data, 16-byte alignment
    ch = 0x00000080 | 0x40000000 | 0x80000000 | 0x00500000
    out += b'.stub\0\0\0' + struct.pack('<IIIIIIHHI', 0, 0, size, 0, 0, 0, 0, 0, ch)
    out += syms + strtab
    with open(path, 'wb') as f:
        f.write(out)
