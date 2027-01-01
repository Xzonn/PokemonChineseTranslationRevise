import csv
import struct
import sys

offsets = [0] * 173
data = bytearray(len(offsets) * 4)
with open(sys.argv[1], "r", -1, "utf8") as reader:
  for row in csv.reader(reader, delimiter="\t", quoting=csv.QUOTE_NONE):
    if len(row) == 2:
      offsets[int(row[0])] = len(data)
      data.extend(row[1].replace("\\n", "\n").encode("utf-16le"))
      data.extend(bytes(2))
struct.pack_into(f"<{len(offsets)}I", data, 0, *offsets)
with open(sys.argv[2], "wb") as writer:
  writer.write(data)
