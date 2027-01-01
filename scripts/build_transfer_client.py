import argparse
import csv
import json
import os
import struct

import ndspy.code
import ndspy.narc
from capstone import CS_ARCH_ARM, CS_MODE_ARM, CS_MODE_THUMB, Cs
from elftools.elf.elffile import ELFFile
from gen5_text import TextGen5
from keystone import KS_ARCH_ARM, KS_MODE_ARM, KS_MODE_THUMB, Ks

parser = argparse.ArgumentParser()
parser.add_argument("inputs")
parser.add_argument("output")
parser.add_argument("--relocations", default="asm/poketransfer/client_relocations.json")
parser.add_argument("--address", type=lambda value: int(value, 0), required=True)
parser.add_argument("--interfaces")
parser.add_argument("--services", action="store_true")
args = parser.parse_args()

with open(f"{args.inputs}/client/arm9.bin", "rb") as reader:
  image = ndspy.code.MainCodeFile(reader.read(), 0x02000000)
sections = {section.ramAddress: section for section in image.sections}
main = sections[0x02000000].data
with open(args.relocations, "r", -1, "utf8") as reader:
  relocations = json.load(reader)

module = bytearray(main[:0x57D6C])
module.extend(bytes(0x200))
veneer_address = args.address + 0x57D80
regions = [(0x02000000, 0x02057D6C, args.address)]


def append_region(address, data, bss=0):
  module.extend(bytes((address - args.address - len(module)) % 32))
  destination = args.address + len(module)
  regions.append((address, address + len(data) + bss, destination))
  module.extend(data)
  module.extend(bytes(bss))
  return destination


for address in (0x01FF8000, 0x027E0000):
  section = sections[address]
  append_region(address, section.data, section.bssSize)
append_region(0x020F021C, main[0xF021C:0xF0920])
bss_start = args.address + len(module)
regions.append((0x020F0920, 0x020F1854, bss_start))
regions.append((0x02121854, 0x0212BEA0, bss_start + 0x020F1854 - 0x020F0920))
bss_size = 0x0212BEA0 - 0x020F0920 - 196608


def translate(address):
  if 0x02FFF000 <= address < 0x03000000:
    return address - 0x00800000
  for start, end, destination in regions:
    if start <= address < end:
      return address - start + destination
  return address


def original_bytes(address, size):
  for start, section in sections.items():
    offset = address - start
    if 0 <= offset and offset + size <= len(section.data):
      return bytes(section.data[offset : offset + size])
  raise ValueError(f"Unmapped source address {address:08X}")


edits = {}
disassemblers = {thumb: Cs(CS_ARCH_ARM, CS_MODE_THUMB if thumb else CS_MODE_ARM) for thumb in (False, True)}
assemblers = {thumb: Ks(KS_ARCH_ARM, KS_MODE_THUMB if thumb else KS_MODE_ARM) for thumb in (False, True)}


def write(address, before, after):
  offset = translate(address) - args.address
  assert bytes(module[offset : offset + len(before)]) == before
  assert len(before) == len(after)
  if before != after:
    module[offset : offset + len(after)] = after
    edits[address] = (before, after)


for address in relocations["pointers"]:
  before = original_bytes(address, 4)
  value = struct.unpack("<I", before)[0]
  relocated = 0 if 0x020F1854 <= value < 0x02121854 else translate(value)
  if value != relocated:
    write(address, before, struct.pack("<I", relocated))
for address, target, thumb, size, _ in relocations["branches"]:
  source_destination = translate(address)
  target_destination = translate(target)
  if target_destination - source_destination == target - address:
    continue
  before = original_bytes(address, size)
  instruction = next(disassemblers[thumb].disasm(before, address))
  after = bytes(assemblers[thumb].asm(f"{instruction.mnemonic} #{target_destination}", source_destination)[0])
  write(address, before, after)

interfaces = []
if args.interfaces:
  write(0x02008878, original_bytes(0x02008878, 4), bytes(assemblers[False].asm("mov r8, r0", translate(0x02008878))[0]))
  key_mask = bytes(
    assemblers[True].asm(
      "movs r1, #128; lsls r1, r1, #16; adds r0, r0, r1; lsrs r1, r0, #12; lsrs r0, r0, #12; bx lr", veneer_address
    )[0]
  )
  offset = veneer_address - args.address
  module[offset : offset + len(key_mask)] = key_mask
  destination = translate(0x020218E8)
  after = bytes(assemblers[True].asm(f"bl #{veneer_address}; eors r1, r2; ands r0, r1", destination)[0])
  offset = destination - args.address
  before = bytes(module[offset : offset + len(after)])
  module[offset : offset + len(after)] = after
  interfaces.append(
    {
      "address": 0x020218E8,
      "symbol": "SharedKeyMask",
      "target": veneer_address | 1,
      "original": before.hex(),
      "patched": after.hex(),
      "veneer_address": veneer_address,
      "veneer": key_mask.hex(),
    }
  )
  veneer_address += len(key_mask)
  with open(args.interfaces, "rb") as reader:
    elf = ELFFile(reader)
    symbols = {symbol.name: symbol["st_value"] for symbol in elf.get_section_by_name(".symtab").iter_symbols()}
  imports = [
    (0x0201F8B4, True, "TransferClient_CreateHeap"),
    (0x0201F90C, True, "TransferClient_DestroyHeap"),
    (0x0201F938, True, "TransferClient_Alloc"),
    (0x0201F988, True, "TransferClient_Free"),
    (0x0201F998, True, "TransferClient_InitAllocator"),
    (0x0201F9A8, True, "TransferClient_Resize"),
    (0x0202B728, True, "TransferClient_OpenArchive"),
    (0x0203BBF8, False, "NativeFS_InitFile"),
    (0x0203BE2C, False, "TransferClient_OpenFile"),
    (0x0203BDD8, False, "NativeFS_ReadFile"),
    (0x0203BDAC, False, "NativeFS_SeekFile"),
    (0x0203BD40, False, "NativeFS_CloseFile"),
    (0x0203D898, False, "TransferClient_OpenMemory"),
  ]
  if args.services:
    write(
      0x020259BC,
      original_bytes(0x020259BC, 2),
      bytes(assemblers[True].asm(f"beq #{translate(0x020259D0)}", translate(0x020259BC))[0]),
    )
    imports += [
      (0x02008E5C, False, "TransferClient_LoadGlyph"),
      (0x0200906C, False, "TransferClient_GetGlyphWidth"),
      (0x0200136C, False, "TransferClient_NetworkError"),
      (0x02003160, False, "TransferClient_PollNetwork"),
      (0x0201191C, False, "TransferProtocol_HasResources"),
      (0x02024010, True, "TransferClient_BeginSync"),
      (0x02024040, True, "TransferProtocol_IsSyncComplete"),
      (0x02025F80, True, "TransferClient_ShowNetwork"),
      (0x02025F9C, True, "TransferClient_IsParent"),
      (0x02025FB0, True, "TransferProtocol_IsReady"),
      (0x02025FF0, True, "TransferClient_Send"),
      (0x02026A74, True, "TransferProtocol_ReleaseResources"),
      (0x02026B58, True, "TransferClient_GetResources"),
      (0x02026BA0, True, "TransferClient_GetResourceSize"),
      (0x0201ADD4, False, "TransferClient_NewSource"),
      (0x0201AFE0, False, "TransferClient_DeleteSource"),
      (0x0201B024, False, "TransferClient_ReadSource"),
      (0x0201B044, False, "TransferClient_SourceReady"),
      (0x0201B0AC, False, "TransferClient_SaveSource"),
      (0x0201B0F0, False, "TransferClient_StopSource"),
      (0x0201B144, False, "TransferClient_ReadSourceChecksums"),
      (0x0201B190, False, "TransferClient_CheckSourceChecksums"),
      (0x0201B1C8, False, "TransferClient_SourceMon"),
      (0x0201B20C, False, "TransferClient_SourceName"),
      (0x0201B250, False, "TransferClient_RemoveSourceMon"),
      (0x0201B28C, False, "TransferClient_ReturnSourceItem"),
      (0x0201B2C8, False, "TransferClient_SourceItemCount"),
      (0x0201B47C, False, "TransferClient_SourceType"),
      (0x0201B48C, False, "TransferClient_SourceResult"),
      (0x0201B494, False, "TransferClient_SourcePrepared"),
      (0x0201B49C, False, "TransferClient_SourceSaved"),
      (0x0201B4A4, False, "TransferClient_SourceFinalized"),
      (0x0201B4AC, False, "TransferClient_ConfirmSource"),
      (0x0201B4B8, False, "TransferClient_ConfirmSourceSaved"),
      (0x0201B4C4, False, "TransferClient_CheckSource"),
      (0x020445EC, False, "NativeOS_InitMutex"),
      (0x02044610, False, "NativeOS_LockMutex"),
      (0x02044660, False, "NativeOS_UnlockMutex"),
      (0x02045F60, False, "NativeOS_GetLowEntropyData"),
      (0x02046460, False, "NativeRTC_Init"),
      (0x02046574, False, "TransferClient_GetDateTime"),
      (0x02047FF4, False, "NativeTP_Init"),
      (0x02048068, False, "NativeTP_GetUserInfo"),
      (0x020480FC, False, "NativeTP_SetCalibration"),
      (0x020481EC, False, "NativeTP_RequestSampling"),
      (0x02048288, False, "NativeTP_GetSamplingResult"),
      (0x02048484, False, "NativeTP_GetLatestRawAuto"),
      (0x020487C4, False, "NativeTP_CalibratePoint"),
      (0x020488E0, False, "NativeTP_WaitBusy"),
      (0x020488F8, False, "NativeTP_CheckBusy"),
      (0x02048F90, False, "TransferClient_GetLCDPower"),
      (0x02048FD0, False, "NativePM_GetBackLight"),
    ]
    for address, name in (
      (0x02046F70, "Init"),
      (0x02046FA8, "LockMutex"),
      (0x02046FBC, "UnlockMutex"),
      (0x02046FD0, "CommandInit"),
      (0x020470A0, "RecvReply"),
      (0x020471A0, "AllocCommand"),
      (0x02047228, "PushCommand"),
      (0x02047260, "FlushCommand"),
      (0x020473FC, "WaitForProc"),
      (0x02047468, "GetCurrentTag"),
      (0x02047494, "IsTagFinished"),
      (0x020474E4, "GetFreeCount"),
      (0x02047520, "GetReservedCount"),
      (0x0204755C, "IsAvailable"),
      (0x02047578, "IsRequestAvailable"),
      (0x0204759C, "InitPXI"),
      (0x02047600, "RequestProc"),
      (0x02047628, "AllocCommandInner"),
      (0x02047670, "IsAvailableInner"),
      (0x020476B0, "AlarmInit"),
      (0x0204787C, "GetFinishedTag"),
    ):
      imports.append((address, False, f"NativeSND_{name}"))
  for address, thumb, name in imports:
    destination = translate(address)
    if thumb:
      assert destination % 4 == 0
      instructions = f"mov ip, lr; bl #{veneer_address}"
      veneer = bytes(assemblers[True].asm("mov lr, ip; bx pc", veneer_address)[0])
      veneer += bytes(assemblers[False].asm("ldr pc, [pc, #-4]", veneer_address + 4)[0])
      veneer += struct.pack("<I", symbols[name])
      assert veneer_address + len(veneer) <= args.address + 0x57F6C
      offset = veneer_address - args.address
      module[offset : offset + len(veneer)] = veneer
    else:
      instructions = "ldr pc, [pc, #-4]"
    after = bytes(assemblers[thumb].asm(instructions, destination)[0])
    if not thumb:
      after += struct.pack("<I", symbols[name])
    offset = destination - args.address
    before = bytes(module[offset : offset + len(after)])
    module[offset : offset + len(after)] = after
    interfaces.append(
      {"address": address, "symbol": name, "target": symbols[name], "original": before.hex(), "patched": after.hex()}
    )
    if thumb:
      interfaces[-1]["veneer_address"] = veneer_address
      interfaces[-1]["veneer"] = veneer.hex()
      veneer_address += len(veneer)

os.makedirs(f"{args.output}/resources", exist_ok=True)
archives = []
texts = []
for index in range(15):
  start, end = struct.unpack_from("<II", main, 0x57740 + 8 * index)
  data = bytes(main[start - 0x02000000 : end - 0x02000000])
  archive = ndspy.narc.NARC(data)
  if index == 0 and args.services:
    texts = [TextGen5(member) for member in archive.files]
    with open("texts/poketransfer/zh_Hans/client.txt", "r", -1, "utf8") as reader:
      for row in csv.reader(reader, delimiter="\t", quoting=csv.QUOTE_NONE):
        if len(row) == 1:
          member, section = map(int, row[0].split("-"))
        else:
          texts[member].texts[section][int(row[0])] = row[1]
    with open("texts/DP/zh_Hans/monsname.json", "r", -1, "utf8") as reader:
      species = json.load(reader)
    for entry in species:
      if entry["index"] <= 493:
        texts[2].texts[0][entry["index"]] = entry["translation"]
    texts[2].texts[0][0] = "———"
    texts[2].texts[0][685] = "蛋"
    texts[2].texts[0][686] = "蛋"
    for text in texts:
      text.texts[1] = list(text.texts[0])
    archive.files = [text.save() for text in texts]
    data = archive.save()
  with open(f"{args.output}/resources/{index:02d}.narc", "wb") as writer:
    writer.write(data)
  archives.append({"index": index, "size": len(data), "members": len(archive.files)})
with open(f"{args.output}/client.bin", "wb") as writer:
  writer.write(module)
with open(f"{args.output}/client.json", "w", -1, "utf8", None, "\n") as writer:
  json.dump(
    {
      "address": args.address,
      "size": len(module),
      "bss_address": bss_start,
      "bss_size": bss_size,
      "regions": regions,
      "archives": archives,
      "interfaces": interfaces,
      "edits": [
        {"address": address, "original": before.hex(), "patched": after.hex()}
        for address, (before, after) in sorted(edits.items())
      ],
    },
    writer,
    indent=2,
  )
