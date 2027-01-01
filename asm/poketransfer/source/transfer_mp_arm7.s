.syntax unified
.arm
.section .text.transfer_mp_arm7, "ax", %progbits
.balign 4
.global TransferMP_ARM7Start
TransferMP_ARM7Start:

@ Combine the transitions reported for both KEY transmit buffers.
RecordKeyCompletion:
#if defined(GAME_D) || defined(GAME_P)
    push {r4, r5, r6, lr}
    ldr r0, =0x0380FFF4
    ldr r4, [r0]
    ldr r0, =0x42C
    add r4, r4, r0
    add r0, r4, #0x50
    bl NativeWL_CheckKeyTxEnd
    mov r5, r0
    add r0, r4, #0x64
    bl NativeWL_CheckKeyTxEnd
    orr r0, r5, r0, lsl #1
#else
    orr r0, r4, r0
#endif
    ldr r1, =TransferMP_KeyEvents
    ldrh r2, [r1]
    tst r0, #1
    orrne r2, r2, #0x0400
    tst r0, #2
    orrne r2, r2, #0x8000
    strh r2, [r1]
#if defined(GAME_D) || defined(GAME_P)
    cmp r0, #0
    movne r0, #1
    pop {r4, r5, r6, lr}
    bx lr
#else
    ldr pc, =NativeWL_KeyCompletion + 4
#endif

@ Publish and consume the latched events together with this poll's register state.
ReadMPKeyStatus:
    push {r0, r1, r4, lr}
    mov r0, #0x01000000
    bl NativeARM7_DisableIrqMask
    mov r4, r0
    ldr r0, =TransferMP_KeyEvents
    ldrh r2, [r0]
#if defined(GAME_D) || defined(GAME_P)
    ldr r3, [sp, #8]
    ldrh r3, [r3, #6]
#else
    ldrh r3, [r5, #6]
#endif
    orr r2, r2, r3
    ldr r1, =0x04808094
    ldrh r3, [r1, #4]
    and r3, r3, #0x8000
    orr r2, r2, r3, lsr #4
    ldrh r3, [r1]
    and r3, r3, #0x8000
    orr r2, r2, r3, lsr #3
    ldr r1, [sp, #4]
#if defined(GAME_D) || defined(GAME_P)
    ldrh r3, [r1, #0x18]
    orr r2, r2, r3
#endif
    strh r2, [r1, #0x18]
    mov r2, #0
    strh r2, [r0]
    mov r0, r4
    bl NativeARM7_EnableIrqMask
    pop {r0, r1, r4, lr}
#if defined(GAME_D) || defined(GAME_P)
    ldr pc, =NativeWL_RxMPKeyStatus + 0x30
#else
    ldr pc, =NativeWL_RxMPKeyStatus + 0x2C
#endif

CheckMPBufferEmpty:
#if defined(GAME_D) || defined(GAME_P)
    and r1, r4, #0x0400
    mov r1, r1, lsr #10
    and r0, r4, #0x6000
#else
    and r1, r6, #0x0400
    mov r1, r1, lsr #10
    and r0, r6, #0x6000
#endif
    ldr pc, =NativeWMSP_MPBufferEmpty + 0x14
.ltorg
.global TransferMP_ARM7End
TransferMP_ARM7End:

.section .rodata
.balign 4
.global TransferMP_Patches
TransferMP_Patches:
#if defined(GAME_D) || defined(GAME_P)
    .word NativeWL_KeyCompletion, 0xE92D4010, RecordKeyCompletion
    .word NativeWL_RxMPKeyStatus, 0xE1D161B8, ReadMPKeyStatus
    .word NativeWMSP_MPBufferEmpty, 0xE2040B0A, CheckMPBufferEmpty
#else
    .word NativeWL_KeyCompletion, 0xE1840000, RecordKeyCompletion
    .word NativeWL_RxMPKeyStatus, 0xE59F2068, ReadMPKeyStatus
    .word NativeWMSP_MPBufferEmpty, 0xE2060B0A, CheckMPBufferEmpty
#endif
.global TransferMP_PatchesEnd
TransferMP_PatchesEnd:

.bss
.balign 32
.global TransferMP_KeyEvents
TransferMP_KeyEvents:
    .space 32
