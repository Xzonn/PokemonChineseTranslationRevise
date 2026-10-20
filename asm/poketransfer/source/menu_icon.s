.syntax unified
.cpu arm946e-s
.thumb

.global TransferMenu_GetIcon
.thumb_func
TransferMenu_GetIcon:
    movs r3, #0x88
    lsls r3, r3, #1
    ldr r3, [r0, r3]
    bx lr
