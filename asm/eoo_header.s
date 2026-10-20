.cpu arm946e-s
.syntax unified
.arm
.text

.global eoo_header
eoo_header:
    push {r0-r4, lr}
    ldr r0, =0x027FF000
    ldr r1, =0x023FE940
    mov r2, #0x160
1:
    ldr r3, [r0], #4
    str r3, [r1], #4
    subs r2, r2, #4
    bne 1b
    ldr r0, =0x023FE94C
    ldr r1, =0x4A555043
    str r1, [r0]
    pop {r0-r4, lr}
    ldr pc, =0x0237D000
.pool
