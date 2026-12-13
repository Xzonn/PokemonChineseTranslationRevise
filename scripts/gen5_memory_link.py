import struct
import subprocess
import sys

from elftools.elf.elffile import ELFFile
from gen5_common import original_path, read_bytes, read_json, read_text_list, write_bytes
from gen5_download import CLIENTS
from gen5_text import TextGen5
from keystone import KS_ARCH_ARM, KS_MODE_ARM, KS_MODE_THUMB, Ks
from ndspy.code import Overlay, loadOverlayTable, saveOverlayTable
from ndspy.narc import NARC
from ndspy.rom import NintendoDSRom

LINK_DIR = "asm/BW/memory_link"
LINK_FILES = ["receiver.dat", *(f"link{index:02}.narc" for index in range(15))]


def module(path):
  with open(path, "rb") as reader:
    elf = ELFFile(reader)
    symbols = {symbol.name: symbol["st_value"] for symbol in elf.get_section_by_name(".symtab").iter_symbols()}
    return bytearray(elf.get_section_by_name(".text").data()), elf.get_section_by_name(".bss")["sh_size"], symbols


def build_client(game, symbols, import_text):
  name, table, messages, _, _ = CLIENTS["B2W2"][1]
  rom = NintendoDSRom(read_bytes(original_path("B2W2", f"{game}2", f"data/dl_rom/{name}")))
  sections = {section.ramAddress: section for section in rom.loadArm9().sections}
  main = sections[0x02000000].data
  base = symbols["OfficialClientBase"]
  code = bytearray(main[:0x3D818])
  code.extend(bytes(0x3D840 - len(code)))
  code.extend(sections[0x01FF8000].data)
  code.extend(sections[0x027E0000].data)
  code.extend(bytes(0x3EA00 - len(code)))
  code.extend(main[0xDC290:0xDC880])
  code.extend(bytes(0x3F000 - len(code)))
  regions = (
    (0x02000000, 0x0203D818, base),
    (0x01FF8000, 0x01FF9100, base + 0x3D840),
    (0x027E0000, 0x027E0080, base + 0x3E940),
    (0x020DC290, 0x020DC880, base + 0x3EA00),
    (0x020DC880, 0x020DD594, base + 0x3F000),
    (0x0210D594, 0x02117900, base + 0x3FD14),
  )

  def translate(address):
    for start, end, destination in regions:
      if start <= address < end:
        return destination + address - start
    return address

  relocations = read_json(f"{LINK_DIR}/client_relocations.json")
  for address in relocations["pointers"]:
    offset = translate(address) - base
    value = struct.unpack_from("<I", code, offset)[0]
    struct.pack_into("<I", code, offset, translate(value))
  arm = Ks(KS_ARCH_ARM, KS_MODE_ARM)
  thumb = Ks(KS_ARCH_ARM, KS_MODE_THUMB)
  for address, target, is_thumb, mnemonic in relocations["branches"]:
    offset = translate(address) - base
    assembler = thumb if is_thumb else arm
    code[offset : offset + 4] = bytes(assembler.asm(f"{mnemonic} #{translate(target)}", base + offset)[0])

  for offset, name in (
    (0x2B98, "TransferClient_PollNetwork"),
    (0xB794, "Native_GetSave"),
    (0xCBF0, "Native_GetBlock"),
    (0xDB44, "TransferWireless_Stop"),
    (0xDB7C, "TransferClient_Connect"),
    (0x272D0, "NativeFS_InitFile"),
    (0x27418, "NativeFS_CloseFile"),
    (0x27484, "NativeFS_SeekFile"),
    (0x274B0, "NativeFS_ReadFile"),
    (0x27504, "NativeFS_OpenFile"),
    (0x30188, "TransferClient_GetDateTime"),
  ):
    struct.pack_into("<II", code, offset, 0xE51FF004, symbols[name])
  for offset, name in (
    (0xF2D8, "TransferClient_Alloc"),
    (0xF328, "NativeHeap_Free"),
    (0x13690, "TransferClient_Handle"),
    (0x13838, "TransferClient_BeginSync"),
    (0x13868, "TransferProtocol_IsSyncComplete"),
    (0x157A8, "TransferClient_ShowNetwork"),
    (0x157D8, "TransferProtocol_IsReady"),
    (0x15818, "TransferClient_Send"),
    (0x1A280, "TransferClient_OpenArchive"),
  ):
    struct.pack_into("<HHII", code, offset, 0x4778, 0x46C0, 0xE51FF004, symbols[name])
  delta = symbols["NativeSND_Init"] - 0x02089754
  for offset, target in (
    (0x2E3D0, 0x02085F10),
    (0x2E3F4, 0x02085F34),
    (0x2E444, 0x02085F84),
    (0x2FB74, 0x02088074),
    (0x30074, 0x02088694),
    (0x31B90, 0x0208A830),
    (0x31C04, 0x0208A8A4),
    (0x31C98, 0x0208A938),
    (0x31D88, 0x0208AA28),
    (0x31E24, 0x0208AAC4),
    (0x32020, 0x0208ACC0),
    (0x32360, 0x0208B010),
    (0x3247C, 0x0208B12C),
    (0x32494, 0x0208B144),
    (0x32B2C, 0x0208BE78),
    (0x32B6C, 0x0208BEDC),
  ):
    struct.pack_into("<II", code, offset, 0xE51FF004, target + delta)
  for offset in (
    0x30B0C,
    0x30B44,
    0x30B58,
    0x30B6C,
    0x30C3C,
    0x30D3C,
    0x30DC4,
    0x30DFC,
    0x30F98,
    0x31004,
    0x31030,
    0x31080,
    0x310BC,
    0x310F8,
    0x31114,
    0x31138,
    0x3119C,
    0x311C4,
    0x3120C,
  ):
    struct.pack_into("<II", code, offset, 0xE51FF004, symbols["NativeSND_Init"] + offset - 0x30B0C)
  struct.pack_into("<II", code, 0x37AA8, symbols["TransferClient_Main"], symbols["TransferClient_Exit"])
  for offset in (0xD40, 0x1150, 0xD980, 0xD988, 0xD9B8, 0xD9C0, 0xDFE8, 0xDFF8, 0xE170, 0xE178):
    struct.pack_into("<I", code, offset, 0xE1A00000)
  for offset, target in ((0xE31C, 0xE69C), (0xE328, 0xE360), (0xE36C, 0xE37C), (0xE410, 0xE4B4)):
    code[offset : offset + 4] = bytes(arm.asm(f"b #{base + target}", base + offset)[0])

  sources = read_text_list("B2W2", "messages_common")
  for index in range(15):
    start, end = struct.unpack_from("<II", main, table + 8 * index)
    data = main[start - 0x02000000 : end - 0x02000000]
    if index == 0:
      archive = NARC(data)
      for i, message in enumerate(messages):
        archive.files[i] = import_text(*sources[message], archive.files[i])
      text = TextGen5(archive.files[0])
      for section in text.texts:
        section[2] = section[2].split("\\n")[0]
      archive.files[0] = text.save()
      data = archive.save()
    elif index == 1:
      archive = NARC(data)
      archive.files[0] = NARC(read_bytes(f"out/{game}/data/a/0/2/3")).files[0]
      data = archive.save()
    write_bytes(f"out/{game}/data/dl_rom/link{index:02}.narc", data)
  return code


def build_memory_link(game, import_text):
  build = f"{LINK_DIR}/build/{game}"
  table = bytearray(read_bytes(f"out/{game}/overarm9.bin"))
  menu = loadOverlayTable(
    table, lambda index, _: read_bytes(original_path("BW", game, f"overlay/overlay_{index:04}.bin")), {88}
  )[88]
  extension, menu.bssSize, symbols = module(f"{build}/menu.elf")
  menu.data.extend(bytes(symbols["MenuExtension"] - menu.ramAddress - len(menu.data)))
  menu.data.extend(extension)
  menu.ramSize = len(menu.data)
  for state, name in ((1, "Release"), (4, "InitWait"), (5, "Main")):
    struct.pack_into("<I", menu.data, symbols["MenuTable"] + state * 4 - menu.ramAddress, symbols[f"LinkMenu_{name}"])
  struct.pack_into("<I", menu.data, symbols["MenuTemplate"] + 8 - menu.ramAddress, symbols["LinkMenu_End"])
  menu.data[symbols["MenuFrameCount"] - menu.ramAddress] = 9
  write_bytes(f"out/{game}/overlay/overlay_0088.bin", menu.save(compress=True))
  table[88 * 32 : 89 * 32] = saveOverlayTable({88: menu})

  application, bss, symbols = module(f"{build}/application.elf")
  subprocess.run(
    [
      sys.executable,
      "scripts/gen5_receiver.py",
      "original_files/BW",
      f"{build}/receiver.bin",
      "--interfaces",
      f"{build}/application.elf",
    ],
    check=True,
  )
  write_bytes(f"out/{game}/data/dl_rom/receiver.dat", read_bytes(f"{build}/receiver.dat"))
  client = build_client(game, symbols, import_text)
  for index, data, address, size in (
    (237, application, symbols["LinkApplication"], bss),
    (238, client, symbols["OfficialClientBase"], 0xB080),
    (239, read_bytes(f"{build}/receiver.bin"), symbols["OfficialClientBase"], 0),
  ):
    overlay = Overlay(bytearray(data), address, len(data), size, 0, 0, 0, len(data), 0)
    table.extend(saveOverlayTable({index: overlay}))
    write_bytes(f"out/{game}/overlay/overlay_{index:04}.bin", data)
  write_bytes(f"out/{game}/overarm9.bin", table)
