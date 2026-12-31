import struct
import subprocess

from build_common import original_path, read_bytes, write_bytes
from create_pinyin_table import read_encoding_table_reverse
from elftools.elf.elffile import ELFFile
from helper import PATH_CHAR_TABLE
from ndspy._common import crc16
from ndspy.code import MainCodeFile, loadOverlayTable, saveOverlayTable
from ndspy.narc import NARC
from ndspy.nftr import NFTR, Glyph
from ndspy.rom import NintendoDSRom

CLIENTS = {
  "BW": (
    ("child_r.srl", 0x5FE60, (71, 82, 70, 5), (0x43680, 0x4CBA8), (0x8CB4, 0x0200AE2C)),
    ("child2_r.srl", 0x4C5A0, (64, 82, 70, 5), (0x32ABC, 0x3A5C8), (0x8614, 0x0200A8A0)),
  ),
  "B2W2": (
    ("child_r.srl", 0x57740, (91, 102, 90, 5), (0x44C98,), (0x8850, 0x02006920)),
    ("child2_r.srl", 0x3D380, (76, 102, 90, 5), (0x2EA7C,), None),
  ),
}

DOWNLOAD_OVERLAYS = {"BW": 107, "B2W2": 181}
DOWNLOAD_FILES = ("child_r.srl", "child2_r.srl", "station.srl", "demomenu")


def localize_client(game: str, index: int) -> NintendoDSRom:
  group = "BW" if game in {"B", "W"} else "B2W2"
  name, table, messages, arena_offsets, conversion = CLIENTS[group][index]
  rom = NintendoDSRom(read_bytes(original_path(group, game, f"data/dl_rom/{name}")))
  code = rom.loadArm9(sectionTableEntrySize=16 if group == "BW" else 12)
  main = code.sections[0].data
  texts = NARC(read_bytes(f"out/{game}/data/a/0/0/2"))
  font = NARC(read_bytes(f"out/{game}/data/a/0/2/3")).files[0]
  bss_end = struct.unpack_from("<I", main, code.codeSettingsOffs + 16)[0]
  address = (bss_end + 31) & ~31
  resources = bytearray()
  for resource in range(2):
    start, end = struct.unpack_from("<II", main, table + resource * 8)
    archive = NARC(main[start - rom.arm9RamAddress : end - rom.arm9RamAddress])
    if resource == 0:
      archive.files = [texts.files[message] for message in messages]
    elif conversion is not None:
      original = NFTR(archive.files[0])
      localized = NFTR(font)
      mapping = localized.mappingBlocks[-1].characterToGlyph
      for character, glyph_index in original.characterMap.items():
        if 0xAC00 <= character <= 0xD7A3:
          glyph = Glyph(localized.glyphWidth, localized.glyphHeight, localized.bpp, bytes(localized.glyphDataLength))
          glyph.setPixels(original.glyphs[glyph_index].getPixels() + [0] * localized.glyphWidth)
          mapping[character] = len(localized.glyphs)
          localized.glyphs.append(glyph)
          localized.widthBlocks[0].widths.append(original.widthBlocks[0].widths[glyph_index])
      localized.mappingBlocks[-1].characterToGlyph = dict(sorted(mapping.items()))
      archive.files[0] = localized.save()
    else:
      archive.files[0] = font
    data = archive.save()
    start = address + len(resources)
    resources.extend(data)
    resources.extend(bytes(-len(resources) % 4))
    struct.pack_into("<II", main, table + resource * 8, start, address + len(resources))
  if conversion is not None:
    convert_str, ppp_get = conversion
    count, start = struct.unpack_from("<II", main, convert_str + 0x94)
    start -= rom.arm9RamAddress
    korean = {src: dst for dst, src in struct.iter_unpack("<HH", main[start : start + count * 4]) if src != 0xFFFF}
    chinese = {src: dst for src, dst in korean.items() if src < 0x01FB}
    chinese.update(
      {src: ord(char) for char, src in read_encoding_table_reverse(PATH_CHAR_TABLE).items() if src >= 0x01FB}
    )
    with open(f"asm/download_play/build/{game}/module.elf", "rb") as reader:
      main[convert_str : convert_str + 0x9C] = ELFFile(reader).get_section_by_name(".client_convert").data()
    struct.pack_into("<I", main, convert_str + 0x88, ppp_get)
    for offset, characters in ((0x8C, korean), (0x94, chinese)):
      length = max(characters) + 1
      struct.pack_into("<II", main, convert_str + offset, address + len(resources), length)
      resources.extend(struct.pack(f"<{length}H", *(characters.get(src, 0x3F) for src in range(length))))
    if index == 0:
      resources.extend(bytes(-len(resources) % 4))
      call = 0x02017788 if group == "BW" else 0x02013C18
      branch = (address + len(resources) - call - 8) >> 2
      struct.pack_into("<I", main, call - rom.arm9RamAddress, 0xEB000000 | branch)
      with open(f"asm/download_play/build/{game}/module.elf", "rb") as reader:
        resources.extend(ELFFile(reader).get_section_by_name(".client_nickname").data())
  resources.extend(bytes(-len(resources) % 32))
  for offset in arena_offsets:
    struct.pack_into("<I", main, offset, address + len(resources))
  source_end = rom.arm9RamAddress + sum((len(section.data) + 3) & ~3 for section in code.sections)
  main.extend(bytes(address - source_end))
  code.sections.append(MainCodeFile.Section(resources, address, 0, staticInitAddress=0 if group == "BW" else None))
  rom.arm9 = code.save(compress=True)
  # Preserve the user settings and touch calibration prepared by Download Play.
  arm7 = bytearray(rom.arm7)
  if group == "BW":
    struct.pack_into("<I", arm7, 0x984, 0xEA000037)
  else:
    struct.pack_into("<II", arm7, 0x304, 0xE3A04000, 0xEA000092)
  rom.arm7 = arm7
  return rom


def create_dlp_child(game: str, index: int) -> bytes:
  group = "BW" if game in {"B", "W"} else "B2W2"
  name = CLIENTS[group][index][0]
  rom = localize_client(game, index)
  arm7_offset = (0x400 + len(rom.arm9) + 0x1FF) & ~0x1FF
  result = bytearray(read_bytes(original_path(group, game, f"data/dl_rom/{name}"))[:0x200])
  result.extend(bytes(0x400 - len(result)))
  result.extend(rom.arm9)
  result.extend(bytes(arm7_offset - len(result)))
  result.extend(rom.arm7)
  result[0x61] |= 0x60
  result[0x62] |= 0x40
  struct.pack_into("<I", result, 0x30, arm7_offset)
  struct.pack_into("<I", result, 0x3C, len(rom.arm7))
  subprocess.run(
    [
      "make",
      "--no-print-directory",
      "-C",
      "asm/download_play",
      "child",
      f"GAME={game}",
      f"CHILD={name}",
      f"CLIENT_ARM7_OFFSET={arm7_offset}",
      f"CLIENT_ARM9_RAM={rom.arm9RamAddress}",
      f"CLIENT_ARM9_SIZE={len(rom.arm9)}",
    ],
    check=True,
  )
  helper = read_bytes(f"asm/download_play/build/{game}/{name}.bin")
  result[0x180 : 0x180 + len(helper)] = helper
  struct.pack_into("<I", result, 0x20, 0x180)
  struct.pack_into("<II", result, 0x28, 0x02332C40, 0x100)
  struct.pack_into("<H", result, 0x15E, crc16(result[:0x15E]))
  result.extend(bytes(0x88))
  return bytes(result)


def create_menu(banner: bytes) -> bytes:
  entries = []
  for index in range(3):
    entry = bytearray(banner[0x20:0x240] if index == 0 else bytes(544))
    entry.extend((b"Pokemon" if index == 0 else b"").ljust(128, b"\0"))
    entry.extend((b"Nintendo" if index == 0 else b"").ljust(128, b"\0"))
    entry.extend(bytes([1, 0x15]))
    entry.extend(bytes(12 * 32))
    entry.extend((b"Touch to download" if index == 0 else b"").ljust(32, b"\0"))
    entry.extend(bytes(96))
    entry.extend(b"rom0000d\0\0")
    entries.append(entry)
  return b"\x03\0\0\0" + b"".join(entries) + bytes(4)


def build_download(game: str):
  group = "BW" if game in {"B", "W"} else "B2W2"
  index = DOWNLOAD_OVERLAYS[group]
  build = f"asm/download_play/build/{game}"
  with open(f"{build}/module.sym", "r", -1, "utf8") as reader:
    symbols = {name: int(value, 16) for value, kind, name in (line.split() for line in reader.read().splitlines())}
  table = bytearray(read_bytes(f"out/{game}/overarm9.bin"))
  overlay = loadOverlayTable(
    table,
    lambda overlay_id, file_id: read_bytes(original_path(group, game, f"overlay/overlay_{overlay_id:04}.bin")),
    {index},
  )[index]
  address = symbols["MODULE_ADDRESS"]
  overlay.data.extend(bytes(address - overlay.ramAddress - len(overlay.data)))
  overlay.data.extend(read_bytes(f"{build}/module.bin"))
  overlay.data.extend(bytes(address + symbols["__size__"] - overlay.ramAddress - len(overlay.data)))
  for name in ("Init", "Start", "GetState"):
    offset = symbols[f"Native_{name}Entry"] - overlay.ramAddress
    target = symbols[{"Init": "relay_init", "Start": "relay_start", "GetState": "relay_get_state"}[name]] | 1
    overlay.data[offset : offset + 8] = struct.pack("<HHI", 0x4B00, 0x4718, target)
  overlay.ramSize = len(overlay.data)
  overlay.bssSize = 0
  write_bytes(f"out/{game}/overlay/overlay_{index:04}.bin", overlay.save(compress=True))
  table[index * 32 : (index + 1) * 32] = saveOverlayTable({index: overlay})
  write_bytes(f"out/{game}/overarm9.bin", table)
  for client in range(2):
    write_bytes(f"out/{game}/data/dl_rom/{CLIENTS[group][client][0]}", create_dlp_child(game, client))
  write_bytes(f"out/{game}/data/dl_rom/station.srl", read_bytes("original_files/station/ds_demo_client.srl"))
  write_bytes(f"out/{game}/data/dl_rom/demomenu", create_menu(read_bytes(original_path(group, game, "banner.bin"))))
