import json
import os

GROUPS = {"BW": ["B", "W"], "B2W2": ["B2", "W2"]}
TEXT_ARCHIVES = {"a/0/0/2": "messages_common", "a/0/0/3": "messages_script"}
EMBEDDED_TEXTS = {f"a/1/1/{index}": 1 for index in range(2, 6)}


def write_bytes(path: str, data: bytes, *, if_changed: bool = False):
  if if_changed and os.path.isfile(path) and read_bytes(path) == data:
    return
  os.makedirs(os.path.dirname(path), exist_ok=True)
  with open(path, "wb") as writer:
    writer.write(data)


def read_bytes(path: str) -> bytes:
  with open(path, "rb") as reader:
    return reader.read()


def read_json(path: str):
  with open(path, "r", -1, "utf8") as reader:
    return json.load(reader)


def read_text_list(group: str, folder: str) -> dict[int, tuple[str, str]]:
  with open(f"texts/{group}/{folder}_list.txt", "r", -1, "utf8") as reader:
    lines = reader.read().splitlines()
  entries = {}
  for line in lines:
    index, source, path = line.split("\t")
    entries[int(index)] = (source, path.removesuffix(".txt"))
  return entries


def original_path(group: str, game: str, path: str) -> str:
  variant = f"original_files/{group}/{game}/{path}"
  return variant if os.path.isfile(variant) else f"original_files/{group}/{path}"
