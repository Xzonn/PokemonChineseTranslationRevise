import re
import struct

from build_common import read_translations


def import_text(group: str, path: str, data: bytes) -> bytes:
  text = TextGen5(data)
  translations = read_translations(group, path)
  for section, lines in enumerate(text.texts):
    entries = read_translations(group, path, traditional=True) if section == 1 else translations
    for index, translated in entries.items():
      lines[index] = translated
  return text.save()


class TextGen5:
  def __init__(self, data: bytes):
    self.data = data
    self.section_count, self.entry_count, _, self.unknown = struct.unpack_from("<HHII", data)
    self.section_offsets = struct.unpack_from(f"<{self.section_count}I", data, 12)
    self.texts = []
    self.keys = []
    self.attributes = []
    for section_offset in self.section_offsets:
      texts, keys, attributes = [], [], []
      for index in range(self.entry_count):
        offset, length, attribute = struct.unpack_from("<IHH", data, section_offset + 4 + index * 8)
        chars = list(struct.unpack_from(f"<{length}H", data, section_offset + offset))
        key = chars[-1] ^ 0xFFFF
        for position in range(len(chars) - 1, -1, -1):
          chars[position] ^= key
          if position == 0:
            keys.append(key)
          key = ((key >> 3) | (key << 13)) & 0xFFFF
        texts.append(self.decode(chars))
        attributes.append(attribute)
      self.texts.append(texts)
      self.keys.append(keys)
      self.attributes.append(attributes)

  @staticmethod
  def decode(chars: list[int]) -> str:
    output = []
    position = 0
    while position < len(chars):
      char = chars[position]
      if 20 < char <= 0xFFF0 and char != 0xF000:
        output.append(chr(char))
      elif char == 0xFFFE:
        output.append("\\n")
      elif char == 0xF000:
        command, count = chars[position + 1 : position + 3]
        if command == 0xBE00:
          output.append("\\r")
        elif command == 0xBE01:
          output.append("\\f")
        else:
          arguments = chars[position + 3 : position + 3 + count]
          output.append(f"[{','.join(f'{value:04X}' for value in [command, *arguments])}]")
        position += 2 + count
      elif char != 0xFFFF:
        output.append(f"\\x{char:04X}")
      position += 1
    return "".join(output)

  @staticmethod
  def encode(text: str, key: int) -> bytes:
    chars = []
    position = 0
    while position < len(text):
      char = text[position]
      if char == "\\":
        escape = text[position + 1]
        if escape in "rf":
          chars.extend([0xF000, 0xBE00 if escape == "r" else 0xBE01, 0])
        elif escape == "n":
          chars.append(0xFFFE)
        elif escape == "x":
          if text[position + 2] == "{":
            chars.append(ord("\\"))
            position += 1
            continue
          value = int(text[position + 2 : position + 6], 16)
          if value != 0xFFFF:
            chars.append(value)
          position += 4
        else:
          raise ValueError(f"Unknown text escape: \\{escape}")
        position += 2
        continue
      if char == "[":
        control = re.match(r"\[([0-9A-Fa-f]{4}(?:,[0-9A-Fa-f]{4})*)\]", text[position:])
        values = [int(value, 16) for value in control[1].split(",")]
        chars.extend([0xF000, values[0], len(values) - 1, *values[1:]])
        position += len(control[0])
        continue
      chars.extend(struct.unpack(f"<{len(char.encode('utf-16le')) // 2}H", char.encode("utf-16le")))
      position += 1
    chars.append(0xFFFF)
    encrypted = []
    for char in chars:
      encrypted.append(char ^ key)
      key = ((key << 3) | (key >> 13)) & 0xFFFF
    return struct.pack(f"<{len(encrypted)}H", *encrypted)

  def save(self) -> bytes:
    sections = []
    for section, texts in enumerate(self.texts):
      encoded = [self.encode(text, self.keys[section][index]) for index, text in enumerate(texts)]
      length = sum(len(data) for data in encoded)
      if length % 4 == 2:
        key = self.keys[section][-1]
        for _ in range(len(encoded[-1]) // 2):
          key = ((key << 3) | (key >> 13)) & 0xFFFF
        encoded[-1] += struct.pack("<H", 0xFFFF ^ key)
      offset = 4 + 8 * self.entry_count
      entries = bytearray(struct.pack("<I", offset + sum(len(data) for data in encoded)))
      for index, data in enumerate(encoded):
        entries.extend(struct.pack("<IHH", offset, len(data) // 2, self.attributes[section][index]))
        offset += len(data)
      sections.append(bytes(entries) + b"".join(encoded))
    offset = self.section_offsets[0]
    header = bytearray(
      struct.pack("<HHII", self.section_count, self.entry_count, max(map(len, sections)), self.unknown)
    )
    for section in sections:
      header.extend(struct.pack("<I", offset))
      offset += len(section)
    return bytes(header) + self.data[len(header) : self.section_offsets[0]] + b"".join(sections)
