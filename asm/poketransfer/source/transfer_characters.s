.section .rodata
.balign 4
.global TransferClient_Characters
.global TransferClient_CharactersEnd
TransferClient_Characters:
.incbin "build/characters.bin"
TransferClient_CharactersEnd:
