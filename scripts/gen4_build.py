import argparse
import io
import zipfile
from functools import cache

from build_common import (
  create_banner,
  make_path,
  original_archives,
  package_game,
  read_bytes,
  source_files,
  write_bytes,
)
from font_common import system_font_inputs
from gen4_binaries import build_binaries
from gen4_eoo import build_eoo
from gen4_font import create_font
from gen4_text import import_messages, read_messages
from image_common import image_inputs, import_images, read_image_config
from ndspy.narc import NARC

GROUPS = {"DP": ("D", "P"), "Pt": ("Pt",), "HGSS": ("HG", "SS")}
FONTS = {"DP": "graphic/font.narc", "Pt": "graphic/pl_font.narc", "HGSS": "a/0/1/6"}
MESSAGES = {"DP": "msgdata/msg.narc", "Pt": "msgdata/pl_msg.narc", "HGSS": "a/0/2/7"}
ZUKAN_DATA = "application/zukanlist/zkn_data/zukan_data.narc"
SHARED_TEXTURES = {
  "Pt": {
    "application/zukanlist/zkn_data/zukan_data_gira.narc": ZUKAN_DATA,
    "battle/graphic/pl_batt_obj.narc": "battle/graphic/batt_obj.narc",
    "graphic/pl_pst_gra.narc": "graphic/pst_gra.narc",
  },
  "HGSS": {
    "a/0/0/8": "battle/graphic/batt_obj.narc",
    "a/0/3/1": "data/namein.narc",
    "a/0/3/9": "graphic/pst_gra.narc",
    "a/0/6/7": "graphic/zukan.narc",
  },
}


@cache
def texture_files(group: str, game: str):
  archives = {}
  images = read_image_config(group, game)
  shared = read_image_config("DP", "D") if group != "DP" else images
  for resource in original_archives(group, game):
    if resource in (FONTS[group], MESSAGES[group]):
      continue
    source = SHARED_TEXTURES.get(group, {}).get(resource)
    if group == "Pt" and resource not in images:
      source = source or resource
    files = {}
    if (source or resource) == ZUKAN_DATA:
      files = {
        int(name[:-4]): path
        for name, path in source_files(f"textures/DP/{ZUKAN_DATA}").items()
        if name.endswith(".bin")
      }
    jobs = shared.get(source, []) if source else images.get(resource, [])
    if source == "battle/graphic/batt_obj.narc" and resource != source:
      jobs = [
        dict(job, graphics=job["graphics"] + 64, cells=242, palette=74) for job in jobs if 155 <= job["graphics"] <= 177
      ]
    if files or jobs:
      archives[resource] = files, jobs
  return archives


def build_archive(group: str, game: str, resource: str):
  archive = NARC.fromFile(f"original_files/{group}/data/{resource}")
  if resource == FONTS[group]:
    create_font(archive)
  elif resource == MESSAGES[group]:
    import_messages(archive, read_messages(group, game.endswith("_J")))
  else:
    files, jobs = texture_files(group, game)[resource]
    import_images(archive, archive.files.copy(), jobs)
    for index, path in files.items():
      archive.files[index] = read_bytes(path)
  write_bytes(f"out/{game}/data/{resource}", archive.save())


def build_resources(group: str, game: str):
  output = f"out/{game}"
  original = f"original_files/{group}/{game}"
  for name in ("md5.txt", "metadata.json", "README.md"):
    write_bytes(f"{output}/{name}", read_bytes(f"{original}/{name}"))
  for name, path in source_files(f"{original}/preprocessing").items():
    write_bytes(f"{output}/preprocessing/{name}", read_bytes(path))
  create_banner(group, game, output)

  primary = GROUPS[group][0]
  textures = texture_files(group, primary)
  if game == primary:
    for resource in textures:
      build_archive(group, game, resource)
    for folder in ("data", "dwc"):
      write_bytes(f"{output}/data/{folder}/utility.bin", read_bytes("files/utility.bin"))
  else:
    for resource in [*textures, "data/utility.bin", "dwc/utility.bin", FONTS[group], MESSAGES[group]]:
      write_bytes(f"{output}/data/{resource}", read_bytes(f"out/{primary}/data/{resource}"))
    if group == "DP":
      write_bytes(f"{output}/data/data/eoo.dat", read_bytes(f"out/{primary}/data/data/eoo.dat"))


def package_japanese_names():
  with zipfile.ZipFile("out/Patches-J.zip", "w", zipfile.ZIP_DEFLATED) as patches:
    for group, resource in MESSAGES.items():
      game = f"{group}_J"
      buffer = io.BytesIO()
      with zipfile.ZipFile(buffer, "w", zipfile.ZIP_DEFLATED) as patch:
        patch.write(f"out/{game}/data/{resource}", f"data/{resource}")
      patches.writestr(f"Patch-{game}.xzp", buffer.getvalue())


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
      "binaries",
      "eoo",
      "package",
      "japanese-names",
    ],
  )
  games = {game: group for group, variants in GROUPS.items() for game in (*variants, f"{group}_J")}
  parser.add_argument("game", nargs="?", choices=games)
  parser.add_argument("resource", nargs="?")
  arguments = parser.parse_args()
  if arguments.action == "font-inputs":
    print(" ".join(make_path(path) for path in system_font_inputs()))
  elif arguments.action == "japanese-names":
    package_japanese_names()
  else:
    game = arguments.game
    group = games[game]
    if arguments.action == "archive":
      build_archive(group, game, arguments.resource)
    elif arguments.action == "resources":
      build_resources(group, game)
    elif arguments.action == "inputs":
      inputs = set()
      for files, jobs in texture_files(group, game).values():
        inputs.update(files.values())
        inputs.update(image_inputs(jobs))
      print(" ".join(make_path(path) for path in sorted(inputs)))
    elif arguments.action == "outputs":
      print(" ".join(sorted(texture_files(group, game))))
    elif arguments.action == "binaries":
      build_binaries(group, game)
    elif arguments.action == "eoo":
      build_eoo(group, game, FONTS[group])
    else:
      package_game(game)
