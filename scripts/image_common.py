import copy
from itertools import batched

from build_common import original_path, read_json
from ndspy import _common, color, lz10, lz11
from ndspy.narc import NARC
from nitrogfx.convert import NCER, NCGR, NCLR, NSCR, Tile, json_to_ncer
from nitrogfx.util import TilesetBuilder
from PIL import Image


def decode(data: bytes) -> bytes:
  if data[0] == 0x10:
    return bytes(lz10.decompress(data))
  if data[0] == 0x11:
    return bytes(lz11.decompress(data))
  return bytes(data)


def encode(data: bytes, original: bytes) -> bytes:
  if original[0] == 0x10:
    return bytes(lz10.compress(data))
  if original[0] == 0x11:
    return bytes(lz11.compress(data))
  return data


def palette_colors(data: bytes) -> list[tuple[int, int, int]]:
  palette = NCLR.unpack(decode(data))
  return [
    color.convert(
      (red >> 3, green >> 3, blue >> 3, 1), color.ColorFormat.TUPLE_RGB5A1, color.ColorFormat.TUPLE_RGBA255
    )[:3]
    for red, green, blue in palette.colors
  ]


def save_graphics(graphics: NCGR, original: bytes) -> bytes:
  template = decode(original)
  header = list(_common.NDS_STD_FILE_HEADER.unpack_from(template))
  dimensions = graphics.width * graphics.height
  data = bytearray(graphics.pack())
  data[0x1C:0x24] = template[0x1C:0x24]
  if len(graphics.tiles) <= dimensions:
    data[0x18:0x1C] = template[0x18:0x1C]
  if header[-1] == 1 and not graphics.ncbr:
    data = data[:-16]
  elif header[-1] == 2:
    data[-16:] = template[-16:]
  header[3] = len(data)
  _common.NDS_STD_FILE_HEADER.pack_into(data, 0, *header)
  return encode(bytes(data), original)


def map_position(index: int, width: int) -> int:
  columns = width // 8
  x, y = index % columns, index // columns
  return ((y // 32) * (columns // 32) + x // 32) * 1024 + y % 32 * 32 + x % 32 if width == 512 else index


def oam_position(oam):
  return (oam.x + 256) % 512 - 256, (oam.y + 128) % 256 - 128


def oam_tile_numbers(graphics: NCGR, cells: NCER, cell, oam):
  width, height = oam.get_size()
  for y in range(height // 8):
    for x in range(width // 8):
      if cells.mapping_type == 4:
        number = (oam.char // 32 + y) * graphics.width + oam.char % 32 + x
      else:
        number = cell.partition_offset // 32 + oam.char * (1 << cells.mapping_type) + y * (width // 8) + x
      yield x * 8, y * 8, number


def indexed_image(size, colors):
  image = Image.new("P", size)
  image.putpalette([channel for entry in colors for channel in entry])
  image.info["transparency"] = bytes(0 if index % 16 == 0 else 255 for index in range(len(colors)))
  return image


def render_sprite(graphics: NCGR, cells: NCER, cell, colors, palette_bank=None):
  active = [oam for oam in cell.oam if oam.rot or not oam.sizeDisable]
  if not active:
    return indexed_image((1, 1), colors), [0, 0]
  positions = [(*oam_position(oam), *oam.get_size()) for oam in active]
  left, top = min(position[0] for position in positions), min(position[1] for position in positions)
  right = max(x + width for x, y, width, height in positions)
  bottom = max(y + height for x, y, width, height in positions)
  image = indexed_image((right - left, bottom - top), colors)
  for oam in reversed(active):
    width, height = oam.get_size()
    part = Image.new("P", (width, height))
    bank = oam.pal if palette_bank is None else palette_bank
    for x, y, number in oam_tile_numbers(graphics, cells, cell, oam):
      values = graphics.tiles[number].get_data()
      tile = Image.frombytes("P", (8, 8), bytes(value + bank * 16 if value else 0 for value in values))
      part.paste(tile, (x, y))
    if not oam.rot:
      if oam.rotsca & 8:
        part = part.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
      if oam.rotsca & 16:
        part = part.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
    x, y = oam_position(oam)
    mask = Image.frombytes("L", part.size, bytes(255 if value else 0 for value in part.get_flattened_data()))
    image.paste(part, (x - left, y - top), mask)
  return image, [left, top]


class PngImage:
  def __init__(self, source, colors):
    self.image = source.convert("RGBA")
    self.indices = list(source.get_flattened_data()) if source.mode == "P" else None
    self.colors = colors
    self.pixels = list(self.image.get_flattened_data())
    self.lookups = {}
    entries = list(dict.fromkeys(pixel[:3] for pixel in self.pixels if pixel[3]))
    samples = Image.new("RGB", (max(1, len(entries)), 1))
    if entries:
      samples.putdata(entries)
    ranges = [(bank, bank * 16 + 1, bank * 16 + 16) for bank in range(max(1, len(colors) // 16))]
    ranges.append((None, 1, len(colors)))
    for bank, start, end in ranges:
      self.lookups[bank] = {}
      values = colors[start:end]
      for index, entry in enumerate(values, start if bank is None else 1):
        self.lookups[bank].setdefault(entry, index)
      palette = Image.new("P", (1, 1))
      palette.putpalette([channel for entry in values + [values[-1]] * (256 - len(values)) for channel in entry])
      converted = samples.quantize(palette=palette, dither=Image.Dither.NONE).convert("RGB")
      for entry, mapped in zip(entries, converted.get_flattened_data()):
        self.lookups[bank].setdefault(entry, self.lookups[bank][mapped])

  def pixel(self, x, y, bank, bpp=4):
    if not 0 <= x < self.image.width or not 0 <= y < self.image.height:
      return 0
    position = y * self.image.width + x
    red, green, blue, alpha = self.pixels[position]
    if not alpha:
      return 0
    rgb = red, green, blue
    if self.indices is not None:
      index = self.indices[position]
      if index < len(self.colors) and (bpp == 8 or index // 16 == bank):
        return index if bpp == 8 else index % 16
    return self.lookups[None if bpp == 8 else bank][rgb]


def read_png(path, colors):
  with Image.open(path) as source:
    return PngImage(source, colors)


def import_screens(archive, original, folder, job, edited):
  index = job["graphics"]
  graphics = NCGR.unpack(decode(original[index]))
  # 共用 RGBA 图片按绘制时的调色板还原索引，各版本沿用自己的显示配色。
  palettes = NARC.fromFile(job["palette_source"]).files if "palette_source" in job else original
  used = set()
  if "tile_range" in job:
    start, limit = job["tile_range"]
    layouts = (view["layout"] for view in job["screens"])
  else:
    start, limit = 0, job.get("tile_limit", 1024)
    layouts = range(len(original))
  for number in layouts:
    if number in edited:
      continue
    data = decode(original[number])
    if data[:4] == b"RCSN":
      screen = NSCR.unpack(data)
      if screen.is8bpp == (graphics.bpp == 8):
        used.update(entry.tile for entry in screen.map)
  tiles = TilesetBuilder()
  tile_indices = []
  for number, tile in enumerate(graphics.tiles[:limit]):
    if number not in used:
      continue
    entry = tiles.get_map_entry(tile)
    if entry.tile == len(tile_indices):
      tile_indices.append(number)
  available = iter(number for number in range(start, limit) if number not in used)
  for view in job["screens"]:
    if "png" not in view:
      continue
    layout = view["layout"]
    screen = NSCR.unpack(decode(original[layout]))
    image = read_png(f"{folder}/{view['png']}", palette_colors(palettes[view["palette"]]))
    assert image.image.size == (screen.width, screen.height), view["png"]
    for position in range(len(screen.map)):
      mapped = map_position(position, screen.width)
      bank = view.get("palette_bank", screen.map[mapped].pal) if graphics.bpp == 4 else 0
      x, y = position % (screen.width // 8) * 8, position // (screen.width // 8) * 8
      tile = Tile(bytes(image.pixel(x + dx, y + dy, bank, graphics.bpp) for dy in range(8) for dx in range(8)))
      entry = tiles.get_map_entry(tile)
      if entry.tile == len(tile_indices):
        number = next(available)
        tile_indices.append(number)
        while len(graphics.tiles) <= number:
          graphics.tiles.append(Tile(bytes(64)))
        graphics.tiles[number] = tile
      entry.tile = tile_indices[entry.tile]
      entry.pal = bank
      screen.map[mapped] = entry
    archive.files[layout] = encode(screen.pack(), original[layout])
  archive.files[index] = save_graphics(graphics, original[index])


def import_sprites(archive, original, folder, job):
  index, cell_index = job["graphics"], job["cells"]
  graphics = NCGR.unpack(decode(original[index]))
  fixed = job.get("fixed", False)
  source_cells = NCER.unpack(decode(original[cell_index]))
  if "layout" in job:
    cells = json_to_ncer(f"{folder}/{job['layout']}")
  else:
    cells = source_cells if fixed else NCER.unpack(decode(original[cell_index]))
  assert cells.mapping_type < 4 and all(cell.partition_size == 0 for cell in cells.cells)
  colors = palette_colors(original[job["palette"]])
  alignment = 1 << cells.mapping_type
  tiles, blocks = [], {}
  for view in job["frames"]:
    if "png" in view:
      cell = cells.cells[view["cell"]]
      image = read_png(f"{folder}/{view['png']}", colors)
      origin_x, origin_y = view["origin"]
    else:
      cell = copy.deepcopy(source_cells.cells[view["cell"]])
      cells.cells[view["cell"]] = cell
      source, (origin_x, origin_y) = render_sprite(graphics, source_cells, cell, colors, job.get("palette_bank"))
      image = PngImage(source, colors)
    oams = [cell.oam[i] for i in view["oams"]] if "oams" in view else cell.oam
    parts = [(oam, Image.new("P", oam.get_size())) for oam in oams if oam.rot or not oam.sizeDisable]
    pixels = [part.load() for oam, part in parts]
    for y in range(image.image.height):
      for x in range(image.image.width):
        if not image.pixels[y * image.image.width + x][3]:
          continue
        selected = None
        for part_index, (oam, part) in enumerate(parts):
          left, top = oam_position(oam)
          dx, dy = x + origin_x - left, y + origin_y - top
          bank = job.get("palette_bank", oam.pal)
          if 0 <= dx < part.width and 0 <= dy < part.height:
            rgb = image.pixels[y * image.image.width + x][:3]
            native = image.indices is not None and image.indices[y * image.image.width + x] // 16 == bank
            value = image.pixel(x, y, bank)
            mapped = colors[bank * 16 + value]
            distance = 0 if native else sum((one - two) ** 2 for one, two in zip(rgb, mapped))
            if selected is None or distance < selected[0]:
              selected = distance, part_index, dx, dy, value
            if distance == 0:
              break
        assert selected is not None, (view["cell"], x, y)
        _, part_index, dx, dy, value = selected
        pixels[part_index][dx, dy] = value
    for oam, part in parts:
      if not oam.rot:
        if oam.rotsca & 8:
          part = part.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
        if oam.rotsca & 16:
          part = part.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
      block = tuple(
        part.crop((x, y, x + 8, y + 8)).tobytes() for y in range(0, part.height, 8) for x in range(0, part.width, 8)
      )
      if fixed:
        for (_, _, number), data in zip(oam_tile_numbers(graphics, cells, cell, oam), block):
          graphics.tiles[number] = Tile(data)
        continue
      if block not in blocks:
        while len(tiles) % alignment:
          tiles.append(Tile(bytes(64)))
        blocks[block] = len(tiles)
        tiles.extend(Tile(data) for data in block)
      oam.char = blocks[block] // alignment
      assert oam.char < 1024, index
  if not fixed:
    graphics.tiles = tiles
    archive.files[cell_index] = encode(cells.pack(), original[cell_index])
  archive.files[index] = save_graphics(graphics, original[index])


def import_direct(archive, original, folder, job):
  index = job["graphics"]
  graphics = NCGR.unpack(decode(original[index]))
  palette = job["palette"]
  if job.get("import_palette"):
    with Image.open(f"{folder}/{job['parts'][0]['png']}") as source:
      colors = list(batched(source.getpalette(), 3))
    nclr = NCLR.unpack(decode(original[palette]))
    nclr.colors = colors
    archive.files[palette] = encode(nclr.pack(), original[palette])
  else:
    colors = palette_colors(original[palette])
  for view in job["parts"]:
    image = read_png(f"{folder}/{view['png']}", colors)
    left, top, right, bottom = view["rectangle"]
    screen = NSCR.unpack(decode(original[view["layout"]])) if "layout" in view else None
    assert image.image.size == (right - left, bottom - top), view["png"]
    for y in range(top, bottom, 8):
      for x in range(left, right, 8):
        if screen:
          entry = screen.map[map_position(y // 8 * (screen.width // 8) + x // 8, screen.width)]
          number, bank = entry.tile, entry.pal
        else:
          number, bank = y // 8 * graphics.width + x // 8, view.get("palette_bank", 0)
        pixels = bytes(
          image.pixel(x - left + dx, y - top + dy, bank, graphics.bpp) for dy in range(8) for dx in range(8)
        )
        tile = Tile(pixels)
        graphics.tiles[number] = tile.flipped(entry.xflip, entry.yflip) if screen else tile
  archive.files[index] = save_graphics(graphics, original[index])


def import_bitmap(archive, original, folder, job):
  index = job["graphics"]
  with Image.open(f"{folder}/{job['png']}") as source:
    image = source.convert("RGB")
  assert image.size == (256, 192), job["png"]
  old = color.loadPalette(decode(original[index]))
  values = [
    color.convert((*rgb, 255 if alpha else 0), color.ColorFormat.TUPLE_RGBA255, color.ColorFormat.TUPLE_RGB5A1)
    for rgb, (red, green, blue, alpha) in zip(image.get_flattened_data(), old)
  ]
  archive.files[index] = encode(color.savePalette(values), original[index])


def read_image_config(group: str, game: str):
  resources = {}
  for job in read_json("textures/images.json"):
    if job["group"] == group and job.get("game", game) == game:
      if job.get("palette_game", game) != game:
        job["palette_source"] = original_path(group, job["palette_game"], f"data/{job['resource']}")
      resources.setdefault(job["resource"], []).append(job)
  return resources


def image_inputs(jobs):
  if jobs:
    yield "textures/images.json"
    yield "scripts/image_common.py"
  for job in jobs:
    if "palette_source" in job:
      yield job["palette_source"]
    for view in [job, *job.get("screens", []), *job.get("frames", []), *job.get("parts", [])]:
      for key in ("png", "layout"):
        if isinstance(view.get(key), str):
          yield f"textures/{view[key]}"


def import_images(archive, original, jobs):
  edited = {view["layout"] for job in jobs if job["type"] == "screen" for view in job["screens"] if "png" in view}
  handlers = {"sprite": import_sprites, "direct": import_direct, "bitmap": import_bitmap}
  for job in jobs:
    if job["type"] == "screen":
      import_screens(archive, original, "textures", job, edited)
    else:
      handlers[job["type"]](archive, original, "textures", job)
