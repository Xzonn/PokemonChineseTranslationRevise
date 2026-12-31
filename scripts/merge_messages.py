import io
import os

from build_common import prepare_message, write_bytes
from helper import DIR_TEMP, DIR_TEXTS, GAMES, GameInfo, load_game_data


def merge_messages(games: list[GameInfo], texts_root: str, output_root: str, is_japanese: bool = False):
  version = os.environ.get("XZ_PATCH_VERSION", "UNKNOWN")[:7]
  if is_japanese:
    version += "+J"

  for game_info in games:
    game = game_info["game"]
    file_name = game_info["file_name"]
    if is_japanese:
      file_name = file_name.replace(".txt", "_J.txt")
    languages = game_info["languages"]
    game_data = load_game_data(game_info, texts_root)

    file_ids = sorted(game_data[languages[0]].keys())
    with io.StringIO() as writer:
      writer.write("#4\n")
      for lang_i, language in enumerate(languages):
        for file_id in file_ids:
          if is_japanese and f"{game}-{file_id}" in {"DP-324", "DP-356", "Pt-369", "Pt-408", "HGSS-198", "HGSS-232"}:
            continue
          lines = game_data[language].get(file_id, game_data[languages[0]][file_id])
          if len(lines) == 0:
            continue

          if len(languages) == 1:
            writer.write(f"{file_id}\n")
          else:
            writer.write(f"{file_id}-{lang_i}\n")

          for i, line in lines.items():
            if is_japanese and f"{game}-{file_id}" in {"DP-13", "DP-23", "Pt-17"} and line.startswith("盒子"):
              continue

            writer.write(f"{i}\t{prepare_message(line, version)}\n")

      write_bytes(f"{output_root}/{game}/{file_name}", writer.getvalue().encode("utf8"), if_changed=True)
    print(f"Merged: {game}/{file_name}")


if __name__ == "__main__":
  is_japanese = os.environ.get("XZ_PATCH_JAPANESE", "0") == "1"
  merge_messages(GAMES, DIR_TEXTS, DIR_TEMP, is_japanese)
