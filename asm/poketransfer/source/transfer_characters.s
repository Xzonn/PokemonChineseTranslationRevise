.section .rodata
.balign 4
.global TransferClient_Characters
.global TransferClient_CharactersEnd
TransferClient_Characters:
.incbin "build/characters.bin"
TransferClient_CharactersEnd:
.balign 4
.global TransferReceiver_Messages
TransferReceiver_Messages:
.incbin "build/receiver_messages.bin"
