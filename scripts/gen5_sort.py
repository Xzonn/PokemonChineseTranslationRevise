import struct

from gen5_common import original_path, read_bytes, read_json, write_bytes
from ndspy import code

SORT_OVERLAYS = {"BW": {110, 119, 135, 186, 210}, "B2W2": {142, 185, 194, 214, 255, 271, 300}}


def build_sort(game: str):
  group = "BW" if game in {"B", "W"} else "B2W2"
  tables = read_json(f"files/{group}/sort.json")
  output = f"out/{game}"
  overlays = code.loadOverlayTable(
    read_bytes(original_path(group, game, "overarm9.bin")),
    lambda index, file_id: read_bytes(original_path(group, game, f"overlay/overlay_{index:04}.bin")),
    SORT_OVERLAYS[group],
  )
  for index, patches in tables["layouts"].items():
    for offset, data in patches.items():
      first = int(offset, 16)
      overlays[int(index)].data[first : first + len(bytes.fromhex(data))] = bytes.fromhex(data)

  def write_table(index, offset, kind, values):
    data = struct.pack(f"<{len(values)}{kind}", *values)
    overlays[index].data[offset : offset + len(data)] = data

  keys = {}
  for row, letters in enumerate(["QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"]):
    for column, letter in enumerate(letters):
      keys[letter] = (8 + column * 24, 44 + row * 24)
  positions = [keys[letter] for letter in "ABCDEFGHIJKLMNOPQRSTUVWXYZ"]
  search = 119 if group == "BW" else 194
  write_table(
    search,
    0xF6A4 if group == "BW" else 0xF784,
    "B",
    [value for left, top in positions for value in (top, top + 24, left, left + 24)] + [255, 0, 0, 0],
  )
  write_table(
    search,
    0xF87C if group == "BW" else 0xF95C,
    "I",
    [value for left, top in positions for value in (left // 8, (top + 4) // 8)],
  )
  pokemon = tables["pokemon"]
  countries = tables["countries"]
  pages = [pokemon["bounds"][index] for index in [0, 3, 6, 9, 12, 15, 18, 21, 24, 26, 27]]
  if group == "BW":
    write_table(110, 0x9B1C, "H", [*pokemon["order"], 0xFFFF])
    write_table(119, 0xF9DC, "B", pokemon["initials"])
    write_table(135, 0x4446, "B", [len(countries["groups"]) - 1])
    write_table(
      135,
      0xE9A4,
      "B",
      [value for pair in countries["groups"] for value in pair] + [0] * (72 - len(countries["groups"]) * 2),
    )
    write_table(135, 0xEAA4, "I", pokemon["bounds"] + [649] * (45 - len(pokemon["bounds"])))
    write_table(135, 0xEB58, "H", countries["order"])
    write_table(135, 0xF7F8, "H", pages)
    write_table(186, 0x7CF8, "H", pages)
  else:
    abilities = tables["abilities"]
    for offset in [0x718C, 0x77FC]:
      write_table(142, offset, "H", tables["items"])
    write_table(185, 0x9B1C, "H", [*pokemon["order"], 0xFFFF])
    write_table(194, 0xFABC, "B", pokemon["initials"])
    write_table(214, 0x43B6, "B", [len(countries["groups"]) - 1])
    write_table(
      214,
      0xEA2C,
      "B",
      [value for pair in countries["groups"] for value in pair] + [0] * (72 - len(countries["groups"]) * 2),
    )
    write_table(214, 0xEB2C, "I", pokemon["bounds"] + [649] * (45 - len(pokemon["bounds"])))
    write_table(214, 0xEBE0, "H", countries["order"])
    write_table(214, 0xF884, "H", pages)
    write_table(255, 0x1DCB4, "H", pokemon["bounds"][:-1] + [649] * (45 - len(pokemon["bounds"])))
    write_table(255, 0x1DD0C, "H", pokemon["bounds"][1:] + [649] * (45 - len(pokemon["bounds"])))
    write_table(
      255,
      0x1DD64,
      "B",
      [value for pair in abilities["bounds"] for value in pair] + [0] * (88 - len(abilities["bounds"]) * 2),
    )
    write_table(255, 0x1DE38, "B", abilities["order"])
    write_table(271, 0x7C70, "H", pages)
  overlay_table = bytearray(read_bytes(f"{output}/overarm9.bin"))
  for index, overlay in overlays.items():
    write_bytes(f"{output}/overlay/overlay_{index:04}.bin", overlay.save(compress=True))
    overlay_table[index * 32 : (index + 1) * 32] = code.saveOverlayTable({index: overlay})
  write_bytes(f"{output}/overarm9.bin", overlay_table)
