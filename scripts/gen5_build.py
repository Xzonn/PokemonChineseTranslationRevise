import json
import os
import re
import shutil
import subprocess
import zipfile

from construct import Array, Int16ul, Int32sl, PaddedString
from gen5_common import (
  EMBEDDED_TEXTS,
  GROUPS,
  TEXT_ARCHIVES,
  original_path,
  read_bytes,
  read_json,
  read_text_list,
  write_bytes,
)
from gen5_font import create_font, read_characters
from gen5_image import import_images, read_image_config
from gen5_pinyin import build_pinyin
from gen5_pokewood import import_text as import_pokewood_text
from gen5_sort import build_sort
from gen5_text import TextGen5
from ndspy._common import crc16
from ndspy.narc import NARC

PATCH_VERSION = os.environ.get("XZ_PATCH_VERSION")
if PATCH_VERSION is None:
  PATCH_VERSION = subprocess.check_output(["git", "rev-parse", "HEAD"], encoding="utf8").strip()


def copy_files(source: str, destination: str):
  for folder, _, names in os.walk(source):
    relative = os.path.relpath(folder, source).replace("\\", "/")
    for name in names:
      target = f"{destination}/{relative}/{name}"
      os.makedirs(os.path.dirname(target), exist_ok=True)
      shutil.copyfile(f"{folder}/{name}", target)


def import_text(group: str, path: str, data: bytes) -> bytes:
  version = PATCH_VERSION[:7]
  text = TextGen5(data)
  entries = read_json(f"texts/{group}/zh_Hans/{path}.json")
  hant_path = f"texts/{group}/zh_Hant/{path}.json"
  hant_entries = (
    {entry["key"]: entry["translation"] for entry in read_json(hant_path)} if os.path.isfile(hant_path) else {}
  )
  for section in range(text.section_count):
    for entry in entries:
      translated = entry["translation"]
      if section == 1:
        translated = hant_entries.get(entry["key"]) or translated
      text.texts[section][entry["index"]] = (
        translated.replace("\\f\n", "\\f").replace("\\r\n", "\\r").replace("\n", "\\n").replace("${VERSION}", version)
      )
  return text.save()


def create_metadata(group: str, game: str, output: str):
  metadata = read_json(original_path(group, game, "metadata.json"))
  metadata["version"] = PATCH_VERSION[:7]
  metadata["isBeta"] = re.fullmatch(r"\d+\.\d+\.\d+", PATCH_VERSION) is None
  write_bytes(f"{output}/metadata.json", json.dumps(metadata, ensure_ascii=False, indent=2).encode("utf8"))


def create_banner(group: str, game: str, output: str):
  banner = bytearray(read_bytes(original_path(group, game, "banner.bin")))
  title = f"{read_json(f'{output}/metadata.json')['name']}\nNintendo"
  banner[0x240:0x840] = Array(6, PaddedString(0x100, "utf-16-le")).build([title] * 6)
  for offset, end in [(2, 0x840), (4, 0x940), (6, 0xA40)]:
    banner[offset : offset + 2] = Int16ul.build(crc16(banner[0x20:end]))
  write_bytes(f"{output}/banner.bin", bytes(banner))


def fix_aspertia_mother(data: bytes) -> bytes:
  script = bytearray(data)
  message = data[0x1059:0x1065]
  # 领取城镇地图会覆盖名称缓冲区 2，送别前重新写入初始宝可梦名称。
  script[0x1059:0x1065] = Int16ul.build(4) + Int32sl.build(len(data) - 0x105F) + Array(3, Int16ul).build([0, 0, 0])
  script.extend(data[0xE9A:0xEDB])
  script.extend(message)
  script.extend(Int16ul.build(5))
  return bytes(script)


def build_game(group: str, game: str):
  output = f"out/{game}"
  images = read_image_config(group, game)
  text_lists = {folder: read_text_list(group, folder) for folder in TEXT_ARCHIVES.values()}
  for name in os.listdir(f"files/{group}"):
    if name in {"fonts", "sort.json", *GROUPS[group]}:
      continue
    source = f"files/{group}/{name}"
    if os.path.isdir(source):
      copy_files(source, f"{output}/{name}")
    else:
      write_bytes(f"{output}/{name}", read_bytes(source))
  copy_files(f"files/{group}/{game}", output)
  write_bytes(f"{output}/data/dwc/utility.bin", read_bytes("files/utility-gen-5.bin"))

  archives = {}
  for base in [f"original_files/{group}/data", f"original_files/{group}/{game}/data"]:
    for folder, _, names in os.walk(base):
      for name in names:
        path = f"{folder}/{name}"
        relative = os.path.relpath(path, base).replace("\\", "/")
        archives[relative] = path
  for resource, path in sorted(archives.items()):
    data = read_bytes(path)
    if data[:4] != b"NARC":
      continue
    archive = NARC(data)
    original = [bytes(member) for member in archive.files]
    for base in [f"textures/{group}", f"textures/{group}/{game}"]:
      for index in range(len(archive.files)):
        replacement = f"{base}/{resource}/{index:04}.bin"
        if os.path.isfile(replacement):
          archive.files[index] = read_bytes(replacement)
    import_images(archive, original, images.get(resource, []))
    if resource in TEXT_ARCHIVES:
      for index, (source_group, name) in text_lists[TEXT_ARCHIVES[resource]].items():
        archive.files[index] = import_text(source_group, name, bytes(archive.files[index]))
    elif group == "B2W2" and resource in EMBEDDED_TEXTS:
      index = EMBEDDED_TEXTS[resource]
      archive.files[index] = import_text(group, f"{resource}/{index:04}", bytes(archive.files[index]))
    elif group == "B2W2" and resource == "a/2/6/9":
      archive.files[41] = import_pokewood_text(original[41])
    elif group == "B2W2" and resource == "a/0/5/6":
      archive.files[854] = fix_aspertia_mother(original[854])
    elif resource == "a/0/2/3":
      characters = read_characters()
      for index in range(3):
        archive.files[index] = create_font(bytes(archive.files[index]), characters, index)
    write_bytes(f"{output}/data/{resource}", archive.save())
  write_bytes(f"{output}/md5.txt", read_bytes(original_path(group, game, "md5.txt")))
  create_metadata(group, game, output)
  create_banner(group, game, output)
  write_bytes(f"{output}/overarm9.bin", read_bytes(original_path(group, game, "overarm9.bin")))
  build_sort(game)
  build_pinyin(game)
  patch = f"out/Patch-{game}.xzp"
  with zipfile.ZipFile(patch, "w", zipfile.ZIP_DEFLATED) as archive:
    for folder, _, names in os.walk(output):
      for name in sorted(names):
        path = f"{folder}/{name}"
        archive.write(path, os.path.relpath(path, output).replace("\\", "/"))
  print(f"Created: {patch}")


def build_group(group: str):
  for game in GROUPS[group]:
    build_game(group, game)
