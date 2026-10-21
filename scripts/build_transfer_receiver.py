import argparse
import csv
import json
import os
import struct
import subprocess

import ndspy.code
import ndspy.lz10
import ndspy.narc
import ndspy.rom
from elftools.elf.elffile import ELFFile
from keystone import KS_ARCH_ARM, KS_MODE_ARM, KS_MODE_THUMB, Ks
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_ARM
from unicorn.arm_const import UC_ARM_REG_LR, UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_SP


parser = argparse.ArgumentParser()
parser.add_argument("firmware")
parser.add_argument("output")
parser.add_argument("--bios7", required=True)
parser.add_argument("--fwrun", required=True)
parser.add_argument("--toolchain", required=True)
parser.add_argument("--interfaces", required=True)
parser.add_argument("--white2", required=True)
parser.add_argument("--pctrtools", default="tools/PCTRTools/bin/Release/net8.0/PCTRTools.exe")
args = parser.parse_args()
directory = os.path.dirname(args.output)
os.makedirs(directory, exist_ok=True)
devkitpro = os.path.dirname(args.toolchain)
subprocess.run([f"{args.toolchain}/bin/arm-none-eabi-gcc", "-Os", "-marm", "-march=armv5te", "-DARM9", "-D__NDS__",
                "-I", f"{devkitpro}/libnds/include", "-I", f"{devkitpro}/calico/include",
                "-I", f"{args.fwrun}/include", "-I", f"{args.fwrun}/arm9/source", "-nostartfiles",
                "-Wl,-Ttext=0x02010000,-e,UnpackFirmware", "asm/poketransfer/firmware_unpack.c",
                f"{args.fwrun}/arm9/source/part345_comp.c", f"{args.fwrun}/arm9/source/encryption.c",
                "-o", f"{directory}/firmware_unpack.elf"], check=True)
machine = Uc(UC_ARCH_ARM, UC_MODE_ARM)
machine.mem_map(0x02000000, 0x400000)
with open(f"{directory}/firmware_unpack.elf", "rb") as reader:
    elf = ELFFile(reader)
    unpack_symbols = {symbol.name: symbol["st_value"] for symbol in elf.get_section_by_name(".symtab").iter_symbols()}
    for section in elf.iter_sections():
        if section["sh_flags"] & 2 and section["sh_type"] != "SHT_NOBITS":
            machine.mem_write(section["sh_addr"], section.data())
with open(args.firmware, "rb") as reader:
    machine.mem_write(0x02200000, reader.read())
with open(args.bios7, "rb") as reader:
    machine.mem_write(0x02100000, reader.read())
parts = {}
for part in (1, 3, 5):
    machine.reg_write(UC_ARM_REG_R0, 0x02200000)
    machine.reg_write(UC_ARM_REG_R1, 0x02100000 if part == 1 else 0x02300000)
    machine.reg_write(UC_ARM_REG_R2, 0x02300000 if part == 1 else part)
    machine.reg_write(UC_ARM_REG_SP, 0x021FF000)
    machine.reg_write(UC_ARM_REG_LR, 0x02000000)
    machine.emu_start(unpack_symbols["DecryptBoot" if part == 1 else "UnpackFirmware"], 0x02000000)
    size = machine.reg_read(UC_ARM_REG_R0)
    parts[part] = bytes(machine.mem_read(0x02300000, size))
    if part == 1:
        parts[part] = ndspy.lz10.decompress(parts[part])
image = ndspy.code.MainCodeFile(parts[1], 0x02320000, 0x0232C808)
sections = {section.ramAddress: section.data for section in image.sections if not section.implicit}
with open(args.interfaces, "rb") as reader:
    elf = ELFFile(reader)
    symbols = {symbol.name: symbol["st_value"] for symbol in elf.get_section_by_name(".symtab").iter_symbols()}
base = symbols["OfficialClientBase"]
regions = ((0x02320000, 0x02330B44, 0x20, parts[1]),
           (0x02358B20, 0x02373AA0, 0x10B80, parts[3]),
           (0x023A4760, 0x023DEF00, 0x2BB00, parts[5]),
           (0x01FF8000, 0x01FF8320, 0x662A0, sections[0x01FF8000]),
           (0x03000000, 0x03000020, 0x665C0, sections[0x03000000]))
bss = ((0x023307E0, 0x02358B20, 0), (0x02373AA0, 0x023A4760, 0x28340), (0x03000000, 0x03000020, 0x59000))
module = bytearray(0x665E0)
for start, end, offset, data in regions:
    assert len(data) == end - start, (hex(start), len(data), end - start)
    module[offset:offset + len(data)] = data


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
    module[position - base:position - base + size] = data


with open("asm/poketransfer/receiver_relocations.json", "r", -1, "utf8") as reader:
    metadata = json.load(reader)
relocations = []
for address in metadata["pointers"]:
    offset = translate(address) - base
    value = struct.unpack_from("<I", module, offset)[0]
    for start, end, destination in bss:
        if start <= value < end:
            relocations.append((offset, destination + value - start))
            break
    else:
        struct.pack_into("<I", module, offset, translate(value))
for address, target, thumb, size, mnemonic in metadata["branches"]:
    if translate(target) - translate(address) != target - address:
        assemble(address, f"{mnemonic} #{translate(target)}", size, thumb)
imports = {
    0x0232B184: "TransferReceiver_SetIrq",
    0x02324118: "TransferReceiver_PollInput",
    0x023722E8: "TransferReceiver_GetParents",
    0x023691C0: "TransferReceiver_Scan",
    0x02326A2C: "TransferReceiver_GetDate",
    0x02326A48: "TransferReceiver_GetTime",
    0x023268EC: "TransferReceiver_PollSystem",
    0x0232F2D0: "NativePM_ReadRegister",
    0x023716B0: "TransferReceiver_Connect",
    0x0232F150: "TransferReceiver_Quit",
    0x02369360: "TransferReceiver_CancelConnection",
    0x0232DECC: "TransferReceiver_SoundInit",
    0x0232E404: "NativeSND_AllocCommand",
    0x0232E3E0: "TransferReceiver_PushSoundCommand",
    0x0232E318: "NativeSND_FlushCommand",
    0x0232E470: "NativeSND_RecvReply",
    0x0232E27C: "NativeSND_IsTagFinished",
    0x0232E2AC: "NativeSND_GetCurrentTag",
    0x0232E2CC: "NativeSND_WaitForProc",
    0x0232E5E4: "NativeSND_SetAlarmHandler",
    0x0232E60C: "NativeSND_IncAlarmId",
}
for address in (0x0232B100, 0x023265B8, 0x023265AC, 0x0236C6EC):
    imports[address] = "TransferReceiver_Idle"
for address, name in imports.items():
    assert address % 4 == 0
    assemble(address, f"ldr r3, [pc, #0]; bx r3; .word {symbols[name]}", 8)
assemble(0x02323F24, f"bl #{symbols['TransferReceiver_WaitVBlank'] & ~1}", 4)
assemble(0x02367606, "mov r8, r8; mov r8, r8", 4)
assemble(0x02367752, f"b #{translate(0x02367754)}", 2)
assemble(0x02367842, "movs r1, #38", 2)
for address in (0x023687EC, 0x02368BF0, 0x02369050):
    assemble(address, "movs r0, #38", 2)
for address in (0x023689B4, 0x02368A12):
    assemble(address, f"mov r0, r4; bl #{symbols['TransferReceiver_Return'] & ~1}; b #{translate(0x02368A38)}", 8)
host = ndspy.rom.NintendoDSRom.fromFile(args.white2)
messages = ndspy.narc.NARC(host.getFileByName("a/0/0/2"))
messages.files = [messages.files[92]]
with open(f"{directory}/receiver_messages.narc", "wb") as writer:
    writer.write(messages.save())
subprocess.run([args.pctrtools, "text-export", "-i", f"{directory}/receiver_messages.narc",
                "-c", "files/CharTable.txt", "-o", f"{directory}/receiver_messages.txt", "-g", "5"], check=True)
descriptions = {}
with open(f"{directory}/receiver_messages.txt", "r", -1, "utf8") as reader:
    for row in csv.reader(reader, delimiter="\t"):
        if row == ["0-1"]:
            break
        if len(row) == 2 and row[0] in ("13", "14"):
            descriptions[row[0]] = row[1].replace("\\n", "\n").replace("２", "2")
parent_offset = len(module)
for color, description in (("b", "13"), ("w", "14")):
    record = bytearray(1416)
    record[:32] = host.getFileByName(f"dl_rom/icon_{color}.plt")
    record[32:544] = host.getFileByName(f"dl_rom/icon_{color}.char")
    record[566] = 2
    record[856] = 1
    text = descriptions[description].encode("utf-16le")
    record[664:664 + len(text)] = text
    module.extend(record)
relocation_offset = len(module)
for offset, value in relocations:
    module.extend(struct.pack("<II", offset, value))
struct.pack_into("<III", module, 0, relocation_offset, len(relocations), parent_offset)
with open(args.output, "wb") as writer:
    writer.write(module)
