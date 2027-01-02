.syntax unified
.arm
.section .text.transfer_reset_arm7, "ax", %progbits
.align 2
.global TransferReset_ARM7Start
TransferReset_ARM7Start:

.type Schedule, %function
Schedule:
    push {r0, r1, r4, lr}
    mov r2, #0
    str r2, [sp]
    mov r1, #0x2000
    ldr r0, =TransferReset_Shared
    ldr r3, =Inspect
    ldr r4, =NativeARM7_SetAlarm
    mov lr, pc
    bx r4
    add sp, sp, #8
    pop {r4, lr}
    bx lr
.size Schedule, . - Schedule

.type Inspect, %function
Inspect:
    ldr r3, =0x0380F000
    ldr r2, [r3, #0xFF4]
    ldr r3, =TransferReset_Shared
    ldr r1, [r3, #64]
    cmp r1, #0
    bxeq lr
    sub r1, r2, #0x03800000
    cmp r1, #0xF000
    bhi Clear
    add r1, r2, #0x400
    ldrh r1, [r1, #4]
    cmp r1, #0x41
    bne Clear
    add r2, r2, #0x440
    ldrh r2, [r2]
    cmp r2, #0
    beq Clear
    ldr r2, =0x04808000
    ldrh r1, [r2, #0xB6]
    cmp r1, #0
    bne Clear
    ldrh r1, [r2, #0xB0]
    ands ip, r1, #4
    bne Clear
    ldrh r1, [r2, #0xA4]
    tst r1, #0x8000
    beq Clear
    ldr r0, =0x1FFE
    and r1, r0, r1, lsl #1
    ldr r0, =0x0480400C
    ldrh r1, [r1, r0]
    and r1, r1, #0xFC
    cmp r1, #0xC0
    bne Clear
    ldr r1, [r3, #68]
    add r1, r1, #1
    str r1, [r3, #68]
    cmp r1, #3
    bls Schedule
    mov r1, #4
    strh r1, [r2, #0xAE]
    str ip, [r3, #68]
    b Schedule
Clear:
    mov r2, #0
    str r2, [r3, #68]
    b Schedule
.size Inspect, . - Inspect

.global TransferReset_ARM7
.type TransferReset_ARM7, %function
TransferReset_ARM7:
    push {r4, r5, r6, lr}
    mov r5, #0
    mov r3, #1
    ldr r6, =TransferReset_Shared
    str r3, [r6, #64]
    str r5, [r6, #68]
    mov r0, r6
    ldr r4, =NativeARM7_CreateAlarm
    mov lr, pc
    bx r4
    bl Schedule
    ldr r4, =NativeWMSP_Reset
    mov lr, pc
    bx r4
    mov r0, r6
    ldr r4, =NativeARM7_CancelAlarm
    mov lr, pc
    bx r4
    str r5, [r6, #64]
    pop {r4, r5, r6, lr}
    bx lr
.size TransferReset_ARM7, . - TransferReset_ARM7
.ltorg
.global TransferReset_ARM7End
TransferReset_ARM7End:

.bss
.align 5
.global TransferReset_Shared
TransferReset_Shared:
    .space 96
