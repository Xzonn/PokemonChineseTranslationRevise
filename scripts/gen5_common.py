GROUPS = {"BW": ["B", "W"], "B2W2": ["B2", "W2"]}
GAME_GROUPS = {game: group for group, games in GROUPS.items() for game in games}
TEXT_ARCHIVES = {"a/0/0/2": "messages_common", "a/0/0/3": "messages_script"}
EMBEDDED_TEXTS = {f"a/1/1/{index}": 1 for index in range(2, 6)}
