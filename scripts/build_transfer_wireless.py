import json
import struct

import ndspy.code


def relocate_wireless(directory, game):
  with open("asm/poketransfer/arm7_wireless_relocations.json", "r", -1, "utf8") as reader:
    profile = json.load(reader)[game]
  with open(f"{directory}/arm7.bin", "rb") as reader:
    image = ndspy.code.MainCodeFile(reader.read(), 0x02380000)
  wireless = next(section for section in image.sections if section.ramAddress == 0x06000000)
  assert not profile["branches"]
  for address in profile["pointers"]:
    section = next(
      section
      for section in image.sections
      if section.ramAddress <= address <= section.ramAddress + len(section.data) - 4
    )
    offset = address - section.ramAddress
    value = struct.unpack_from("<I", section.data, offset)[0]
    assert 0x06000000 <= value <= 0x06000000 + len(wireless.data) + wireless.bssSize
    struct.pack_into("<I", section.data, offset, value - 0x06000000 + profile["address"])
  wireless.ramAddress = profile["address"]
  return image.save()
