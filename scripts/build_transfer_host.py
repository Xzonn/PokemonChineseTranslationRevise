import argparse
import os
import struct
import subprocess
import zipfile

import ndspy.rom
from capstone import CS_ARCH_ARM, CS_MODE_THUMB, Cs
from keystone import KS_ARCH_ARM, KS_MODE_THUMB, Ks


PROFILES = {
    (b"IRBJ", 0): (107, 0x021EE8F8, 0x021EF660, 0x021EE904, 0x021EE90E),
    (b"IRAJ", 0): (107, 0x021EE918, 0x021EF680, 0x021EE924, 0x021EE92E),
    (b"IREJ", 1): (181, 0x0219CB58, 0x0219D8DC, 0x0219CB64, 0x0219CB6E),
    (b"IRDJ", 1): (181, 0x0219CB78, 0x0219D8FC, 0x0219CB84, 0x0219CB8E),
}

CANCEL_PROFILES = {
    (b"IRBJ", 0): (0x021EEA2E, 0x021F0F4C, 0x021EEC86, 0x021EEB84, 0x021EEB34),
    (b"IRAJ", 0): (0x021EEA4E, 0x021F0F6C, 0x021EECA6, 0x021EEBA4, 0x021EEB54),
    (b"IREJ", 1): (0x0219CC8C, 0x0219F1F0, 0x0219CEEA, 0x0219CDE8, 0x0219CD92),
    (b"IRDJ", 1): (0x0219CCAC, 0x0219F210, 0x0219CF0A, 0x0219CE08, 0x0219CDB2),
}

parser = argparse.ArgumentParser()
parser.add_argument("rom")
parser.add_argument("output")
parser.add_argument("--nitro-patcher", required=True)
args = parser.parse_args()
rom = ndspy.rom.NintendoDSRom.fromFile(args.rom)
overlay_id, download_call, download_function, cleanup, success_branch = PROFILES[(bytes(rom.idCode), rom.version)]
overlays = rom.loadArm9Overlays()
overlay = overlays[overlay_id]
offset = download_call - overlay.ramAddress
disassembler = Cs(CS_ARCH_ARM, CS_MODE_THUMB)
current = next(disassembler.disasm(overlay.data[offset:offset + 4], download_call))
assert current.mnemonic == "bl" and current.op_str == f"#0x{download_function:x}"
assembler = Ks(KS_ARCH_ARM, KS_MODE_THUMB)
overlay.data.extend(bytes(overlay.bssSize))
overlay.bssSize = 0
overlay.data.extend(bytes((-len(overlay.data)) % 4))
beacon_address = overlay.ramAddress + len(overlay.data)
overlay.data.extend(bytes(92))
adapter_address = overlay.ramAddress + len(overlay.data)
adapter = f"""
push {{r4, lr}}
ldr r0, [r0, #80]
ldr r1, ={beacon_address + 4}
movs r3, #16
copy_title:
ldmia r0!, {{r4}}
stmia r1!, {{r4}}
subs r3, #1
bne copy_title
ldr r0, =0x02FFFC82
ldrb r3, [r0]
movs r4, #15
ands r3, r4
strb r3, [r1]
ldr r0, =0x02FFFC9A
ldrb r3, [r0]
strb r3, [r1, #1]
adds r1, #2
ldr r0, =0x02FFFC86
movs r3, #10
copy_name:
ldrh r4, [r0]
strh r4, [r1]
adds r0, #2
adds r1, #2
subs r3, #1
bne copy_name
movs r3, #{1 if bytes(rom.idCode) in (b'IRAJ', b'IRDJ') else 0}
strb r3, [r1]
pop {{r4, pc}}
"""
overlay.data.extend(bytes(assembler.asm(adapter, adapter_address)[0]))
overlay.data[offset:offset + 4] = bytes(assembler.asm(f"bl #{adapter_address}", download_call)[0])
overlay.data[offset + 4:offset + 6] = bytes(assembler.asm(f"b #{cleanup}", download_call + 4)[0])
beacon_registry = []
for position in range(0, len(overlay.data) - 112, 4):
    if struct.unpack_from("<I", overlay.data, position + 80)[0] == 0x1380 and struct.unpack_from("<I", overlay.data, position + 4)[0] == 4:
        getter, size_getter = struct.unpack_from("<II", overlay.data, position + 24)
        getter_offset = (getter & ~1) - overlay.ramAddress
        size_offset = (size_getter & ~1) - overlay.ramAddress
        if overlay.data[getter_offset:getter_offset + 4] == bytes.fromhex("00487047") and overlay.data[size_offset:size_offset + 4] == bytes.fromhex("02207047"):
            beacon_registry.append((getter_offset, size_offset))
assert len(beacon_registry) == 1, beacon_registry
getter_offset, size_offset = beacon_registry[0]
original_beacon = struct.unpack_from("<I", overlay.data, getter_offset + 4)[0]
overlay.data.extend(bytes((-len(overlay.data)) % 4))
getter_address = overlay.ramAddress + len(overlay.data)
overlay.data.extend(bytes(assembler.asm(f"ldr r1, ={original_beacon}; ldrh r2, [r1]; ldr r0, ={beacon_address}; strh r2, [r0]; bx lr", getter_address)[0]))
overlay.data[getter_offset:getter_offset + 8] = bytes(assembler.asm(f"ldr r3, [pc, #0]; bx r3; .word {getter_address | 1}", overlay.ramAddress + getter_offset)[0])
overlay.data[size_offset:size_offset + 2] = bytes(assembler.asm("movs r0, #92")[0])
offset = success_branch - overlay.ramAddress
current = next(disassembler.disasm(overlay.data[offset:offset + 2], success_branch))
assert current.mnemonic == "bne"
overlay.data[offset:offset + 2] = bytes(assembler.asm("mov r8, r8")[0])
cancel_check, status_getter, cancel_entry, error_entry, other_state = CANCEL_PROFILES[(bytes(rom.idCode), rom.version)]
offset = cancel_check - overlay.ramAddress
expected = bytes(assembler.asm(f"ldr r0, [r4, #12]; bl #{status_getter}; cmp r0, #10; bne #{cancel_check + 12}; b #{error_entry}; ldr r0, [r4, #12]; bl #{status_getter}; cmp r0, #2; bne #{other_state}", cancel_check)[0])
assert len(expected) == 22 and overlay.data[offset:offset + 22] == expected
replacement = bytes(assembler.asm(f"ldr r0, [r4, #12]; ldr r0, [r0, #12]; cmp r0, #9; bne check_error; b #{cancel_entry}; check_error: cmp r0, #10; bne check_selection; b #{error_entry}; check_selection: cmp r0, #2; bne #{other_state}; mov r8, r8", cancel_check)[0])
assert len(replacement) == 22
overlay.data[offset:offset + 22] = replacement
binary = overlay.save(compress=True)
directory = os.path.dirname(args.output)
os.makedirs(directory, exist_ok=True)
patch_path = f"{directory}/{bytes(rom.idCode).decode('ascii')}-host.xzp"
with zipfile.ZipFile(patch_path, "w", compression=zipfile.ZIP_DEFLATED) as archive:
    archive.writestr(f"overlay/overlay_{overlay_id:04d}.bin", binary)
    archive.writestr("overarm9.bin", ndspy.code.saveOverlayTable(overlays))
subprocess.run(["node", args.nitro_patcher, "patch", "--input", args.rom, "--patch", patch_path, "--output", args.output], check=True)
