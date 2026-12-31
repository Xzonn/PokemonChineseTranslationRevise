import struct

from build_common import read_bytes, read_json, write_bytes
from construct import Array, Int16ul, Int32ul, Pointer, Struct
from create_pinyin_table import read_encoding_table_reverse
from gen4_text import encode
from helper import PATH_CHAR_TABLE
from ndspy.narc import NARC
from ndspy.rom import NintendoDSRom

LAYOUTS = {
  "DP": (0x02302414, {0: 0x02314078, 4: 0x02314104, 23: 0x023143BC}),
  "Pt": (0x02301EF4, {0: 0x02313294, 11: 0x02313584}),
}
FONT_TABLE = Array(2, Struct("glyphs" / Int32ul, "widths" / Int32ul))


def build_eoo(group: str, game: str, font_path: str):
  data = bytearray(read_bytes(f"original_files/{group}/data/data/eoo.dat"))
  rom = NintendoDSRom(data)
  program = rom.loadArm9()
  main = max(program.sections, key=lambda section: len(section.data))
  font_table, text_banks = LAYOUTS[group]
  descriptors = FONT_TABLE.parse(main.data[font_table - main.ramAddress :])
  entries = sorted(read_json(f"texts/{group}/zh_Hans/eoo.json"), key=lambda entry: entry["index"])
  characters = read_encoding_table_reverse(PATH_CHAR_TABLE)
  fonts = NARC.fromFile(f"out/{game}/data/{font_path}")
  count = min((font.widths - font.glyphs) // 64 for font in descriptors)
  used = {characters[char] for entry in entries for char in entry["original"] + entry["translation"] if char != "\n"}
  free = sorted(
    {
      code
      for char, code in characters.items()
      if 0x7F < ord(char) <= 0x024F and char.isalpha() and code <= count and code not in used
    }
  )
  chinese = dict.fromkeys(
    char for entry in entries for char in entry["translation"] if char != "\n" and characters[char] > count
  )
  glyphs = {char: free[index] for index, char in enumerate(chinese)}
  for index, descriptor in enumerate(descriptors):
    font = fonts.files[index]
    widths = struct.unpack_from("<I", font, 4)[0]
    width = font[widths + characters["…"] - 1]
    for char, code in glyphs.items():
      source = 16 + (characters[char] - 1) * 64
      target = descriptor.glyphs - main.ramAddress + (code - 1) * 64
      main.data[target : target + 64] = font[source : source + 64]
      main.data[descriptor.widths - main.ramAddress + code - 1] = width

  table = characters | glyphs
  for entry in entries:
    index = entry["index"]
    if index in text_banks:
      offset = text_banks[index] - main.ramAddress
    size = (len(encode(entry["original"].replace("\n", "\\n"), characters)) - 1) * 2
    # Animated prompts can omit the stored terminator.
    if Int16ul.parse(main.data[offset + size : offset + size + 2]) == 0xFFFF:
      size += 2
    values = encode(entry["translation"].replace("\n", "\\n"), table)
    main.data[offset : offset + size] = struct.pack(f"<{len(values)}H", *values).ljust(size, b"\xff")
    offset += size
  if group == "DP":
    for offset, index in ((0x8FC, 8), (0x924, 8), (0xA3C, 18), (0xA64, 18)):
      length = len(entries[index]["translation"]) * 2
      instruction = struct.unpack_from("<I", main.data, offset)[0]
      struct.pack_into("<I", main.data, offset, (instruction & ~0xF0F) | ((length & 0xF0) << 4) | (length & 0xF))
  offset = ({"DP": 0xFB58, "Pt": 0xED18})[group]
  struct.pack_into("<II", main.data, offset, 0xE3A00001, 0xE12FFF1E)
  arm9_offset = Pointer(0x20, Int32ul).parse(data)
  data[arm9_offset : arm9_offset + len(rom.arm9)] = program.save(compress=False)
  write_bytes(f"out/{game}/data/data/eoo.dat", bytes(data))
