.syntax unified
.arm
.text
.align 2
.global TransferClient_CommonInit
.type TransferClient_CommonInit, %function
TransferClient_CommonInit:
    mov ip, r0
    push {r3, r4, r5, r6, r7, r8, lr}
    sub sp, sp, #4
    mov r4, #0
    bx ip
.size TransferClient_CommonInit, .-TransferClient_CommonInit
