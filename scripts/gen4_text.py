import csv
import struct

from create_pinyin_table import read_encoding_table_reverse
from helper import DIR_TEMP, PATH_CHAR_TABLE
from ndspy.narc import NARC

ESCAPES = {"n": 0xE000, "f": 0x25BC, "r": 0x25BD}


def read_messages(group: str) -> dict[int, dict[int, str]]:
  messages = {}
  with open(f"{DIR_TEMP}/{group}/messages.txt", "r", -1, "utf8") as reader:
    for row in csv.reader(reader, delimiter="\t", quoting=csv.QUOTE_NONE):
      if row[0].startswith("#"):
        continue
      if len(row) == 1:
        index = int(row[0])
        messages[index] = {}
      else:
        messages[index][int(row[0])] = row[1]
  return messages


def encode(text: str, table: dict[str, int]) -> list[int]:
  values = []
  position = 0
  while position < len(text):
    char = text[position]
    if char == "\\":
      escape = text[position + 1]
      if escape in ESCAPES:
        values.append(ESCAPES[escape])
        position += 2
      elif escape in "vx":
        if escape == "v":
          values.append(0xFFFE)
        values.append(int(text[position + 2 : position + 6], 16))
        position += 6
      else:
        raise ValueError(f"Unknown text escape: \\{escape}")
    elif char == "[":
      end = text.index("]", position)
      command, *args = [int(value, 16) for value in text[position + 1 : end].split(",")]
      values.extend([0xFFFE, command, len(args), *args])
      position = end + 1
    else:
      values.append(table.get(char, 0))
      position += 1
  values.append(0xFFFF)
  return values


def import_messages(archive: NARC, messages: dict[int, dict[int, str]]):
  table = read_encoding_table_reverse(PATH_CHAR_TABLE)
  for index, entries in messages.items():
    data = archive.files[index]
    count, key = struct.unpack_from("<HH", data)
    count = max(count, max(entries) + 1)
    output = bytearray(4 + 8 * count)
    struct.pack_into("<HH", output, 0, count, key)
    for line in range(count):
      offset = 4 + 8 * line
      mask = ((key * 0x2FD * (line + 1)) & 0xFFFF) * 0x10001
      if line in entries:
        seed = 0x91BD3 * (line + 1)
        values = encode(entries[line], table)
        words = [value ^ ((seed + i * 0x493D) & 0xFFFF) for i, value in enumerate(values)]
        record = struct.pack(f"<{len(words)}H", *words)
      else:
        start, size = struct.unpack_from("<II", data, offset)
        start ^= mask
        size ^= mask
        record = data[start : start + size * 2]
      struct.pack_into("<II", output, offset, len(output) ^ mask, (len(record) // 2) ^ mask)
      output.extend(record)
    archive.files[index] = bytes(output)
