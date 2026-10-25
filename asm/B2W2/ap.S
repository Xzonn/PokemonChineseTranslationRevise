.syntax unified
.arch armv5te
.arm

@ nds-bootstrap retail/apfix/files/IREJ-A756.ips and IRDJ-FFFF.ips.
#ifdef W2
.equ AP_SHIFT, 0x20
#else
.equ AP_SHIFT, 0
#endif

.section .ap_hook, "ax", %progbits
    b AP_Apply

.section .ap_code, "ax", %progbits
.balign 4
.global AP_BlockStart
AP_BlockStart:
AP_Check1:
    ldr r0, 1f
    bx lr
1:  .word 0xA883
AP_Check2:
    ldr r0, 1f
    bx lr
1:  .word 0xB3CF
AP_Check3:
    ldr r0, 1f
    bx lr
1:  .word 0xC127
AP_Check4:
    ldr r0, 1f
    bx lr
1:  .word 0xAA65

AP_Target:
    .word 0x0217C3AC + AP_SHIFT
AP_Expected:
    .thumb
    bne AP_Expected - 4
    bx lr
    .arm

.global AP_Apply
AP_Apply:
    push {r0, r1, r2, r3, r4, lr}
    ldr r0, AP_Target
    ldr r1, [r0]
    ldr r2, AP_Expected
    cmp r1, r2
    moveq r3, #0
    strheq r3, [r0]
    moveq r3, #1
    strbeq r3, [r0, #0xDE]
    adr r0, AP_Table
1:
    ldr r1, [r0]
    cmp r1, #1
    popeq {r0, r1, r2, r3, r4, pc}
    ldr r2, [r1]
    ldr r3, [r0, #4]
    cmp r2, r3
    ldreq r4, [r0, #8]
    streq r4, [r1]
    add r0, r0, #12
    b 1b

AP_Table:
    .word 0x02180354 + AP_SHIFT, 0x6A180828 + AP_SHIFT, AP_Check1 + 0x68000000
    .word 0x02180400 + AP_SHIFT, 0x6A180828 + AP_SHIFT, AP_Check2 + 0x68000000
    .word 0x021804AC + AP_SHIFT, 0x6A180828 + AP_SHIFT, AP_Check3 + 0x68000000
    .word 0x021A3D60 + AP_SHIFT, 0x6A1A33CC + AP_SHIFT, AP_Check4 + 0x68000000
    .word 1
.global AP_BlockEnd
AP_BlockEnd:
