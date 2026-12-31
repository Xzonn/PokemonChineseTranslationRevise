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


def system_font_inputs():
  return [ImageFont.truetype(name, 12).path.replace("\\", "/") for name in ("simsun.ttc", "msgothic.ttc")]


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
