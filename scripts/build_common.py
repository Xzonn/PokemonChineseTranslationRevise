import json
import os
import zipfile
from functools import cache

from construct import Array, Int16ul, PaddedString
from ndspy._common import crc16


def write_bytes(path: str, data: bytes, *, if_changed: bool = False):
  if if_changed and os.path.isfile(path) and read_bytes(path) == data:
    return
  os.makedirs(os.path.dirname(path), exist_ok=True)
  with open(path, "wb") as writer:
    writer.write(data)


def read_bytes(path: str) -> bytes:
  with open(path, "rb") as reader:
    return reader.read()


def read_json(path: str):
  with open(path, "r", -1, "utf8") as reader:
    return json.load(reader)


def original_path(group: str, game: str, path: str) -> str:
  variant = f"original_files/{group}/{game}/{path}"
  return variant if os.path.isfile(variant) else f"original_files/{group}/{path}"


def source_files(source: str):
  files = {}
  for folder, _, names in os.walk(source):
    for name in names:
      path = f"{folder}/{name}".replace("\\", "/")
      files[os.path.relpath(path, source).replace("\\", "/")] = path
  return files


@cache
def original_archives(group: str, game: str):
  archives = {}
  for base in [f"original_files/{group}/data", f"original_files/{group}/{game}/data"]:
    archives.update(source_files(base))
  return {resource: path for resource, path in archives.items() if read_bytes(path)[:4] == b"NARC"}


def make_path(path: str):
  return path.replace("\\", "/").replace("$", "$$").replace("#", "\\#").replace(" ", "\\ ").replace(":", "\\:")


def prepare_message(text: str, version: str) -> str:
  return text.replace("\\f\n", "\\f").replace("\\r\n", "\\r").replace("\n", "\\n").replace("${VERSION}", version)


def create_banner(group: str, game: str, output: str):
  banner = bytearray(read_bytes(original_path(group, game, "banner.bin")))
  version = Int16ul.parse(banner)
  title = f"{read_json(f'{output}/metadata.json')['name']}\nNintendo"
  banner[0x240:0x840] = Array(6, PaddedString(0x100, "utf-16-le")).build([title] * 6)
  for index, end in enumerate((0x840, 0x940, 0xA40), 1):
    if version >= index:
      banner[index * 2 : index * 2 + 2] = Int16ul.build(crc16(banner[0x20:end]))
  write_bytes(f"{output}/banner.bin", bytes(banner))


def package_game(game: str):
  output = f"out/{game}"
  patch = f"out/Patch-{game}.xzp"
  with zipfile.ZipFile(patch, "w", zipfile.ZIP_DEFLATED) as archive:
    for folder, _, names in os.walk(output):
      for name in sorted(names):
        path = f"{folder}/{name}"
        archive.write(path, os.path.relpath(path, output).replace("\\", "/"))
  print(f"Created: {patch}")
