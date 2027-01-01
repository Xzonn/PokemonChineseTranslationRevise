import os

from build_common import (
  Build,
  original_archives,
  original_path,
  read_bytes,
  read_text_list,
  source_files,
  write_bytes,
)
from construct import Array, Int16ul, Int32sl
from gen5_common import EMBEDDED_TEXTS, GROUPS, TEXT_ARCHIVES
from gen5_download import DOWNLOAD_FILES, DOWNLOAD_OVERLAYS, build_download
from gen5_font import create_font, create_font_index, read_characters
from gen5_memory_link import LINK_FILES, build_memory_link
from gen5_pinyin import build_pinyin, create_pinyin_data, overlay_indices
from gen5_pokewood import import_text as import_pokewood_text
from gen5_sort import DEX_ARCHIVES, SORT_OVERLAYS, build_pms_messages, build_sort, pokemon_order, pokemon_path
from gen5_text import import_text
from image_common import read_image_config
from ndspy import nftr


def fix_aspertia_mother(data: bytes) -> bytes:
  script = bytearray(data)
  message = data[0x1059:0x1065]
  # 领取城镇地图会覆盖名称缓冲区 2，送别前重新写入初始宝可梦名称。
  script[0x1059:0x1065] = Int16ul.build(4) + Int32sl.build(len(data) - 0x105F) + Array(3, Int16ul).build([0, 0, 0])
  script.extend(data[0xE9A:0xEDB])
  script.extend(message)
  script.extend(Int16ul.build(5))
  return bytes(script)


class Gen5Build(Build):
  generation = "gen5"
  groups = GROUPS
  fonts = dict.fromkeys(GROUPS, "a/0/2/3")
  traditional = True
  font_files = ("files/fonts/Zfull-GB.ttf", nftr.__file__.replace("\\", "/"))
  extra_action = "pinyin-data"
  import_text = staticmethod(import_text)

  @staticmethod
  def create_font(archive):
    characters = read_characters()
    for index in range(3):
      archive.files[index] = create_font(bytes(archive.files[index]), characters, index)
    archive.files.append(create_font_index(archive.files[0]))

  def resources(self):
    group, game = self.group, self.game
    self.scripts += ("scripts/gen5_common.py",)
    for name in os.listdir(f"files/{group}"):
      if name not in {"fonts", "sort.json", *GROUPS[group]}:
        source = f"files/{group}/{name}"
        if os.path.isdir(source):
          self.copies.update({f"{name}/{path}": value for path, value in source_files(source).items()})
        else:
          self.copies[name] = source
    self.copies.update(source_files(f"files/{group}/{game}"))
    self.copies["data/dwc/utility.bin"] = "files/utility-gen-5.bin"
    indices = set(overlay_indices(group).values()) | SORT_OVERLAYS[group] | {DOWNLOAD_OVERLAYS[group]}
    if group == "BW":
      indices.update((88, 237, 238, 239))
      self.generated.update(f"data/dl_rom/{name}" for name in LINK_FILES)
    self.generated.update(f"overlay/overlay_{index:04}.bin" for index in indices)
    self.generated.update(f"data/dl_rom/{name}" for name in DOWNLOAD_FILES)
    for relative in self.generated:
      self.copies.pop(relative, None)

    images = read_image_config(group, game)
    for resource in original_archives(group, game):
      if resource == self.font:
        continue
      self.copies.pop(f"data/{resource}", None)
      replacements = {}
      for base in [f"textures/{group}/{resource}", f"textures/{group}/{game}/{resource}"]:
        replacements.update(
          {
            int(name[:-4]): path
            for name, path in source_files(base).items()
            if name.endswith(".bin") and "/" not in name
          }
        )
      inputs = []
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
      self.add_archive(resource, replacements, images.get(resource), texts, inputs)

  def finish_archive(self, resource, archive, original):
    group = self.group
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

  def binaries(self):
    game = self.game
    write_bytes(f"{self.output}/overarm9.bin", read_bytes(original_path(self.group, game, "overarm9.bin")))
    build_sort(game)
    build_pinyin(game)
    build_download(game)
    if self.group == "BW":
      build_memory_link(game, import_text)

  def extra(self):
    create_pinyin_data(self.game)
    write_bytes(f"{self.temp}/pinyin-data.stamp", b"")


if __name__ == "__main__":
  Gen5Build.main()
