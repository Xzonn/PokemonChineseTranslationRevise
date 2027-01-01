import os
import struct

from build_common import PATH_PINYIN_TABLE, original_path, read_bytes, write_bytes
from create_pinyin_table import create_binary_pinyin_table, read_pinyin_table
from elftools.elf.elffile import ELFFile
from gen5_common import GAME_GROUPS
from gen5_sort import item_ranks
from gen5_text import TextGen5
from ndspy import code, codeCompression
from ndspy.narc import NARC
from ndspy.nftr import NFTR


def create_pinyin_data(game: str):
  group = GAME_GROUPS[game]
  build = f"asm/{group}/pinyin/build/{game}"
  os.makedirs(build, exist_ok=True)
  font = NFTR(NARC(read_bytes(f"out/{game}/data/a/0/2/3")).files[0])
  mapping = {chr(value): value for value in font.characterMap}
  table = {
    key: "".join(character for character in characters if character in mapping)
    for key, characters in read_pinyin_table(PATH_PINYIN_TABLE).items()
  }
  create_binary_pinyin_table(table, f"{build}/pinyin_table.data", mapping, if_changed=True)
  kana_path = "a/1/1/9" if group == "BW" else "a/1/2/0"
  kana = NARC(read_bytes(original_path(group, game, f"data/{kana_path}")))
  write_bytes(f"{build}/hiragana.data", kana.files[0], if_changed=True)
  write_bytes(f"{build}/katakana.data", kana.files[1], if_changed=True)
  if group == "BW":
    items = TextGen5(NARC.fromFile(f"out/{game}/data/a/0/0/2").files[54]).texts[0]
    ranks = item_ranks(items, range(1, len(items)))
    write_bytes(f"{build}/items.data", struct.pack(f"<{len(ranks)}H", *ranks), if_changed=True)


def overlay_indices(group: str):
  return (
    {
      "common": 10,
      "field": 21,
      "status": 131,
      "hall": 171,
      "evolution": 195,
      "pc": 170,
      "dex": 208,
      "namein": 194,
      "bag": 70,
      "pms": 110,
      "search": 119,
      "country": 135,
      "trainer": 210,
      "gsync": 123,
      "wireless": 122,
      "multi": 97,
      "gauge": 94,
    }
    if group == "BW"
    else {
      "common": 12,
      "field": 36,
      "status": 207,
      "hall": 256,
      "evolution": 284,
      "pokewood": 324,
      "pc": 255,
      "dex": 298,
      "namein": 280,
      "pms": 185,
      "search": 194,
      "country": 214,
      "trainer": 300,
      "gsync": 199,
      "wireless": 198,
      "multi": 171,
      "gauge": 168,
    }
  )


def build_pinyin(game: str):
  group = GAME_GROUPS[game]
  build = f"asm/{group}/pinyin/build/{game}"
  with open(f"{build}/module.sym", "r", -1, "utf8") as reader:
    symbols = {name: int(value, 16) for value, kind, name in (line.split() for line in reader.read().splitlines())}
  module = read_bytes(f"{build}/module.bin")
  address = {"B": 0x02213B80, "W": 0x02213BA0, "B2": 0x021FCA20, "W2": 0x021FCA40}[game]
  arena = (address + symbols["__size__"] + 31) & ~31
  original_table = read_bytes(original_path(group, game, "overarm9.bin"))
  indices = overlay_indices(group)
  sorted_indices = {110, 119, 135, 210} if group == "BW" else {185, 194, 214, 255, 300}
  output = f"out/{game}"
  overlays = code.loadOverlayTable(
    read_bytes(f"{output}/overarm9.bin"),
    lambda index, file_id: read_bytes(
      f"{output}/overlay/overlay_{index:04}.bin"
      if index in sorted_indices
      else original_path(group, game, f"overlay/overlay_{index:04}.bin")
    ),
    set(indices.values()),
  )
  with open(f"{build}/patches.elf", "rb") as reader:
    for section in ELFFile(reader).iter_sections():
      if "_patch_" in section.name and not section.name.startswith(".arm9_"):
        index = indices[section.name[1:].split("_patch_")[0]]
        offset = section["sh_addr"] - overlays[index].ramAddress
        overlays[index].data[offset : offset + section["sh_size"]] = section.data()
  overlay_table = bytearray(read_bytes(f"{output}/overarm9.bin")[: len(original_table)])
  for index, overlay in overlays.items():
    write_bytes(f"{output}/overlay/overlay_{index:04}.bin", overlay.save(compress=True))
    overlay_table[index * 32 : (index + 1) * 32] = code.saveOverlayTable({index: overlay})
  write_bytes(f"{output}/overarm9.bin", overlay_table)

  original = codeCompression.decompress(read_bytes(original_path(group, game, "arm9.bin")))
  table_start = {"B": 0xA6520, "W": 0xA6540, "B2": 0x9A5A0, "W2": 0x9A5C0}[game]
  ram_address = struct.unpack_from("<I", original, 0xFB0)[0] - table_start
  arm9 = bytearray(original[:table_start])
  if group == "BW":
    struct.pack_into("<I", arm9, {"B": 0x74DB4, "W": 0x74DCC}[game], 240)
  with open(f"{build}/patches.elf", "rb") as reader:
    for section in ELFFile(reader).iter_sections():
      if section.name.startswith(".arm9_patch_"):
        offset = section["sh_addr"] - ram_address
        arm9[offset : offset + section["sh_size"]] = section.data()
  with open(f"{build}/module.elf", "rb") as reader:
    elf = ELFFile(reader)
    for name in [".ap_hook", ".ap_code"]:
      section = elf.get_section_by_name(name)
      offset = section["sh_addr"] - ram_address
      arm9[offset : offset + section["sh_size"]] = section.data()
  arm9.extend(module)
  new_table_start = len(arm9)
  arm9.extend(original[table_start : table_start + 64])
  arm9.extend(struct.pack("<4I", address, len(module), 0, symbols["__bss_size__"]))
  struct.pack_into("<II", arm9, 0xFB0, ram_address + new_table_start, ram_address + len(arm9))
  arena_offset = {"B": 0x82650, "W": 0x82668, "B2": 0x770D0, "W2": 0x770FC}[game]
  struct.pack_into("<I", arm9, arena_offset, arena)
  struct.pack_into("<I", arm9, 0xFC4, 0)
  arm9 = bytearray(codeCompression.compress(arm9, isArm9=True))
  struct.pack_into("<I", arm9, 0xFC4, ram_address + len(arm9))
  write_bytes(f"{output}/arm9.bin", arm9)
