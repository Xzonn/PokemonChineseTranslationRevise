.syntax unified
.arch armv5te
.arm

@ nds-bootstrap retail/apfix/files/IRBJ-FFFF.ips and IRAJ-FFFF.ips.
.section .ap_hook, "ax", %progbits
    bl AP_Apply

.section .ap_code, "ax", %progbits
AP_Apply:
    push {r0, r1, r2, r3, r4, r5}
    ldm r5, {r0, r1}
    cmp r0, #230
    ldreq r2, [r1, #0x90]
    streq r2, [r1, #0x8C]
    ldreq r2, [r1, #0x130]
    streq r2, [r1, #0x12C]
    cmp r0, #231
    ldreq r2, AP_ReturnTrue
    streq r2, [r1, #0x1B8]
    pop {r0, r1, r2, r3, r4, r5}
    ldr pc, [pc, #-4]
#ifdef W
    .word 0x02086214
#else
    .word 0x020861FC
#endif
AP_ReturnTrue:
    .thumb
    movs r0, #1
    bx lr
