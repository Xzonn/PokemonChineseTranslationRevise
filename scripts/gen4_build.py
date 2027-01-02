import os
import subprocess
import sys

from build_common import PATH_CHAR_TABLE, Build, original_archives, read_text_list, source_files
from gen4_binaries import OVERLAY_INDICES, build_binaries
from gen4_eoo import build_eoo
from gen4_font import create_font
from gen4_text import import_text
from image_common import read_image_config

GROUPS = {"DP": ("D", "P"), "Pt": ("Pt",), "HGSS": ("HG", "SS")}
FONTS = {"DP": "graphic/font.narc", "Pt": "graphic/pl_font.narc", "HGSS": "a/0/1/6"}
MESSAGES = {"DP": "msgdata/msg.narc", "Pt": "msgdata/pl_msg.narc", "HGSS": "a/0/2/7"}
NAME_BANKS = {"DP": (356, 324), "Pt": (408, 369), "HGSS": (232, 198)}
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


class Gen4Build(Build):
  generation = "gen4"
  groups = GROUPS
  fonts = FONTS
  font_files = ("scripts/create_pinyin_table.py",)
  extra_action = "eoo"
  create_font = staticmethod(create_font)
  import_text = staticmethod(import_text)

  @staticmethod
  def package(game):
    subprocess.run(
      [
        sys.executable,
        "scripts/build_transfer_menu.py",
        game,
        f"out/Patch-{game}.xzp",
        "--toolchain",
        os.environ["DEVKITARM"],
      ],
      check=True,
    )

  def resources(self):
    group, game = self.group, self.game
    primary = GROUPS[group][0]
    self.copies.update(
      {
        f"preprocessing/{name}": path
        for name, path in source_files(f"original_files/{group}/{game}/preprocessing").items()
      }
    )
    indices = [*OVERLAY_INDICES[group].values(), 11 if group == "HGSS" else 0]
    self.generated.update(f"overlay/overlay_{index:04}.bin" for index in indices)
    self.generated.add("symbols.txt")
    if group in ("DP", "Pt"):
      self.generated.add("data/data/eoo.dat")

    images = read_image_config(group, primary)
    shared = read_image_config("DP", "D") if group != "DP" else images
    for resource in original_archives(group, primary):
      if resource in (self.font, MESSAGES[group]):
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
          dict(job, graphics=job["graphics"] + 64, cells=242, palette=74)
          for job in jobs
          if 155 <= job["graphics"] <= 177
        ]
      if files or jobs:
        if game == primary:
          self.add_archive(resource, files, jobs)
        else:
          self.copies[f"data/{resource}"] = f"out/{primary}/data/{resource}"

    for folder in ("data", "dwc"):
      name = f"data/{folder}/utility.bin"
      self.copies[name] = "files/utility.bin" if game == primary else f"out/{primary}/{name}"
    if game == primary:
      self.add_archive(
        MESSAGES[group],
        texts=read_text_list(group, "messages"),
        inputs=[
          f"texts/{group}/messages_list.txt",
          "scripts/gen4_text.py",
          "scripts/create_pinyin_table.py",
          PATH_CHAR_TABLE,
        ],
      )
    else:
      for resource in (self.font, MESSAGES[group]):
        self.copies[f"data/{resource}"] = f"out/{primary}/data/{resource}"
      if group == "DP":
        self.copies["data/data/eoo.dat"] = f"out/{primary}/data/data/eoo.dat"

  def finish_archive(self, resource, archive, original):
    if resource == MESSAGES[self.group]:
      archive.files.extend(original[index] for index in NAME_BANKS[self.group])

  def binaries(self):
    build_binaries(self.group, self.game)

  def extra(self):
    build_eoo(self.group, self.game, self.font)


if __name__ == "__main__":
  Gen4Build.main()
