import argparse
import json
import os
import struct
import subprocess
import zipfile

import ndspy.code
import ndspy.codeCompression
import ndspy.rom
from capstone import CS_ARCH_ARM, CS_MODE_THUMB, Cs
from elftools.elf.elffile import ELFFile
from keystone import KS_ARCH_ARM, KS_MODE_THUMB, Ks

from transfer_menu_profiles import PROFILES
from build_transfer_wireless import relocate_wireless


parser = argparse.ArgumentParser()
parser.add_argument("rom")
parser.add_argument("output")
parser.add_argument("--toolchain", required=True)
parser.add_argument("--nitro-patcher", required=True)
parser.add_argument("--white2", required=True)
parser.add_argument("--firmware", required=True)
parser.add_argument("--bios7", required=True)
parser.add_argument("--fwrun", required=True)
args = parser.parse_args()
rom = ndspy.rom.NintendoDSRom.fromFile(args.rom)
game, profile = PROFILES[(bytes(rom.idCode), rom.version)]
translation_directory = f"out/{game}"
with open(f"{translation_directory}/overarm9.bin", "rb") as reader:
    rom.arm9OverlayTable = reader.read()
overlays = rom.loadArm9Overlays()
menu = overlays[profile["overlay"]]
with open(f"{translation_directory}/overlay/overlay_{profile['overlay']:04d}.bin", "rb") as reader:
    menu.data = bytearray(ndspy.codeCompression.decompress(reader.read()))
menu.ramSize = len(menu.data)
original = bytes(menu.data)
base = menu.ramAddress
extension_base = base + menu.ramSize + menu.bssSize
application_id = max(overlays) + 1
subprocess.run(["make", "-B", "-C", "asm/poketransfer", "menu", f"GAME={game}", f"DEVKITARM={args.toolchain}", f"PYTHON={os.sys.executable}", f"APP_OVERLAY_ID={application_id}", f"MENU_EXTENSION_BASE={extension_base}", f"MENU_TEMPLATE={profile['template']}"], check=True)
build = f"asm/poketransfer/build/{game}"
with open(f"{build}/menu.elf", "rb") as reader:
    elf = ELFFile(reader)
    symbols = {symbol.name: symbol["st_value"] for symbol in elf.get_section_by_name(".symtab").iter_symbols()}
with open(f"{build}/application.elf", "rb") as reader:
    elf = ELFFile(reader)
    application_symbols = {symbol.name: symbol["st_value"] for symbol in elf.get_section_by_name(".symtab").iter_symbols()}
with open(f"{build}/menu.bin", "rb") as reader:
    extension = reader.read()
with open(f"{build}/application.bin", "rb") as reader:
    application = reader.read()

disassembler = Cs(CS_ARCH_ARM, CS_MODE_THUMB)
disassembler.detail = True
assembler = Ks(KS_ARCH_ARM, KS_MODE_THUMB)
edits = []


def instruction(address):
    return next(disassembler.disasm(original[address - base:address - base + 4], address, count=1))


def write(address, data):
    offset = address - base
    before = bytes(menu.data[offset:offset + len(data)])
    menu.data[offset:offset + len(data)] = data
    edits.append({"address": f"0x{address:08X}", "original": before.hex(), "patched": data.hex()})


def assemble(address, source, size):
    data = bytes(assembler.asm(source, address)[0])
    assert len(data) == size, (hex(address), source, data.hex())
    write(address, data)


def change_immediate(address, delta):
    current = instruction(address)
    register = current.reg_name(current.operands[0].reg)
    value = current.operands[-1].imm + delta
    assemble(address, f"{current.mnemonic} {register}, #{value}", 2)


def change_offset_pair(mov_address, shift_address, delta):
    current = instruction(mov_address)
    shift = instruction(shift_address)
    assert current.mnemonic == "movs" and shift.mnemonic == "lsls"
    assert current.operands[0].reg == shift.operands[0].reg == shift.operands[1].reg
    value = (current.operands[-1].imm << shift.operands[-1].imm) + delta
    register = current.reg_name(current.operands[0].reg)
    assemble(mov_address, f"movs {register}, #{value // 4}", 2)
    assemble(shift_address, f"lsls {register}, {register}, #2", 2)


for address in profile["apps"]:
    change_immediate(address, 16)
for address in profile["icons"]:
    change_immediate(address, 20)
for address in profile["counts"] + profile["last_index"] + profile["boundary"]:
    change_immediate(address, 1)
for address, delta in profile["immediates"]:
    change_immediate(address, delta)
for mov, shift in profile["offset_pairs"]:
    change_offset_pair(0x02220000 + mov, 0x02220000 + shift, 24)
for mov, shift in profile.get("icon_pairs", []):
    change_offset_pair(0x02220000 + mov, 0x02220000 + shift, 20)
for address in profile["offset_literals"]:
    value = struct.unpack_from("<I", original, address - base)[0]
    write(address, struct.pack("<I", value + 24))
for offset in range(0, len(original) - 3, 4):
    value = struct.unpack_from("<I", original, offset)[0]
    if profile["table"] <= value < profile["table"] + 16:
        write(base + offset, struct.pack("<I", symbols["TransferMenu_Options"] + value - profile["table"]))
assert instruction(profile["queue_call"]).operands[0].imm == profile["queue"]
assemble(profile["queue_call"], f"bl #{symbols['TransferMenu_Queue'] & ~1}", 4)
if game == "Pt":
    for address in (0x0222ACB6, 0x0222AD00, 0x0222AD4A, 0x0222AD8E):
        assemble(address, "mov r8, r8", 2)
    assemble(0x0222AE34, f"bl #{symbols['TransferMenu_GetIcon'] & ~1}", 4)
if game in ("HG", "SS"):
    assemble(0x02227816, f"bl #{symbols['TransferMenu_SetDimensions'] & ~1}", 4)
    assemble(0x022278BA, f"mov r0, r7; add r1, sp, #0x1c; bl #{symbols['TransferMenu_AdvanceTiles'] & ~1}; mov r8, r8; mov r8, r8; mov r8, r8; mov r8, r8", 16)

menu.data.extend(bytes(extension_base - base - len(menu.data)))
menu.data.extend(extension)
menu.bssSize = 0
menu_binary = menu.save(compress=False)
application_bss = application_symbols["__bss_end__"] - application_symbols["__bss_start__"]
application_size = application_symbols["__bss_start__"] - 0x02250000
application += bytes(application_size - len(application))
overlays[application_id] = ndspy.code.Overlay(bytearray(application), 0x02250000, application_size, application_bss, 0, 0, len(rom.files), application_size, 0)
output_directory = os.path.dirname(args.output)
os.makedirs(output_directory, exist_ok=True)
if args.white2:
    client_address = {"D": 0x021D9000, "P": 0x021D9000, "Pt": 0x021D1000, "HG": 0x021E5000, "SS": 0x021E5000}[game]
    subprocess.run([os.sys.executable, "scripts/build_transfer_client.py", args.white2,
                    f"{build}/client", "--address", str(client_address),
                    "--interfaces", f"{build}/application.elf", "--services"], check=True)
    with open(f"{build}/client/client.json", "r", -1, "utf8") as reader:
        client_metadata = json.load(reader)
    with open(f"{build}/client/client.bin", "rb") as reader:
        client = reader.read()
    client_id = application_id + 1
    overlays[client_id] = ndspy.code.Overlay(bytearray(client), client_address,
                                           len(client), client_metadata["bss_size"],
                                           0, 0, len(rom.files) + 1, len(client), 0)
    subprocess.run([os.sys.executable, "scripts/build_transfer_receiver.py", args.firmware, f"{build}/receiver.bin",
                    "--interfaces", f"{build}/application.elf", "--bios7", args.bios7,
                    "--fwrun", args.fwrun, "--toolchain", args.toolchain, "--white2", args.white2], check=True)
    with open(f"{build}/receiver.bin", "rb") as reader:
        receiver = reader.read()
    overlays[application_id + 2] = ndspy.code.Overlay(bytearray(receiver), client_address,
                                                    len(receiver), 0, 0, 0,
                                                    len(rom.files) + 2, len(receiver), 0)
patch_path = f"{output_directory}/{game}.xzp"
with zipfile.ZipFile(patch_path, "w", compression=zipfile.ZIP_DEFLATED) as archive:
    with open(f"{translation_directory}/metadata.json", "r", -1, "utf8") as reader:
        metadata = json.load(reader)
    metadata["formatVersion"] = 2
    archive.writestr("metadata.json", json.dumps(metadata, ensure_ascii=False))
    replaced = {"metadata.json", "overarm9.bin", f"overlay/overlay_{profile['overlay']:04d}.bin"}
    for directory, _, filenames in os.walk(translation_directory):
        for filename in filenames:
            path = f"{directory}/{filename}"
            relative = os.path.relpath(path, translation_directory).replace("\\", "/")
            if relative not in replaced:
                archive.write(path, relative)
    archive.writestr(f"overlay/overlay_{profile['overlay']:04d}.bin", menu_binary)
    archive.writestr(f"overlay/overlay_{application_id:04d}.bin", application)
    if args.white2:
        archive.writestr("arm7.bin", relocate_wireless(rom, game))
        archive.writestr(f"overlay/overlay_{client_id:04d}.bin", client)
        archive.writestr(f"overlay/overlay_{application_id + 2:04d}.bin", receiver)
        for index in range(15):
            archive.write(f"{build}/client/resources/{index:02d}.narc", f"data/poketransfer/client/{index:02d}.narc")
    archive.writestr("overarm9.bin", ndspy.code.saveOverlayTable(overlays))
subprocess.run(["node", args.nitro_patcher, "patch", "--input", args.rom, "--patch", patch_path, "--output", args.output], check=True)
with open(f"{output_directory}/{game}-menu.json", "w", -1, "utf8", None, "\n") as writer:
    json.dump({"game": game, "menu_overlay": profile["overlay"], "application_overlay": application_id, "extension_address": f"0x{extension_base:08X}", "application_address": "0x02250000", "application_size": application_size, "application_bss": application_bss, "symbols": application_symbols, "edits": edits}, writer, indent=2)
