import os
import struct
import subprocess

from create_pinyin_table import create_binary_pinyin_table, read_pinyin_table
from gen5_common import original_path, read_bytes, read_json, write_bytes
from ndspy.narc import NARC
from ndspy.nftr import NFTR

from ndspy import code, codeCompression


def thumb_bl(source: int, target: int) -> bytes:
  delta = (target & ~1) - (source + 4)
  assert delta % 2 == 0 and -0x400000 <= delta <= 0x3FFFFE
  return struct.pack("<HH", 0xF000 | ((delta >> 12) & 0x7FF), 0xF800 | ((delta >> 1) & 0x7FF))


def build_pinyin(game: str):
  group = "BW" if game in {"B", "W"} else "B2W2"
  build = f"asm/{group}/pinyin/build/{game}"
  os.makedirs(build, exist_ok=True)
  font = NFTR(NARC(read_bytes(f"out/{game}/data/a/0/2/3")).files[0])
  mapping = {chr(value): value for value in font.characterMap}
  table = {
    key: "".join(character for character in characters if character in mapping)
    for key, characters in read_pinyin_table("files/pinyin.txt").items()
  }
  create_binary_pinyin_table(table, f"{build}/pinyin_table.data", mapping)
  kana_path = "a/1/1/9" if group == "BW" else "a/1/2/0"
  kana = NARC(read_bytes(original_path(group, game, f"data/{kana_path}")))
  write_bytes(f"{build}/hiragana.data", kana.files[0])
  write_bytes(f"{build}/katakana.data", kana.files[1])
  if group == "BW":
    ranks = read_json("files/BW/sort.json")["items"]
    write_bytes(f"{build}/items.data", struct.pack(f"<{len(ranks)}H", *ranks))
  subprocess.run(["make", "-C", f"asm/{group}/pinyin", f"GAME={game}"], check=True)
  with open(f"{build}/module.sym", "r", -1, "utf8") as reader:
    symbols = {name: int(value, 16) for value, kind, name in (line.split() for line in reader.read().splitlines())}
  module = read_bytes(f"{build}/module.bin")
  address = {"B": 0x02213B80, "W": 0x02213BA0, "B2": 0x021FCA20, "W2": 0x021FCA40}[game]
  arena = (address + symbols["__size__"] + 31) & ~31

  original_table = read_bytes(original_path(group, game, "overarm9.bin"))
  index = 194 if group == "BW" else 280
  overlays = code.loadOverlayTable(
    original_table,
    lambda index, file_id: read_bytes(original_path(group, game, f"overlay/overlay_{index:04}.bin")),
    {index},
  )
  overlay = overlays[index]
  hooks = (
    [
      (0x288, "Pinyin_Init"),
      (0x1284, "Pinyin_WordMap"),
      (0x128A, "Pinyin_SetupHook"),
      (0x25E8, "Pinyin_InputHook"),
      (0x378C, "Pinyin_GetAction"),
      (0x37FC, "Pinyin_DispatchHook"),
    ]
    if group == "B2W2"
    else [
      (0x228, "Pinyin_Init"),
      (0x1144, "Pinyin_WordMap"),
      (0x114A, "Pinyin_SetupHook"),
      (0x24A0, "Pinyin_InputHook"),
      (0x32FE, "Pinyin_GetAction"),
      (0x3370, "Pinyin_DispatchHook"),
    ]
  )
  for offset, name in hooks:
    overlay.data[offset : offset + 4] = thumb_bl(overlay.ramAddress + offset, symbols[name])
  return_offset = 0x22C if group == "BW" else 0x28C
  overlay.data[return_offset : return_offset + 4] = bytes.fromhex("08 b0 f8 bd")
  for offset in [0x11F8, 0x1312] if group == "BW" else [0x1338, 0x1452]:
    overlay.data[offset : offset + 2] = bytes.fromhex("06 28")
  mode_offset = 0x1F58 if group == "BW" else 0x20A0
  overlay.data[mode_offset : mode_offset + 8] = bytes.fromhex("00 4b 18 47") + struct.pack(
    "<I", symbols["Pinyin_ModeHook"] | 1
  )
  output = f"out/{game}"
  write_bytes(f"{output}/overlay/overlay_{index:04}.bin", overlay.save(compress=True))
  overlay_table = bytearray(read_bytes(f"{output}/overarm9.bin")[: len(original_table)])
  overlay_table[index * 32 : (index + 1) * 32] = code.saveOverlayTable(overlays)
  write_bytes(f"{output}/overarm9.bin", overlay_table)
  if group == "BW":
    bag = code.loadOverlayTable(
      original_table,
      lambda index, file_id: read_bytes(original_path(group, game, f"overlay/overlay_{index:04}.bin")),
      {70},
    )[70]
    bag.data[0x1E90:0x1E98] = bytes.fromhex("05 98 28 5a") + thumb_bl(bag.ramAddress + 0x1E94, symbols["Sort_ItemRank"])
    write_bytes(f"{output}/overlay/overlay_0070.bin", bag.save(compress=True))
    overlay_table[70 * 32 : 71 * 32] = code.saveOverlayTable({70: bag})
    write_bytes(f"{output}/overarm9.bin", overlay_table)

  original = codeCompression.decompress(read_bytes(original_path(group, game, "arm9.bin")))
  table_start = {"B": 0xA6520, "W": 0xA6540, "B2": 0x9A5A0, "W2": 0x9A5C0}[game]
  ram_address = struct.unpack_from("<I", original, 0xFB0)[0] - table_start
  arm9 = bytearray(original[:table_start])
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
