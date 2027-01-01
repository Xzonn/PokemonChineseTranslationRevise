import struct

from build_common import read_bytes, read_text_list, read_translations, write_bytes
from elftools.elf.elffile import ELFFile
from icu import RuleBasedCollator
from keystone import KS_ARCH_ARM, KS_MODE_THUMB, Ks
from ndspy import code

ARM9_BASE = 0x02000000
OVERLAY_INDICES = {
  "DP": {
    "field": 5,
    "trade": 6,
    "status": 11,
    "box": 14,
    "intro": 59,
    "config": 60,
    "hall": 69,
    "menu": 71,
    "gts": 80,
    "pal_park": 83,
  },
  "Pt": {
    "field": 5,
    "trade": 6,
    "status": 16,
    "box": 19,
    "search": 62,
    "intro": 73,
    "config": 74,
    "hall": 86,
    "menu": 88,
    "gts": 94,
    "pal_park": 97,
  },
  "HGSS": {
    "field": 1,
    "status": 12,
    "trade": 23,
    "intro": 53,
    "config": 54,
    "hall": 59,
    "menu": 65,
    "gts": 70,
    "pal_park": 74,
    "pokewalker": 112,
    "ap": 122,
  },
}
WORD_BANKS = {
  "DP": (356, 575, 555, 544, *range(380, 387)),
  "Pt": (408, 636, 616, 604, *range(433, 440)),
  "HGSS": (232, 739, 724, 711, *range(278, 285)),
}
WORD_TABLES = {"D": 0x1001B4, "P": 0x1001B8, "Pt": 0xF7044, "HG": 0x1068F0, "SS": 0x1068F0}
ARENA_LO = {"D": 0xCE978, "P": 0xCE97C, "Pt": 0xC27AC, "HG": 0xD24D4, "SS": 0xD24D4}


def sort_words(group: str, game: str, arm9: bytearray):
  messages = read_text_list(group, "messages")
  words = [word for bank in WORD_BANKS[group] for word in read_translations(*messages[bank]).values()]
  rules = "[import zh-u-co-pinyin]"
  if group == "DP":
    rules += " &鞔<蹒跚"  # Keep the word positions used by Diamond and Pearl passwords.
  collator = RuleBasedCollator(rules)
  categories = [struct.unpack_from("<II", arm9, WORD_TABLES[game] + i * 12 + 4) for i in range(12)]
  aikotoba = []
  for index in (0, 2, *range(4, 12)):
    # Species and moves each span two consecutive lists.
    parts = categories[index : index + (2 if index < 4 else 1)]
    ids = []
    for address, count in parts:
      ids.extend(struct.unpack_from(f"<{count}H", arm9, address - ARM9_BASE))
    ids.sort(key=lambda word_id: collator.getSortKey(words[word_id]))
    if index in (4, 5, 6, 8, 9):
      aikotoba.extend(words[i] for i in ids)
    for address, count in parts:
      struct.pack_into(f"<{count}H", arm9, address - ARM9_BASE, *ids[:count])
      del ids[:count]
  if game == "Pt":
    indices = struct.iter_unpack("<I", read_bytes("original_files/Pt/Pt/pms_aikotoba.bin"))
    aikotoba = [words[i] for (i,) in indices]
  if game in ("D", "Pt"):
    write_bytes(f"out/Aikotoba-{group}.txt", ("\n".join(aikotoba) + "\n").encode("utf8"))


def apply_patches(group: str, game: str, main: code.MainCodeFile, overlays: dict[int, code.Overlay]):
  indices = OVERLAY_INDICES[group]
  with open(f"asm/{group}/build/{game}/patches.elf", "rb") as reader:
    elf = ELFFile(reader)
    names = elf.get_section_by_name(".names")
    main.sections.append(code.MainCodeFile.Section(names.data(), names["sh_addr"], 0))
    for section in elf.iter_sections():
      if "_patch_" not in section.name:
        continue
      name = section.name[1:].split("_patch_")[0]
      target = main.sections[0] if name == "arm9" else overlays[indices[name]]
      offset = section["sh_addr"] - target.ramAddress
      if offset > len(target.data):
        target.data.extend(bytes(offset - len(target.data)))
      target.data[offset : offset + section["sh_size"]] = section.data()
    symbols = [
      (symbol["st_value"], symbol.name)
      for symbol in elf.get_section_by_name(".symtab").iter_symbols()
      if symbol["st_info"]["bind"] == "STB_GLOBAL" and symbol["st_value"] >= ARM9_BASE
    ]
    return [f"{name} = 0x{address:08x};" for address, name in sorted(symbols)], names["sh_addr"] + names.data_size


def keyboard_module(name: str):
  base = f"asm/pinyin_keyboard/build/{name}"
  with open(f"{base}.elf", "rb") as reader:
    elf = ELFFile(reader)
    symbols = {symbol.name: symbol["st_value"] for symbol in elf.get_section_by_name(".symtab").iter_symbols()}
    return elf.get_section_by_name(".text")["sh_addr"], symbols, read_bytes(f"{base}.bin")


def install_keyboard(group: str, game: str, main: code.MainCodeFile, table: bytearray, arena_lo: int):
  arm9 = main.sections[0].data
  prefix = game if group == "DP" else group.lower()
  index = 11 if group == "HGSS" else 0
  address, symbols, overlay = keyboard_module(f"{prefix}_overlay_{index:04}")
  loader_address, loader_symbols, loader = keyboard_module(f"{prefix}_overlay_ldr")
  if len(overlay) != symbols["__ram_size__"]:
    raise ValueError("Pinyin overlay file/RAM size mismatch")

  if group == "DP":
    if len(loader) > address - loader_address or len(loader) % 4 or loader_symbols["__bss_size__"]:
      raise ValueError("Pinyin loader does not fit the autoload region")
    if any(start + size + bss > loader_address for start, size, bss in struct.iter_unpack("<4xIII16x", table[32:])):
      raise ValueError("A retail overlay overlaps the pinyin loader")
    main.sections.append(code.MainCodeFile.Section(loader, loader_address, 0))
  else:
    offset = loader_address - ARM9_BASE
    if len(loader) > 0x12C or any(arm9[offset : offset + len(loader)]):
      raise ValueError("Pinyin loader target is not free")
    arm9[offset : offset + len(loader)] = loader

  original = symbols["NameInProc_Main"] | 1
  if group == "Pt":
    if symbols["NameInProcMainPreHook"] != original:
      raise ValueError("Unexpected NameInProc_Main callback")
    init = loader_symbols["OverlayStaticInitFunc"]
    struct.pack_into("<II", table, 60 * 32 + 16, init, init + 4)
  else:
    slot = symbols["NameInProcMainSlot"] - ARM9_BASE
    lazy = loader_symbols["NativeNameIn_LazyMain"] | 1
    if lazy != symbols["NameInProcMainPreHook"] or struct.unpack_from("<I", arm9, slot)[0] != original:
      raise ValueError("Unexpected NameInProc_Main procedure slot")
    struct.pack_into("<I", arm9, slot, lazy)

  shift = 4 if game == "P" else 0
  buttons, cursor, touch = {
    "DP": ((0x7E5AA, 0x7E5D2, 0x7E5EC, 0x7E600), 0x7CEF0, 0x7CED4),
    "Pt": ((0x866B2, 0x866DA, 0x866F2, 0x86704), 0x87D56, 0x87D2E),
    "HGSS": ((0x82802, 0x8282A, 0x8283E, 0x82850), 0x83EB6, 0x83E8E),
  }[group]
  hooks = [(offset + shift, "DecideMainButton") for offset in buttons]
  thumb = Ks(KS_ARCH_ARM, KS_MODE_THUMB)
  for offset, name in [*hooks, (cursor, "CursorMove"), (touch, "TouchPanelCheck")]:
    source = ARM9_BASE + offset
    original = bytes(thumb.asm(f"bl #{symbols[name] & ~1}", source)[0])
    if arm9[offset : offset + 4] != original:
      raise ValueError(f"Unexpected Thumb BL at {source:#010x}")
    target = symbols[f"NativeNameIn_{name}"] & ~1
    arm9[offset : offset + 4] = bytes(thumb.asm(f"bl #{target}", source)[0])

  if struct.unpack_from("<I", arm9, ARENA_LO[game])[0] != (loader_address if group == "DP" else address):
    raise ValueError("Unexpected main arena low address")
  struct.pack_into("<I", arm9, ARENA_LO[game], (arena_lo + 15) & ~15)
  struct.pack_into(
    "<5I",
    table,
    index * 32 + 4,
    address,
    len(overlay),
    symbols["__bss_size__"],
    symbols["__init_functions_begin__"],
    symbols["__init_functions_end__"],
  )
  struct.pack_into("<I", table, index * 32 + 28, 0)
  write_bytes(f"out/{game}/overlay/overlay_{index:04}.bin", overlay)


def build_binaries(group: str, game: str):
  original = f"original_files/{group}/{game}"
  output = f"out/{game}"
  data = read_bytes(f"{original}/arm9.bin")
  main = code.MainCodeFile(data[:-12], ARM9_BASE)
  table = bytearray(read_bytes(f"{original}/overarm9.bin"))
  overlays = code.loadOverlayTable(
    table,
    lambda index, file_id: read_bytes(f"{original}/overlay/overlay_{index:04}.bin"),
    set(OVERLAY_INDICES[group].values()),
  )
  symbols, arena_lo = apply_patches(group, game, main, overlays)
  sort_words(group, game, main.sections[0].data)
  for index, overlay in overlays.items():
    name = f"overlay_{index:04}"
    overlay.bssSize = max(0, overlay.ramSize + overlay.bssSize - len(overlay.data))
    write_bytes(f"{output}/overlay/{name}.bin", overlay.save(compress=overlay.compressed))
    table[index * 32 : (index + 1) * 32] = code.saveOverlayTable({index: overlay})
  install_keyboard(group, game, main, table, arena_lo)
  write_bytes(f"{output}/arm9.bin", main.save(compress=group == "HGSS") + data[-12:])
  write_bytes(f"{output}/overarm9.bin", table)
  write_bytes(f"{output}/symbols.txt", "\n".join(symbols).encode("utf8"))
