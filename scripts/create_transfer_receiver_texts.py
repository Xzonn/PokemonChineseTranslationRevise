import struct
import sys

from build_common import read_json

offsets = [0] * 173
data = bytearray(len(offsets) * 4)
for entry in read_json(sys.argv[1]):
  offsets[entry["index"]] = len(data)
  data.extend(entry["translation"].encode("utf-16le"))
  data.extend(bytes(2))
struct.pack_into(f"<{len(offsets)}I", data, 0, *offsets)
with open(sys.argv[2], "wb") as writer:
  writer.write(data)
