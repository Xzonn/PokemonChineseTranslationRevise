import struct
import unicodedata

from gen5_common import original_path, read_bytes, read_json, write_bytes
from gen5_text import TextGen5
from ndspy import code
from ndspy.narc import NARC
from pypinyin import Style, lazy_pinyin

SORT_OVERLAYS = {"BW": {110, 119, 135, 186, 210}, "B2W2": {142, 185, 194, 214, 255, 271, 300}}
QWERTY = ("QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM")
PMS_KEYS = "".join(QWERTY) + "#"
PMS_FIRST = {"BW": 93, "B2W2": 113}


def pms_words(group: str, archive: NARC):
  # PMS IDs follow the species, move, type, ability and conversation banks.
  first = PMS_FIRST[group]
  banks = [70, 204, 199, 182] if group == "BW" else [90, 403, 398, 374]
  names = TextGen5(archive.files[banks[0]]).texts[0][:652]
  for bank in [*banks[1:], *range(first + 49, first + 56), first + 48, first + 56]:
    names.extend(TextGen5(archive.files[bank]).texts[0])
  by_name = {}
  for index, name in enumerate(names):
    # The original search omits placeholders, eggs, restricted moves and picture messages.
    if index in {0, 650, 651, 652, 1198, 1199, 1200, 1205, 1206, 1207, 1209, 1229} or 1732 <= index < 1742:
      continue
    by_name.setdefault(name, []).append(index)

  digits = str.maketrans("0123456789", "零一二三四五六七八九")
  words = {letter: [] for letter in PMS_KEYS}
  for name, ids in by_name.items():
    name = "".join(unicodedata.normalize("NFKC", c) if c.isalnum() else "#" for c in name)
    letters = lazy_pinyin(name.translate(digits), style=Style.FIRST_LETTER, errors=list)
    initials = "".join(c.upper() if c.isascii() and c.isalpha() else "#" for c in letters)
    words[initials[0]].append((initials, ids))
  return [sorted(entries) for entries in words.values()]


def build_pms_messages(group: str, archive: NARC):
  for bank, entries in enumerate(pms_words(group, archive), PMS_FIRST[group]):
    text = TextGen5(archive.files[bank])
    text.entry_count = len(entries)
    for section in range(text.section_count):
      text.texts[section] = ["".join(chr(ord(c) + 0xFEE0) for c in key) for key, _ in entries]
      text.keys[section] = [(0x7C89 + 0x2983 * i) & 0xFFFF for i in range(len(entries))]
      text.attributes[section] = [0] * len(entries)
    archive.files[bank] = text.save()


def build_pms_keyboard(group: str, game: str, overlay: code.Overlay):
  rows = [range(10), range(10, 19), range(19, 27)]
  x = [6 + 12 * row + 24 * col for row, keys in enumerate(rows) for col in range(len(keys))]
  x[-1] = 222
  for row, keys in enumerate(rows):
    for col, key in enumerate(keys):
      top, middle, bottom = [min(line, key=lambda i: (abs(x[i] - x[key]), abs(i - line.start - col))) for line in rows]
      button = 0xFC if x[key] < 90 else 0xFD if x[key] < 162 else 0xFE
      up = (button, top, middle)[row]
      down = (middle, bottom, button)[row]
      left, right = keys[col - 1], keys[(col + 1) % len(keys)]
      position = (ord(PMS_KEYS[key]) + 0xFEE0, x[key], 24 + 24 * row)
      struct.pack_into("<H8B", overlay.data, 0xA1F8 + 10 * key, *position, up, down, left, right, top, bottom)

  # The kana lists are interleaved with category data. Reuse only their ranges and the unused key slots.
  spans = [
    (0x824A, 0x8266),
    (0x827C, 0x84EE),
    (0x8524, 0x8680),
    (0x86C4, 0x874C),
    (0x87F8, 0x896E),
    (0x8A34, 0x8CD2),
    (0x8D50, 0x8E6A),
    (0x8EFC, 0x9180),
    (0x9234, 0x93B2),
    (0x9484, 0x955A),
    (0xA1F8 + 10 * len(PMS_KEYS), 0xA3D8),
  ]
  lists = []
  for entries in pms_words(group, NARC(read_bytes(f"out/{game}/data/a/0/0/2"))):
    words = []
    for _, ids in entries:
      if len(ids) > 1:
        words.extend((0xFFFE, len(ids)))  # PMS_WORDID_DUP
      words.extend(ids)
    lists.append([*words, 0xFFFF])
  for key, words in sorted(enumerate(lists), key=lambda pair: -len(pair[1])):
    size = 2 * len(words)
    _, slot = min((end - start, i) for i, (start, end) in enumerate(spans) if end - start >= size)
    start, end = spans[slot]
    struct.pack_into("<I", overlay.data, 0x9180 + key * 4, overlay.ramAddress + start)
    struct.pack_into(f"<{len(words)}H", overlay.data, start, *words)
    spans[slot] = (start + size, end)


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

  build_pms_keyboard(group, game, overlays[110 if group == "BW" else 185])
  keys = {}
  for row, letters in enumerate(QWERTY):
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
