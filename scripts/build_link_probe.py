import argparse
import os
import struct
import subprocess

import ndspy.code
import ndspy.rom


parser = argparse.ArgumentParser()
parser.add_argument("platinum_rom")
parser.add_argument("output")
parser.add_argument("--toolchain", required=True)
args = parser.parse_args()

rom = ndspy.rom.NintendoDSRom.fromFile(args.platinum_rom)
assert rom.idCode == b"CPUJ" and rom.version == 0

overlays = rom.loadArm9Overlays()
menu = overlays[97]
position = 0x0222ACE4 - menu.ramAddress
assert menu.data[position:position + 2] == bytes.fromhex("19d1")
menu.data[position:position + 2] = bytes.fromhex("c046")
rom.files[menu.fileID] = menu.save(compress=menu.compressed)
rom.arm9OverlayTable = ndspy.code.saveOverlayTable(overlays)

receiver = ndspy.rom.NintendoDSRom(rom.getFileByName("data/eoo.dat"))
code = receiver.loadArm9()
section = next(section for section in code.sections if section.ramAddress == 0x02300000)
for position in (0x1058, 0x11F4):
    assert struct.unpack_from("<I", section.data, position)[0] == 0x346
    struct.pack_into("<I", section.data, position, 0x1380)
assert section.data[0xED18:0xED24] == bytes.fromhex("10402de912de4de20030a0e3")
section.data[0xED1C:0xED24] = bytes.fromhex("0100a0e31080bde8")
os.makedirs(args.output, exist_ok=True)
subprocess.run([f"{args.toolchain}/arm-none-eabi-as", "asm/eoo_header.s", "-o", f"{args.output}/eoo_header.o"], check=True)
subprocess.run([f"{args.toolchain}/arm-none-eabi-objcopy", "-O", "binary", "-j", ".text", f"{args.output}/eoo_header.o", f"{args.output}/eoo_header.bin"], check=True)
with open(f"{args.output}/eoo_header.bin", "rb") as reader:
    code.sections.append(ndspy.code.MainCodeFile.Section(bytearray(reader.read()), 0x0237D200, 0))
assert struct.unpack_from("<I", section.data, 0x13D0)[0] == 0xEB01EF0A
struct.pack_into("<I", section.data, 0x13D0, 0xEB000000 | ((0x0237D200 - 0x023013D8) // 4))
receiver.arm9 = code.save(compress=True)
rom.setFileByName("data/eoo.dat", receiver.save())

rom.saveToFile(f"{args.output}/Platinum.nds")
