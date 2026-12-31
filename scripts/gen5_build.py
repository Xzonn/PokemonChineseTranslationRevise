import argparse
import csv
import json
import os
import re
import subprocess
import sys
import zipfile
from functools import cache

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
from gen5_download import DOWNLOAD_FILES, DOWNLOAD_OVERLAYS, build_download
from gen5_font import create_font, create_font_index, read_characters
from gen5_image import import_images, read_image_config
from gen5_memory_link import LINK_FILES, build_memory_link
from gen5_pinyin import build_pinyin, create_pinyin_data, overlay_indices
from gen5_pokewood import import_text as import_pokewood_text
from gen5_sort import DEX_ARCHIVES, SORT_OVERLAYS, build_pms_messages, build_sort, pokemon_order, pokemon_path
from gen5_text import TextGen5
from ndspy._common import crc16
from ndspy.narc import NARC
from PIL import ImageFont

PATCH_VERSION = os.environ.get("XZ_PATCH_VERSION")
if PATCH_VERSION is None:
  PATCH_VERSION = subprocess.check_output(["git", "rev-parse", "HEAD"], encoding="utf8").strip()


def source_files(source: str):
  files = {}
  for folder, _, names in os.walk(source):
    for name in names:
      path = f"{folder}/{name}".replace("\\", "/")
      files[os.path.relpath(path, source).replace("\\", "/")] = path
  return files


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
  write_bytes(
    f"{output}/metadata.json", json.dumps(metadata, ensure_ascii=False, indent=2).encode("utf8"), if_changed=True
  )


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


@cache
def original_archives(group: str, game: str):
  archives = {}
  for base in [f"original_files/{group}/data", f"original_files/{group}/{game}/data"]:
    archives.update(source_files(base))
  return {resource: path for resource, path in archives.items() if read_bytes(path)[:4] == b"NARC"}


def font_inputs():
  return [
    *(ImageFont.truetype(name, 12).path.replace("\\", "/") for name in ("simsun.ttc", "msgothic.ttc")),
    sys.modules["ndspy.nftr"].__file__.replace("\\", "/"),
  ]


def archive_inputs(group: str, game: str, resource: str):
  inputs = [
    original_archives(group, game)[resource],
    "scripts/gen5_build.py",
    "scripts/gen5_common.py",
    "requirements.txt",
  ]
  replacements = {}
  for base in [f"textures/{group}/{resource}", f"textures/{group}/{game}/{resource}"]:
    replacements.update(
      {int(name[:-4]): path for name, path in source_files(base).items() if name.endswith(".bin") and "/" not in name}
    )
  inputs.extend(replacements.values())
  jobs = read_image_config(group, game).get(resource, [])
  if jobs:
    inputs.extend(["textures/images.json", "scripts/gen5_image.py"])
    for job in jobs:
      if "palette_source" in job:
        inputs.append(job["palette_source"])
      for view in [job, *job.get("screens", []), *job.get("frames", []), *job.get("parts", [])]:
        for key in ("png", "layout"):
          if isinstance(view.get(key), str):
            inputs.append(f"textures/{view[key]}")
  texts = {}
  if resource in TEXT_ARCHIVES:
    folder = TEXT_ARCHIVES[resource]
    inputs.extend([f"texts/{group}/{folder}_list.txt", "scripts/gen5_text.py"])
    if resource == "a/0/0/2":
      inputs.append("scripts/gen5_sort.py")
    texts = read_text_list(group, folder)
  elif resource == DEX_ARCHIVES[group]:
    inputs.extend(["scripts/gen5_sort.py", f"texts/{group}/messages_common_list.txt", pokemon_path(group)])
  elif group == "B2W2" and resource in EMBEDDED_TEXTS:
    index = EMBEDDED_TEXTS[resource]
    texts[index] = (group, f"{resource}/{index:04}")
    inputs.append("scripts/gen5_text.py")
  elif group == "B2W2" and resource == "a/2/6/9":
    inputs.extend(["scripts/gen5_pokewood.py", "texts/B2W2/zh_Hans/a/2/6/9/0041.json"])
  elif resource == "a/0/2/3":
    inputs.extend(["scripts/gen5_font.py", "scripts/helper.py", "files/CharTable.txt", "files/fonts/Zfull-GB.ttf"])
    inputs.extend(font_inputs())
  return inputs, replacements, jobs, texts


def text_inputs(group: str, name: str, game: str):
  inputs = [f"texts/{group}/zh_Hans/{name}.json"]
  hant = f"texts/{group}/zh_Hant/{name}.json"
  if os.path.isfile(hant):
    inputs.append(hant)
  if any("${VERSION}" in entry["translation"] for path in inputs for entry in read_json(path)):
    inputs.append(f"out/{game}/metadata.json")
  return inputs


def build_archive(group: str, game: str, resource: str, changed_inputs: bool = False):
  inputs, replacements, jobs, texts = archive_inputs(group, game, resource)
  archive = NARC(read_bytes(inputs[0]))
  original = [bytes(member) for member in archive.files]
  for index, path in replacements.items():
    archive.files[index] = read_bytes(path)
  import_images(archive, original, jobs)
  for index, (source, name) in texts.items():
    dependencies = [*inputs, *text_inputs(source, name, game)]
    cache = f"temp/gen5/{game}/members/{resource}/{index:04}.bin"
    if (
      changed_inputs
      or not os.path.isfile(cache)
      or os.stat(cache).st_mtime_ns < max(os.stat(path).st_mtime_ns for path in dependencies)
    ):
      write_bytes(cache, import_text(source, name, bytes(archive.files[index])))
    archive.files[index] = read_bytes(cache)
  if resource == "a/0/0/2":
    build_pms_messages(group, archive)
  elif resource == DEX_ARCHIVES[group]:
    order, initials = pokemon_order(group)
    archive.files[1] = archive.files[1][:1] + bytes(initials[1:])
    archive.files[5] = Array(len(order), Int16ul).build(order)
  elif group == "B2W2" and resource == "a/2/6/9":
    archive.files[41] = import_pokewood_text(original[41])
  elif group == "B2W2" and resource == "a/0/5/6":
    archive.files[854] = fix_aspertia_mother(original[854])
  elif resource == "a/0/2/3":
    characters = read_characters()
    for index in range(3):
      archive.files[index] = create_font(bytes(archive.files[index]), characters, index)
    archive.files.append(create_font_index(archive.files[0]))
  write_bytes(f"out/{game}/data/{resource}", archive.save())


def package_game(game: str):
  output = f"out/{game}"
  patch = f"out/Patch-{game}.xzp"
  with zipfile.ZipFile(patch, "w", zipfile.ZIP_DEFLATED) as archive:
    for folder, _, names in os.walk(output):
      for name in sorted(names):
        path = f"{folder}/{name}"
        archive.write(path, os.path.relpath(path, output).replace("\\", "/"))
  print(f"Created: {patch}")


def make_path(path: str):
  return path.replace("\\", "/").replace("$", "$$").replace("#", "\\#").replace(" ", "\\ ").replace(":", "\\:")


def resource_files(group: str, game: str):
  output = f"out/{game}"
  copies = {}
  for name in os.listdir(f"files/{group}"):
    if name not in {"fonts", "sort.json", *GROUPS[group]}:
      source = f"files/{group}/{name}"
      if os.path.isdir(source):
        copies.update({f"{name}/{path}": value for path, value in source_files(source).items()})
      else:
        copies[name] = source
  copies.update(source_files(f"files/{group}/{game}"))
  copies["data/dwc/utility.bin"] = "files/utility-gen-5.bin"
  copies["md5.txt"] = original_path(group, game, "md5.txt")
  copies["README.md"] = original_path(group, game, "README.md")
  archives = {resource: path for resource, path in original_archives(group, game).items() if resource != "a/0/2/3"}
  for resource in archives:
    copies.pop(f"data/{resource}", None)

  indices = set(overlay_indices(group).values()) | SORT_OVERLAYS[group] | {DOWNLOAD_OVERLAYS[group]}
  for relative in [
    "arm9.bin",
    "overarm9.bin",
    "metadata.json",
    "banner.bin",
    *(f"data/dl_rom/{name}" for name in DOWNLOAD_FILES),
    *(f"overlay/overlay_{index:04}.bin" for index in indices),
  ]:
    copies.pop(relative, None)
  copies.pop("data/a/0/2/3", None)
  return archives, {f"{output}/{relative}": source for relative, source in copies.items()}


def resource_inputs(group: str, game: str):
  archives, copies = resource_files(group, game)
  dependencies = {}
  for resource in archives:
    inputs, _, _, texts = archive_inputs(group, game, resource)
    for source, name in texts.values():
      inputs.extend(text_inputs(source, name, game))
    dependencies[resource] = inputs
  return archives, copies, dependencies


def import_resources(group: str, game: str):
  output = f"out/{game}"
  stamp = f"temp/gen5/{game}/resources.stamp"
  previous = set()
  if os.path.isfile(stamp):
    with open(stamp, "r", -1, "utf8") as reader:
      previous = {tuple(row) for row in csv.reader(reader, delimiter="\t")}
  archives, copies, dependencies = resource_inputs(group, game)
  inputs = set()
  outputs = set(copies)
  for resource in sorted(archives):
    records = {("input", resource, path) for path in dependencies[resource]}
    inputs.update(records)
    changed_inputs = records != {row for row in previous if row[:2] == ("input", resource)}
    target = f"{output}/data/{resource}"
    if (
      changed_inputs
      or not os.path.isfile(target)
      or os.stat(target).st_mtime_ns < max(os.stat(path).st_mtime_ns for path in dependencies[resource])
    ):
      build_archive(group, game, resource, changed_inputs)
    outputs.add(target)
  for target, source in copies.items():
    record = ("copy", target, source)
    inputs.add(record)
    if (
      record not in previous
      or not os.path.isfile(target)
      or os.stat(target).st_mtime_ns
      < max(os.stat(path).st_mtime_ns for path in (source, "scripts/gen5_build.py", "scripts/gen5_common.py"))
    ):
      write_bytes(target, read_bytes(source))
  indices = set(overlay_indices(group).values()) | SORT_OVERLAYS[group] | {DOWNLOAD_OVERLAYS[group]}
  if group == "BW":
    indices.update((88, 237, 238, 239))
    outputs.update(f"{output}/data/dl_rom/{name}" for name in LINK_FILES)
  expected = outputs | {
    f"{output}/arm9.bin",
    f"{output}/overarm9.bin",
    f"{output}/metadata.json",
    f"{output}/banner.bin",
    f"{output}/data/a/0/2/3",
    *(f"{output}/data/dl_rom/{name}" for name in DOWNLOAD_FILES),
    *(f"{output}/overlay/overlay_{index:04}.bin" for index in sorted(indices)),
  }
  for relative, path in source_files(output).items():
    if path not in expected:
      os.remove(path)
  os.makedirs(os.path.dirname(stamp), exist_ok=True)
  with open(stamp, "w", -1, "utf8", None, "\n") as writer:
    csv.writer(writer, delimiter="\t", lineterminator="\n").writerows(
      sorted(inputs | {("output", "", path) for path in outputs})
    )


if __name__ == "__main__":
  parser = argparse.ArgumentParser()
  parser.add_argument(
    "action",
    choices=[
      "archive",
      "resources",
      "inputs",
      "outputs",
      "font-inputs",
      "metadata",
      "banner",
      "pinyin-data",
      "binaries",
      "package",
    ],
  )
  parser.add_argument("game", choices=[game for games in GROUPS.values() for game in games])
  parser.add_argument("arguments", nargs="*")
  arguments = parser.parse_args()
  game = arguments.game
  group = "BW" if game in GROUPS["BW"] else "B2W2"
  if arguments.action == "archive":
    build_archive(group, game, arguments.arguments[0])
  elif arguments.action == "resources":
    import_resources(group, game)
  elif arguments.action == "inputs":
    _, copies, dependencies = resource_inputs(group, game)
    inputs = set(copies.values()) | {path for paths in dependencies.values() for path in paths}
    for base in (f"files/{group}", f"textures/{group}", f"original_files/{group}"):
      inputs.update(folder.replace("\\", "/") for folder, _, _ in os.walk(base))
    for path in list(inputs):
      if path.startswith("out/"):
        continue
      folder = os.path.dirname(path)
      while folder:
        inputs.add(folder)
        folder = os.path.dirname(folder)
    print(" ".join(make_path(path) for path in sorted(inputs)))
  elif arguments.action == "outputs":
    archives, copies = resource_files(group, game)
    print(
      " ".join(make_path(path) for path in sorted([*copies, *(f"out/{game}/data/{resource}" for resource in archives)]))
    )
  elif arguments.action == "font-inputs":
    print(" ".join(make_path(path) for path in font_inputs()))
  elif arguments.action == "metadata":
    create_metadata(group, game, f"out/{game}")
  elif arguments.action == "banner":
    create_banner(group, game, f"out/{game}")
  elif arguments.action == "pinyin-data":
    create_pinyin_data(game)
    write_bytes(f"temp/gen5/{game}/pinyin-data.stamp", b"")
  elif arguments.action == "binaries":
    write_bytes(f"out/{game}/overarm9.bin", read_bytes(original_path(group, game, "overarm9.bin")))
    build_sort(game)
    build_pinyin(game)
    build_download(game)
    if group == "BW":
      build_memory_link(game, import_text)
  else:
    package_game(game)
