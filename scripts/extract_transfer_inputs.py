import argparse
import os
import subprocess

import ndspy.lz10
import ndspy.rom
from elftools.elf.elffile import ELFFile
from transfer_menu_profiles import PROFILES
from unicorn import UC_ARCH_ARM, UC_MODE_ARM, Uc
from unicorn.arm_const import UC_ARM_REG_LR, UC_ARM_REG_R0, UC_ARM_REG_R1, UC_ARM_REG_R2, UC_ARM_REG_SP

parser = argparse.ArgumentParser()
parser.add_argument("output")
parser.add_argument("--gen4", nargs="+", required=True)
parser.add_argument("--white2", required=True)
parser.add_argument("--firmware", required=True)
parser.add_argument("--bios7", required=True)
parser.add_argument("--fwrun", required=True)
parser.add_argument("--toolchain", required=True)
args = parser.parse_args()

for path in args.gen4:
  rom = ndspy.rom.NintendoDSRom.fromFile(path)
  game, _ = PROFILES[(bytes(rom.idCode), rom.version)]
  os.makedirs(f"{args.output}/{game}", exist_ok=True)
  with open(f"{args.output}/{game}/arm7.bin", "wb") as writer:
    writer.write(rom.arm7)

host = ndspy.rom.NintendoDSRom.fromFile(args.white2)
assert bytes(host.idCode) == b"IRDJ" and host.version == 1
child = ndspy.rom.NintendoDSRom(host.getFileByName("dl_rom/child_r.srl"))
assert child.arm9RamAddress == 0x02000000
os.makedirs(f"{args.output}/client", exist_ok=True)
with open(f"{args.output}/client/arm9.bin", "wb") as writer:
  writer.write(child.arm9)
for color in ("b", "w"):
  for extension in ("plt", "char"):
    with open(f"{args.output}/client/icon_{color}.{extension}", "wb") as writer:
      writer.write(host.getFileByName(f"dl_rom/icon_{color}.{extension}"))

os.makedirs("temp/poketransfer", exist_ok=True)
devkitpro = os.path.dirname(args.toolchain)
subprocess.run(
  [
    f"{args.toolchain}/bin/arm-none-eabi-gcc",
    "-Os",
    "-marm",
    "-march=armv5te",
    "-DARM9",
    "-D__NDS__",
    "-I",
    f"{devkitpro}/libnds/include",
    "-I",
    f"{devkitpro}/calico/include",
    "-I",
    f"{args.fwrun}/include",
    "-I",
    f"{args.fwrun}/arm9/source",
    "-nostartfiles",
    "-Wl,-Ttext=0x02010000,-e,UnpackFirmware",
    "asm/poketransfer/firmware_unpack.c",
    f"{args.fwrun}/arm9/source/part345_comp.c",
    f"{args.fwrun}/arm9/source/encryption.c",
    "-o",
    "temp/poketransfer/firmware_unpack.elf",
  ],
  check=True,
)
machine = Uc(UC_ARCH_ARM, UC_MODE_ARM)
machine.mem_map(0x02000000, 0x400000)
with open("temp/poketransfer/firmware_unpack.elf", "rb") as reader:
  elf = ELFFile(reader)
  symbols = {symbol.name: symbol["st_value"] for symbol in elf.get_section_by_name(".symtab").iter_symbols()}
  for section in elf.iter_sections():
    if section["sh_flags"] & 2 and section["sh_type"] != "SHT_NOBITS":
      machine.mem_write(section["sh_addr"], section.data())
with open(args.firmware, "rb") as reader:
  machine.mem_write(0x02200000, reader.read())
with open(args.bios7, "rb") as reader:
  machine.mem_write(0x02100000, reader.read())
os.makedirs(f"{args.output}/receiver", exist_ok=True)
for part in (1, 3, 5):
  machine.reg_write(UC_ARM_REG_R0, 0x02200000)
  machine.reg_write(UC_ARM_REG_R1, 0x02100000 if part == 1 else 0x02300000)
  machine.reg_write(UC_ARM_REG_R2, 0x02300000 if part == 1 else part)
  machine.reg_write(UC_ARM_REG_SP, 0x021FF000)
  machine.reg_write(UC_ARM_REG_LR, 0x02000000)
  machine.emu_start(symbols["DecryptBoot" if part == 1 else "UnpackFirmware"], 0x02000000)
  size = machine.reg_read(UC_ARM_REG_R0)
  data = bytes(machine.mem_read(0x02300000, size))
  if part == 1:
    data = ndspy.lz10.decompress(data)
  with open(f"{args.output}/receiver/part{part}.bin", "wb") as writer:
    writer.write(data)
