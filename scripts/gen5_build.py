import os
import shutil
import zipfile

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
from ndspy.narc import NARC


def copy_files(source: str, destination: str):
  for folder, _, names in os.walk(source):
    relative = os.path.relpath(folder, source).replace("\\", "/")
    for name in names:
      target = f"{destination}/{relative}/{name}"
      os.makedirs(os.path.dirname(target), exist_ok=True)
      shutil.copyfile(f"{folder}/{name}", target)


def import_text(group: str, path: str, data: bytes) -> bytes:
  text = TextGen5(data)
  entries = read_json(f"texts/{group}/zh_Hans/{path}.json")
  for section in range(text.section_count):
    for entry in entries:
      text.texts[section][entry["index"]] = (
        entry["translation"].replace("\\f\n", "\\f").replace("\\r\n", "\\r").replace("\n", "\\n")
      )
  return text.save()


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
    elif resource == "a/0/2/3":
      characters = read_characters()
      for index in range(3):
        archive.files[index] = create_font(bytes(archive.files[index]), characters, index)
    write_bytes(f"{output}/data/{resource}", archive.save())
  for name in ["md5.txt", "metadata.json"]:
    write_bytes(f"{output}/{name}", read_bytes(original_path(group, game, name)))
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
