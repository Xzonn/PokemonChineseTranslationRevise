.syntax unified
.arm
.text
.align 2
.global TransferReset_Clean
.type TransferReset_Clean, %function
TransferReset_Clean:
    bic r3, r0, #31
    add r0, r0, r1
1:
    cmp r3, r0
    blo 2f
    mov r3, #0
    mcr p15, 0, r3, c7, c10, 4
    bx lr
2:
    mcr p15, 0, r3, c7, c10, 1
    add r3, r3, #32
    b 1b
.size TransferReset_Clean, . - TransferReset_Clean

.global TransferReset_Invalidate
.type TransferReset_Invalidate, %function
TransferReset_Invalidate:
    mcr p15, 0, r0, c7, c6, 1
    bx lr
.size TransferReset_Invalidate, . - TransferReset_Invalidate

.global TransferReset_Exchange
.type TransferReset_Exchange, %function
TransferReset_Exchange:
    ldr r2, =NativeWMSP_ResetSlot
    b TransferWireless_ExchangeWord
.size TransferReset_Exchange, . - TransferReset_Exchange

.global TransferWireless_ExchangeWord
.type TransferWireless_ExchangeWord, %function
TransferWireless_ExchangeWord:
    push {r4, r5, r6, lr}
    mov r6, r2
    mrs r5, cpsr
    orr r3, r5, #0xC0
    msr cpsr_c, r3
    mrc p15, 0, r4, c5, c0, 2
    bic r2, r4, #0xF00
    orr r2, r2, #0x100
    mcr p15, 0, r2, c5, c0, 2
    nop
    nop
    mov r3, r6
    ldr r6, [r3]
    cmp r6, r0
    streq r1, [r3]
    mov r0, r3
    mov r1, #4
    bl TransferReset_Clean
    mcr p15, 0, r4, c5, c0, 2
    nop
    nop
    msr cpsr_c, r5
    mov r0, r6
    pop {r4, r5, r6, pc}
.size TransferWireless_ExchangeWord, . - TransferWireless_ExchangeWord
