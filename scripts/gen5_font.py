import csv
import os
import struct

from helper import PATH_CHAR_TABLE
from ndspy.narc import NARC
from ndspy.nftr import NFTR, CharacterWidth, Glyph
from PIL import Image, ImageDraw, ImageFont

PUNCTUATION = {
  "…": ("…", -2, 0, True),
  "、": ("、", -2, 0, True),
  "，": ("，", -2, 1, True),
  "。": ("。", -2, 0, True),
  "？": ("？", -4, 1, True),
  "！": ("！", -4, 1, True),
  "：": ("：", -5, 1, True),
  "；": ("；", -5, 1, True),
  "《": ("《", -4, 0, True),
  "》": ("》", 0, 0, True),
  "（": ("（", -3, 0, True),
  "）": ("）", -1, 0, True),
  "—": ("一", -2, -1, False),
  "～": ("～", -1, 0, False),
  "“": ("“", -2, -1, True),
  "”": ("”", -2, -1, True),
}


def read_characters() -> list[str]:
  with open(PATH_CHAR_TABLE, "r", -1, "utf8") as reader:
    table = {
      int(row[0], 16): row[1][0] for row in csv.reader(reader, delimiter="\t", quoting=csv.QUOTE_NONE) if len(row) > 1
    }
  return sorted(character for character in table.values() if 0x4E00 <= ord(character) < 0xE000)


def draw_character(character: str, font: ImageFont.FreeTypeFont, x: int, y: int, rounded: bool) -> list[int]:
  image = Image.new("L", (16, 16))
  ImageDraw.Draw(image).text((x + font.size // 6, y), character, font=font, fill=255, anchor="la")
  mask = image.load()
  pixels = [0] * 256
  if rounded:
    for x in range(14):
      for y in range(14):
        if mask[x, y] <= 200:
          continue
        for dx in range(3):
          for dy in range(3):
            offset = (y + dy) * 16 + x + dx
            if pixels[offset] != 1:
              pixels[offset] = 2
        pixels[(y + 1) * 16 + x + 1] = 1
  else:
    for x in range(15):
      for y in range(15):
        if mask[x, y] <= 200:
          continue
        pixels[y * 16 + x] = 1
        pixels[(y + 1) * 16 + x] = 2
        pixels[y * 16 + x + 1] = 2
        pixels[(y + 1) * 16 + x + 1] = 2
  return pixels


def set_character(glyph: Glyph, pixels: list[int]):
  glyph.setPixels(pixels[y * 16 + x] for y in range(glyph.height) for x in range(glyph.width))


def create_font(original: bytes, characters: list[str], index: int) -> bytes:
  font = NFTR(original)
  if index == 0:
    draw_font = ImageFont.truetype("simsun.ttc", 12, index=1)
    position = (-2, 0)
    width = 12
  else:
    draw_font = ImageFont.truetype("files/fonts/Zfull-GB.ttf", 10)
    position = (-1, 0)
    width = 9 if index == 1 else 10
  if index in (0, 1):
    padding = 1 if index == 0 else 2
    top = 0 if index == 0 else padding
    font.glyphHeight += padding
    font.glyphDataLength = (font.glyphWidth * font.glyphHeight * font.bpp + 7) // 8
    for glyph_index, glyph in enumerate(font.glyphs):
      pixels = [0] * (font.glyphWidth * top) + glyph.getPixels() + [0] * (font.glyphWidth * (padding - top))
      replacement = Glyph(font.glyphWidth, font.glyphHeight, font.bpp, bytes(font.glyphDataLength))
      replacement.setPixels(pixels)
      font.glyphs[glyph_index] = replacement
  if index in (1, 2):
    for glyph in font.glyphs:
      pixels = glyph.getPixels()
      rows = [position // glyph.width for position, value in enumerate(pixels) if value == 1]
      if rows and max(rows) - min(rows) < 7:
        glyph.setPixels(pixels[glyph.width :] + [0] * glyph.width)
  rounded = index == 2
  mapping = font.mappingBlocks[-1].characterToGlyph
  slots = [glyph for code, glyph in mapping.items() if 0x4E00 <= code < 0xE000]
  mapping = {code: glyph for code, glyph in mapping.items() if not 0x4E00 <= code < 0xE000}
  mapping[0x2014] = font.characterMap[0x2015]
  widths = font.widthBlocks[0].widths
  widths[font.characterMap[0x3000]] = CharacterWidth(width, 0, width)
  for offset, character in enumerate(characters):
    if offset < len(slots):
      glyph_index = slots[offset]
    else:
      glyph_index = len(font.glyphs)
      font.glyphs.append(Glyph(font.glyphWidth, font.glyphHeight, font.bpp, bytes(font.glyphDataLength)))
      widths.append(CharacterWidth())
    mapping[ord(character)] = glyph_index
    set_character(font.glyphs[glyph_index], draw_character(character, draw_font, *position, rounded))
    widths[glyph_index] = CharacterWidth(0 if rounded else 1, font.glyphWidth, width)
  font.mappingBlocks[-1].characterToGlyph = dict(sorted(mapping.items()))
  if index == 0:
    punctuation_font = ImageFont.truetype("msgothic.ttc", 12)
    character_map = font.characterMap
    for character, (draw, x, y, use_gothic) in PUNCTUATION.items():
      glyph_index = character_map.get(ord(character), 0)
      if glyph_index:
        pixels = draw_character(draw, punctuation_font if use_gothic else draw_font, x, y + 1, False)
        set_character(font.glyphs[glyph_index], pixels)
        widths[glyph_index] = CharacterWidth(1, 12, 12)
  return font.save()


def create_font_index(data: bytes) -> bytes:
  font = NFTR(data)
  mapping = font.characterMap
  for block in font.mappingBlocks:
    if block.type == 1:
      for code in range(block.firstCharacterCode, block.lastCharacterCode + 1):
        mapping.setdefault(code, 0xFFFF)

  # Each page has 16 masks and their first glyph indices. Nonconsecutive glyphs use an explicit list.
  index = [0] * 256
  for page in sorted({code >> 8 for code in mapping}):
    start = len(index)
    index[page] = start
    index.extend([0] * 32)
    for group in range(16):
      first = (page << 8) | (group << 4)
      codes = [code for code in range(first, first + 16) if code in mapping]
      if not codes:
        continue
      glyphs = [mapping[code] for code in codes]
      base = glyphs[0]
      if base >= 0x8000 or glyphs != list(range(base, base + len(glyphs))):
        base = 0x8000 | len(index)
        index.extend(glyphs)
      index[start + group * 2] = sum(1 << (code - first) for code in codes)
      index[start + group * 2 + 1] = base
  return struct.pack(f"<{len(index)}H", *index)


def export_image(font: NFTR, path: str):
  image = Image.new("P", (font.glyphWidth * 64, ((len(font.glyphs) + 63) // 64) * font.glyphHeight))
  image.putpalette([255, 255, 255, 0, 0, 0, 128, 128, 128, 255, 128, 128] + [0] * (256 * 3 - 12))
  for index, glyph in enumerate(font.glyphs):
    cell = Image.frombytes("P", (glyph.width, glyph.height), bytes(glyph.getPixels()))
    image.paste(cell, (index % 64 * glyph.width, index // 64 * glyph.height))
  image.save(path)


def main():
  archive = NARC.fromFile("original_files/B2W2/data/a/0/2/3")
  characters = read_characters()
  output = "out/B2W2/fonts"
  os.makedirs(output, exist_ok=True)
  for index in range(3):
    data = create_font(archive.files[index], characters, index)
    with open(f"{output}/{index:04}.nftr", "wb") as writer:
      writer.write(data)
    export_image(NFTR(data), f"{output}/{index:04}.png")


if __name__ == "__main__":
  main()
