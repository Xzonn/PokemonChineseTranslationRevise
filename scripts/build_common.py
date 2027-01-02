import argparse
import csv
import json
import os
import re
import subprocess
import zipfile
from functools import cache

from construct import Array, Int16ul, PaddedString
from font_common import system_font_inputs
from ndspy._common import crc16
from ndspy.narc import NARC

PATH_CHAR_TABLE = "files/CharTable.txt"
PATH_PINYIN_TABLE = "files/pinyin.txt"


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


@cache
def patch_version() -> str:
  if "XZ_PATCH_VERSION" in os.environ:
    return os.environ["XZ_PATCH_VERSION"]
  return subprocess.check_output(["git", "rev-parse", "HEAD"], encoding="utf8").strip()


def create_metadata(group: str, game: str, output: str):
  metadata = read_json(original_path(group, game, "metadata.json"))
  version = patch_version()
  metadata["version"] = version[:7]
  metadata["isBeta"] = re.fullmatch(r"\d+\.\d+\.\d+", version) is None
  write_bytes(
    f"{output}/metadata.json", json.dumps(metadata, ensure_ascii=False, indent=2).encode("utf8"), if_changed=True
  )


def read_text_list(group: str, folder: str) -> dict[int, tuple[str, str]]:
  with open(f"texts/{group}/{folder}_list.txt", "r", -1, "utf8") as reader:
    return {
      int(index): (source, path.removesuffix(".txt"))
      for index, source, path in csv.reader(reader, delimiter="\t", quoting=csv.QUOTE_NONE)
    }


def read_translations(group: str, name: str, traditional: bool = False) -> dict[int, str]:
  entries = read_json(f"texts/{group}/zh_Hans/{name}.json")
  hant = f"texts/{group}/zh_Hant/{name}.json"
  overrides = {}
  if traditional and os.path.isfile(hant):
    overrides = {entry["key"]: entry["translation"] for entry in read_json(hant)}
  version = patch_version()[:7]
  result = {}
  for entry in entries:
    text = overrides.get(entry["key"]) or entry["translation"]
    result[entry["index"]] = (
      text.replace("\\f\n", "\\f").replace("\\r\n", "\\r").replace("\n", "\\n").replace("${VERSION}", version)
    )
  return result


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


class Build:
  generation: str
  groups: dict
  fonts: dict
  traditional = False
  font_files = ()
  package = staticmethod(package_game)

  def __init__(self, group: str, game: str):
    self.group = group
    self.game = game
    self.output = f"out/{game}"
    self.temp = f"temp/{self.generation}/{game}"
    self.font = self.fonts[group]
    self.scripts = ("scripts/build_common.py", f"scripts/{self.generation}_build.py", "requirements.txt")
    self.archives = {}
    self.copies = {name: original_path(group, game, name) for name in ("md5.txt", "README.md")}
    self.generated = {"arm9.bin", "overarm9.bin", "metadata.json", "banner.bin", f"data/{self.font}"}

  def add_archive(self, resource, replacements=None, jobs=None, texts=None, inputs=()):
    from image_common import image_inputs

    replacements = replacements or {}
    jobs = jobs or []
    texts = texts or {}
    source = original_archives(self.group, self.game)[resource]
    dependencies = [source, *self.scripts, *inputs, *replacements.values(), *image_inputs(jobs)]
    self.archives[resource] = dependencies, replacements, jobs, texts

  def text_inputs(self, source: str, name: str):
    paths = [f"texts/{source}/zh_Hans/{name}.json"]
    hant = f"texts/{source}/zh_Hant/{name}.json"
    if self.traditional and os.path.isfile(hant):
      paths.append(hant)
    if any("${VERSION}" in entry["translation"] for path in paths for entry in read_json(path)):
      paths.append(f"{self.output}/metadata.json")
    return paths

  def resource_inputs(self):
    dependencies = {}
    for resource, (inputs, _, _, texts) in self.archives.items():
      paths = inputs.copy()
      for source, name in texts.values():
        paths.extend(self.text_inputs(source, name))
      dependencies[resource] = paths
    return dependencies

  def make_inputs(self):
    inputs = set(self.copies.values())
    for paths in self.resource_inputs().values():
      inputs.update(paths)
    for base in (f"files/{self.group}", f"textures/{self.group}", f"original_files/{self.group}"):
      inputs.update(folder.replace("\\", "/") for folder, _, _ in os.walk(base))
    for path in list(inputs):
      if path.startswith("out/"):
        continue
      folder = os.path.dirname(path)
      while folder:
        inputs.add(folder)
        folder = os.path.dirname(folder)
    return inputs

  def build_archive(self, resource: str, changed_inputs: bool = False):
    from image_common import import_images

    inputs, replacements, jobs, texts = self.archives[resource]
    archive = NARC.fromFile(inputs[0])
    original = [bytes(member) for member in archive.files]
    for index, path in replacements.items():
      archive.files[index] = read_bytes(path)
    import_images(archive, original, jobs)
    for index, (source, name) in texts.items():
      dependencies = [*inputs, *self.text_inputs(source, name)]
      member = f"{self.temp}/members/{resource}/{index:04}.bin"
      if changed_inputs or outdated(member, dependencies):
        write_bytes(member, self.import_text(source, name, bytes(archive.files[index])))
      archive.files[index] = read_bytes(member)
    self.finish_archive(resource, archive, original)
    write_bytes(f"{self.output}/data/{resource}", archive.save())

  def import_resources(self):
    stamp = f"{self.temp}/resources.stamp"
    previous = set()
    if os.path.isfile(stamp):
      with open(stamp, "r", -1, "utf8") as reader:
        previous = {tuple(row) for row in csv.reader(reader, delimiter="\t")}
    records = set()
    for resource, paths in self.resource_inputs().items():
      current = {("input", resource, path) for path in paths}
      records.update(current)
      changed = current != {row for row in previous if row[:2] == ("input", resource)}
      if changed or outdated(f"{self.output}/data/{resource}", paths):
        self.build_archive(resource, changed)
    for relative, source in self.copies.items():
      target = f"{self.output}/{relative}"
      record = ("copy", target, source)
      records.add(record)
      if record not in previous or outdated(target, [source, *self.scripts]):
        write_bytes(target, read_bytes(source))
    for relative, path in source_files(self.output).items():
      if relative not in self.outputs and relative not in self.generated:
        os.remove(path)
    os.makedirs(self.temp, exist_ok=True)
    with open(stamp, "w", -1, "utf8", None, "\n") as writer:
      csv.writer(writer, delimiter="\t", lineterminator="\n").writerows(sorted(records))

  @classmethod
  def main(cls):
    games = {game: group for group, variants in cls.groups.items() for game in variants}
    parser = argparse.ArgumentParser()
    actions = ("archive", "resources", "inputs", "outputs", "font-inputs", "metadata", "banner", "binaries", "package")
    parser.add_argument("action", choices=(*actions, cls.extra_action))
    parser.add_argument("game", choices=games, nargs="?")
    parser.add_argument("resource", nargs="?")
    args = parser.parse_args()
    action, game = args.action, args.game
    if action == "font-inputs":
      print(" ".join(make_path(path) for path in (*system_font_inputs(), *cls.font_files)))
      return
    group = games[game]
    build = cls(group, game)
    if action == "metadata":
      create_metadata(group, game, build.output)
    elif action == "banner":
      create_banner(group, game, build.output)
    elif action == "package":
      build.package(game)
    elif action == "binaries":
      build.binaries()
    elif action == cls.extra_action:
      build.extra()
    elif action == "archive" and args.resource == build.font:
      archive = NARC.fromFile(original_path(group, game, f"data/{build.font}"))
      build.create_font(archive)
      write_bytes(f"{build.output}/data/{build.font}", archive.save())
    else:
      build.resources()
      build.outputs = {*build.copies, *(f"data/{resource}" for resource in build.archives)}
      if action == "inputs":
        print(" ".join(make_path(path) for path in sorted(build.make_inputs())))
      elif action == "outputs":
        print(" ".join(make_path(f"{build.output}/{path}") for path in sorted(build.outputs)))
      elif action == "archive":
        build.build_archive(args.resource)
      else:
        build.import_resources()


def outdated(target: str, paths: list[str]) -> bool:
  return not os.path.isfile(target) or os.stat(target).st_mtime_ns < max(os.stat(path).st_mtime_ns for path in paths)
