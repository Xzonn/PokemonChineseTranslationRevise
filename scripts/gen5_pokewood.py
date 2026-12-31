import argparse
import json
import os
from binascii import crc_hqx

from build_common import read_json, write_bytes
from construct import FixedSized, GreedyString, Int32ul, NullTerminated, Pointer
from ndspy.narc import NARC

NAME = NullTerminated(GreedyString("utf-16-le"), term=b"\xff\xff")
FIELDS = [(0x1EE, 22), (0x204, 16), (0x460, 16)]


class TextPokewood:
  def __init__(self, data: bytes):
    self.data = data
    self.section_count = 1
    self.texts = [[Pointer(offset, FixedSized(size, NAME)).parse(data) for offset, size in FIELDS]]

  def save(self) -> bytes:
    data = bytearray(self.data)
    for text, (offset, size) in zip(self.texts[0], FIELDS):
      encoded = FixedSized(size, NAME).build(text)
      length = len(text.encode("utf-16-le")) + 2
      data[offset : offset + length] = encoded[:length]
    data[0x4B0:0x4B4] = Int32ul.build(crc_hqx(data[:0x4B0], 0xFFFF))
    return bytes(data)


def export_texts():
  archive = NARC.fromFile("original_files/B2W2/data/a/2/6/9")
  text = TextPokewood(bytes(archive.files[41]))
  entries = [
    {
      "key": f"B2W2_a_2_6_9_0041_{index:04}",
      "original": value,
      "translation": value,
      "index": index,
    }
    for index, value in enumerate(text.texts[0])
  ]
  for language in ["ja", "zh_Hans"]:
    path = f"texts/B2W2/{language}/a/2/6/9/0041.json"
    if os.path.exists(path):
      continue
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", -1, "utf8", None, "\n") as writer:
      json.dump(entries, writer, ensure_ascii=False, indent=2)


def import_text(data: bytes) -> bytes:
  text = TextPokewood(data)
  entries = read_json("texts/B2W2/zh_Hans/a/2/6/9/0041.json")
  for entry in entries:
    text.texts[0][entry["index"]] = entry["translation"]
  return text.save()


if __name__ == "__main__":
  parser = argparse.ArgumentParser()
  commands = parser.add_subparsers(dest="command", required=True)
  commands.add_parser("export")
  commands.add_parser("import").add_argument("output")
  arguments = parser.parse_args()
  if arguments.command == "export":
    export_texts()
  else:
    archive = NARC.fromFile("original_files/B2W2/data/a/2/6/9")
    write_bytes(arguments.output, import_text(bytes(archive.files[41])))
