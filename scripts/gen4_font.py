import struct

from build_common import PATH_CHAR_TABLE
from create_pinyin_table import read_encoding_table_reverse
from font_common import PUNCTUATION, draw_character
from ndspy.narc import NARC
from PIL import ImageFont


def pack_glyph(pixels: list[int]) -> bytes:
  rows = []
  for tile in (0, 8, 128, 136):
    for start in range(tile, tile + 128, 16):
      row = 0
      for pixel in pixels[start : start + 8]:
        row = (row << 2) | pixel
      rows.append(row)
  return struct.pack("<32H", *rows)


def create_font(archive: NARC):
  characters = read_encoding_table_reverse(PATH_CHAR_TABLE)
  simsun = ImageFont.truetype("simsun.ttc", 12, index=1)
  gothic = ImageFont.truetype("msgothic.ttc", 12)
  width_offset = 0x10 + max(characters.values()) * 64
  # The game checks names against this count. Later glyphs share the width of 0x01FB.
  width_count = 0x200
  fonts = {}
  for index in [0, 1, 2, 4] if len(archive.files) == 10 else [0, 1, 2]:
    original = archive.files[index]
    _, old_offset, old_count = struct.unpack_from("<3I", original)
    font = bytearray(width_offset + width_count)
    font[:old_offset] = original[:old_offset]
    struct.pack_into("<II", font, 4, width_offset, width_count)
    font[width_offset : width_offset + old_count] = original[old_offset : old_offset + old_count]
    fonts[index] = font

  for char, code in characters.items():
    if code < 0x1F0 and char not in PUNCTUATION:
      continue
    draw, x, y, use_gothic = PUNCTUATION.get(char, (char, -2, -1, False))
    font = gothic if use_gothic else simsun
    pixels = draw_character(draw, font, x, y + 1, False)
    normal = pack_glyph([pixel or 3 for pixel in pixels])
    top_left = [3 if pixel else 0 for pixel in pixels]
    for position, pixel in enumerate(pixels):
      if pixel == 1:
        top_left[position + 17] = 1
    glyphs = {0: normal, 1: normal, 2: pack_glyph(top_left)}
    if 4 in fonts:
      glyphs[4] = pack_glyph(draw_character(draw, font, x, y + 1, True))
    offset = 0x10 + (code - 1) * 64
    for index, data in fonts.items():
      data[offset : offset + 64] = glyphs[index]
      if code <= width_count:
        data[width_offset + code - 1] = 13 if index == 4 else 12

  for index, data in fonts.items():
    archive.files[index] = bytes(data)
