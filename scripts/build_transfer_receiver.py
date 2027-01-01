import argparse
import csv
import json
import os
import struct

import ndspy.bmg
import ndspy.code
from elftools.elf.elffile import ELFFile
from keystone import KS_ARCH_ARM, KS_MODE_ARM, KS_MODE_THUMB, Ks

parser = argparse.ArgumentParser()
parser.add_argument("inputs")
parser.add_argument("output")
parser.add_argument("--interfaces", required=True)
args = parser.parse_args()

directory = os.path.dirname(args.output)
os.makedirs(directory, exist_ok=True)

parts = {}
for part in (1, 3, 5):
  with open(f"{args.inputs}/receiver/part{part}.bin", "rb") as reader:
    parts[part] = reader.read()
image = ndspy.code.MainCodeFile(parts[1], 0x02320000, 0x02330080)
sections = {section.ramAddress: section.data for section in image.sections if not section.implicit}
with open(args.interfaces, "rb") as reader:
  elf = ELFFile(reader)
  symbols = {symbol.name: symbol["st_value"] for symbol in elf.get_section_by_name(".symtab").iter_symbols()}
base = symbols["OfficialClientBase"]
regions = (
  (0x02320000, 0x02334584, 0x20, parts[1]),
  (0x02364900, 0x0237C240, 0x145C0, parts[3]),
  (0x01FF8000, 0x01FF8320, 0x2BF00, sections[0x01FF8000]),
  (0x03000000, 0x03000020, 0x2C220, sections[0x03000000]),
)
bss = ((0x02334220, 0x02364900, 0), (0x02280220, 0x022A0920, 0x306E0), (0x03000000, 0x03000020, 0x50DE0))
module = bytearray(0x2C240)
resources = bytearray(parts[5])
chinese_messages = ndspy.bmg.BMG(resources[0x56AE0:0x57DA0])
for message in chinese_messages.messages:
  for index, part in enumerate(message.stringParts):
    if isinstance(part, str) and "iQue DS" in part:
      message.stringParts[index] = part.replace("iQue DS", "DS")
messages = chinese_messages.save()
assert len(messages) <= 0x12C0
resources[0x56AE0:0x57DA0] = messages.ljust(0x12C0, b"\0")
for start, end, offset, data in regions:
  assert len(data) == end - start, (hex(start), len(data), end - start)
  module[offset : offset + len(data)] = data


def translate(address):
  if address == 0x03003FF8:
    return 0x027E3FF8
  for start, end, offset, _ in regions:
    if start <= address < end:
      return base + offset + address - start
  return address


def assemble(address, source, size, thumb=True):
  position = translate(address)
  assembler = Ks(KS_ARCH_ARM, KS_MODE_THUMB if thumb else KS_MODE_ARM)
  data = bytes(assembler.asm(source, position)[0])
  assert len(data) == size, (hex(address), source, data.hex())
  module[position - base : position - base + size] = data


with open("asm/poketransfer/receiver_relocations.json", "r", -1, "utf8") as reader:
  metadata = json.load(reader)
relocations = []
for address in metadata["pointers"]:
  if 0x0237C240 <= address < 0x023DACE0:
    offset = address - 0x0237C240
    buffer = resources
    source = offset | 0x80000000
  else:
    offset = translate(address) - base
    buffer = module
    source = offset
  value = struct.unpack_from("<I", buffer, offset)[0]
  for start, end, destination in bss:
    if start <= value < end:
      relocations.append((source, destination + value - start))
      break
  else:
    if 0x0237C240 <= value < 0x023DACE0:
      relocations.append((source, 0x80000000 | (value - 0x0237C240)))
    else:
      struct.pack_into("<I", buffer, offset, translate(value))
for address, target, thumb, size, mnemonic in metadata["branches"]:
  if translate(target) - translate(address) != target - address:
    assemble(address, f"{mnemonic} #{translate(target)}", size, thumb)
imports = {
  0x0232E9FC: "TransferReceiver_SetIrq",
  0x0232419C: "TransferReceiver_PollInput",
  0x0237ABA0: "TransferReceiver_GetParents",
  0x023750BC: "TransferReceiver_Scan",
  0x02326AA4: "TransferReceiver_GetDate",
  0x02326AC0: "TransferReceiver_GetTime",
  0x02326964: "TransferReceiver_PollSystem",
  0x02332B5C: "NativePM_ReadRegister",
  0x02379F60: "TransferReceiver_Connect",
  0x023329DC: "TransferReceiver_Quit",
  0x0237525C: "TransferReceiver_CancelConnection",
  0x02331744: "TransferReceiver_SoundInit",
  0x02331C7C: "NativeSND_AllocCommand",
  0x02331C58: "TransferReceiver_PushSoundCommand",
  0x02331B90: "NativeSND_FlushCommand",
  0x02331CE8: "NativeSND_RecvReply",
  0x02331AF4: "NativeSND_IsTagFinished",
  0x02331B24: "NativeSND_GetCurrentTag",
  0x02331B44: "NativeSND_WaitForProc",
  0x02331E5C: "NativeSND_SetAlarmHandler",
  0x02331E84: "NativeSND_IncAlarmId",
}
if "NativeWM_GetLinkLevel" in symbols:
  imports[0x023755C8] = "NativeWM_GetLinkLevel"
  imports[0x02378C7C] = "NativeWM_GetLinkLevel"
for address in (0x0232E978, 0x02326630, 0x02326624, 0x023785E8):
  imports[address] = "TransferReceiver_Idle"
for address, name in imports.items():
  assert address % 4 == 0
  assemble(address, f"ldr r3, [pc, #0]; bx r3; .word {symbols[name]}", 8)

assemble(0x02323FA8, f"bl #{symbols['TransferReceiver_WaitVBlank'] & ~1}", 4)
assemble(0x02330D4A, "mov r8, r8", 2)
assemble(0x02330D4E, "mov r8, r8", 2)
assemble(0x02330D60, "mov r8, r8", 2)
assemble(0x02330D68, "movs r2, #0x68", 2)
assemble(0x02330DB8, ".word 0x04001004", 4)
assemble(0x023734FE, "mov r8, r8; mov r8, r8", 4)
assemble(0x02373508, "mov r8, r8; mov r8, r8", 4)
assemble(0x0237364A, f"b #{translate(0x0237364C)}", 2)
assemble(0x0237392C, f"b #{translate(0x0237393A)}", 2)
assemble(0x0237490E, f"mov r0, r4; bl #{symbols['TransferReceiver_Return'] & ~1}; b #{translate(0x02374934)}", 8)
descriptions = {}
with open("texts/poketransfer/zh_Hans/receiver.txt", "r", -1, "utf8") as reader:
  for row in csv.reader(reader, delimiter="\t"):
    if len(row) == 2 and row[0] in ("170", "171"):
      descriptions[row[0]] = row[1].replace("\\n", "\n")
parent_offset = len(module)
for color, description in (("b", "170"), ("w", "171")):
  record = bytearray(1416)
  with open(f"{args.inputs}/client/icon_{color}.plt", "rb") as reader:
    record[:32] = reader.read()
  with open(f"{args.inputs}/client/icon_{color}.char", "rb") as reader:
    record[32:544] = reader.read()
  record[566] = 2
  record[856] = 1
  text = descriptions[description].encode("utf-16le")
  record[664 : 664 + len(text)] = text
  module.extend(record)
relocation_offset = len(module)
for offset, value in relocations:
  module.extend(struct.pack("<II", offset, value))
struct.pack_into("<IIII", module, 0, relocation_offset, len(relocations), parent_offset, len(resources))
with open(args.output, "wb") as writer:
  writer.write(module)
with open(f"{directory}/receiver.dat", "wb") as writer:
  writer.write(resources)
