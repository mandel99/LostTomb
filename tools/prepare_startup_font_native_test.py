"""Offline native fixtures: pinned text-width and glyph blits, no host game."""
import hashlib
import json
from pathlib import Path
import struct
import pefile
from unicorn import Uc, UC_ARCH_X86, UC_MODE_32
from unicorn.x86_const import UC_X86_REG_ESP

game = Path(r"C:\Program Files (x86)\GOG.com\Pharaoh")
out = Path(__file__).resolve().parents[1] / "build"
exe = game / "Pharaoh.exe"
assert hashlib.sha256(exe.read_bytes()).hexdigest() == "fde7cd6542ab00e3952d0366c0c5c52dde59a70160280f172e24d41406d33c8d"
pe = pefile.PE(str(exe))
uc = Uc(UC_ARCH_X86, UC_MODE_32)
uc.mem_map(0x400000, (pe.OPTIONAL_HEADER.SizeOfImage + 4095) & ~4095)
uc.mem_write(0x400000, pe.get_memory_mapped_image())
uc.mem_map(0x30000000, 0x30000)
uc.mem_map(0x32000000, 0x10000)
names = ["Pharaoh_Unloaded", "SprMain", "Hyksos", "Pharaoh_General",
         "Pharaoh_Terrain", "SPHINX1A", "SPHINX1B", "SPHINX1C", "SPHINX1D",
         "SPHINX_EXTRA", "TEMPLE_NILE", "empire", "SprAmbient", "Pharaoh_Fonts"]
images = [bytes(64)]
groups = {}
font_pixels = b""
for slot, name in enumerate(names):
    meta = (game / "Data" / (name + ".sg3")).read_bytes()
    system = meta[0x2A8:0x2A8+200].split(b"\0")[0]
    skip = 200 if slot != 0 and system == b"system.bmp" else 0
    first = len(images)
    for number in struct.unpack_from("<300h", meta, 0x50):
        if number > skip:
            groups[len(groups) + 1] = first + number - skip - 1
    count = struct.unpack_from("<I", meta, 16)[0]
    cursor = 4
    for number in range(skip, count):
        record = bytearray(meta[0x9F28 + number*64:0x9F28 + (number+1)*64])
        if not record[52]:
            struct.pack_into("<I", record, 0, cursor)
            cursor += struct.unpack_from("<I", record, 4)[0]
        struct.pack_into("<I", record, 12, 0 if slot == 13 else slot)
        images.append(bytes(record))
    if slot == 13:
        font_pixels = (game / "Data" / (name + ".555")).read_bytes()[0x992E:]
assert len(groups) + 1 == 642
assert struct.unpack_from("<hh", images[groups[284]], 20) == (16, 25)
records = b"".join(images)
uc.mem_write(0x10D69F8, records)
uc.mem_write(0x126517C, struct.pack("<I", len(images)))
for group in range(634, 642):
    uc.mem_write(0xF55BB4 + group*8, struct.pack("<I", groups[group]))

def call(address, args):
    stack = 0x3000F000
    uc.mem_write(stack, struct.pack("<" + "I"*(len(args)+1), 0x30020000, *args))
    uc.reg_write(UC_X86_REG_ESP, stack)
    uc.emu_start(address, 0x30020000, count=1000000)

from unicorn.x86_const import UC_X86_REG_EAX
width_cases = []
for group in range(634, 642):
    for text in (b"Click to start", b"Play Pharaoh/Cleopatra", b"Quit", b"a A 0", b"\xe9\xe7\xc9"):
        uc.mem_write(0x30010000, text + b"\0")
        call(0x4CBF30, [0x30010000, groups[group]])
        width_cases.append((group, text, uc.reg_read(UC_X86_REG_EAX)))

expected = bytearray()
glyph_cases = []
for group in range(634, 642):
    for glyph in (1, 27, 134):
        image = groups[group] + glyph - 1
        record = images[image]
        offset, size = struct.unpack_from("<II", record)
        width, height = struct.unpack_from("<hh", record, 20)
        assert record[51] in (0, 1) and 0 < width <= 64 and 0 < height <= 64, (group, glyph, width, height, record[50:53])
        uc.mem_write(0x30010000, font_pixels[offset:offset+size])
        uc.mem_write(0x32000000, b"\x10\x42" * 4096)
        for address, value in ((0xE92E18, 0x32000000), (0xE38D94, 128),
                               (0xD3B5E0, 0), (0xD3B5DC, 0), (0xD3B5D4, height),
                               (0xD3B544, width), (0xD3B540, 0),
                               (0xD3B53C, (64-width)*2), (0xD3B538, 0), (0xD3B54C, 0)):
            uc.mem_write(address, struct.pack("<I", value))
        uc.mem_write(0xD3B5BE, struct.pack("<h", width))
        uc.mem_write(0xD3B51C, b"\xff\xff")
        call(0x410B10 if group == 634 else 0x410230 if record[51] else 0x40FFD0,
             [0x30010000])
        glyph_cases.append((image, len(expected)))
        expected.extend(uc.mem_read(0x32000000, 8192))

(out / "font_images.bin").write_bytes(records)
(out / "font_pixels.bin").write_bytes(font_pixels)
(out / "font_expected.bin").write_bytes(expected)
header = [f"#define FONT_IMAGE_COUNT {len(images)}", "static const struct FontCase font_cases[] = {"]
for group, text, width in width_cases:
    literal = '"' + ''.join(f"\\x{byte:02x}" for byte in text) + '"'
    header.append(f"{{{group}, {groups[group]}, (const uint8_t *){literal}, {width}}},")
header += ["};", "static const struct GlyphCase glyph_cases[] = {"]
header += [f"{{{image}, {offset}}}," for image, offset in glyph_cases]
header += ["};"]
(out / "font_native_cases.h").write_text("\n".join(header), encoding="ascii")
print(json.dumps({"native_width_cases": len(width_cases), "native_glyph_cases": len(glyph_cases),
                  "font_variants": 8, "game_launched": False}))
