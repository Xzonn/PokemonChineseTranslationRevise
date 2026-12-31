GROUPS = {"BW": ["B", "W"], "B2W2": ["B2", "W2"]}
TEXT_ARCHIVES = {"a/0/0/2": "messages_common", "a/0/0/3": "messages_script"}
EMBEDDED_TEXTS = {f"a/1/1/{index}": 1 for index in range(2, 6)}


def read_text_list(group: str, folder: str) -> dict[int, tuple[str, str]]:
  with open(f"texts/{group}/{folder}_list.txt", "r", -1, "utf8") as reader:
    lines = reader.read().splitlines()
  entries = {}
  for line in lines:
    index, source, path = line.split("\t")
    entries[int(index)] = (source, path.removesuffix(".txt"))
  return entries
