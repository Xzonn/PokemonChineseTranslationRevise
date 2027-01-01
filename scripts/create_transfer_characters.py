import csv
import struct
import sys

encoding_table = {}
with open(sys.argv[1], "r", -1, "utf8") as reader:
  for row in csv.reader(reader, delimiter="\t", quoting=csv.QUOTE_NONE):
    if len(row) > 1:
      encoding_table[int(row[0], 16)] = ord(row[1][0])
with open(sys.argv[2], "wb") as writer:
  writer.writelines(
    struct.pack("<HH", character, code) for code, character in sorted(encoding_table.items(), key=lambda item: item[1])
  )
