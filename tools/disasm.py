"""Disassemble one pinned-EXE function locally (capstone), optionally filtered.

Usage: python -I tools/disasm.py 0xADDR [regex]
The body ends at the next function start listed in the saved Ghidra export.
Prints compact `addr: mnemonic operands` lines; with a regex only matching lines.
"""
import bisect, os, re, struct, sys
import capstone

EXE = r'C:\Program Files (x86)\GOG.com\Pharaoh\Pharaoh.exe'
CLEAN = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXPORT = os.path.join(CLEAN, 'evidence', 'ghidra-typed-pseudocode-20261116-after-java-types.c')

data = open(EXE, 'rb').read()
pe = struct.unpack_from('<I', data, 0x3c)[0]
nsec = struct.unpack_from('<H', data, pe + 6)[0]
opt = struct.unpack_from('<H', data, pe + 20)[0]
base = struct.unpack_from('<I', data, pe + 24 + 28)[0]
secs = []
for i in range(nsec):
    o = pe + 24 + opt + i * 40
    vsize, va, rsize, raw = struct.unpack_from('<IIII', data, o + 8)
    secs.append((base + va, max(vsize, rsize), raw))


def read(va, n):
    for s, size, raw in secs:
        if s <= va < s + size:
            off = raw + (va - s)
            return data[off:off + n]
    raise SystemExit('address outside sections')


starts = sorted(int(m, 16) for m in re.findall(r'(?m)^/\* ([0-9a-fA-F]{8}) ', open(EXPORT, encoding='utf-8', errors='replace').read()))
addr = int(sys.argv[1], 16)
pat = re.compile(sys.argv[2], re.I) if len(sys.argv) > 2 else None
i = bisect.bisect_right(starts, addr)
end = starts[i] if i < len(starts) else addr + 0x1000
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
for ins in md.disasm(read(addr, end - addr), addr):
    line = '%x: %s %s' % (ins.address, ins.mnemonic, ins.op_str)
    if not pat or pat.search(line):
        print(line)
