.syntax unified
.arch armv5te
.thumb
.section .text,"ax",%progbits
.balign 4
.global Native_Init
.type Native_Init,%function
.thumb_func
Native_Init:
#if defined(B) || defined(W)
  push {r4, r5, r6, r7, lr}
  sub sp, #0x84
  add r7, sp, #0x2c
  adds r7, #2
#else
  push {r4, r5, r6, r7, lr}
  sub sp, #0x84
  adds r5, r0, #0
  add r0, sp, #0x2c
#endif
  ldr r3, =Native_InitReturn
  bx r3
.size Native_Init, .-Native_Init
.ltorg

.balign 4
.global Native_Start
.type Native_Start,%function
.thumb_func
Native_Start:
  push {r3, r4, r5, lr}
  adds r4, r0, #0
  adds r5, r1, #0
  movs r0, #2
  ldr r3, =Native_StartReturn
  bx r3
.size Native_Start, .-Native_Start
.ltorg

.section .client_convert,"",%progbits
.arm
// PPCONV_ConvertStr: names are converted in place with the Pokemon in r6.
// Box names use a separate destination and r6 points to MB_CHILD_WORK.
  push {r4, r5, r6, lr}
  mov r4, r0
  mov r5, r1
  cmp r0, r1
  mov r0, r6
  mov r6, r2
  bne .Lbox
  mov r1, #12                 // ID_PARA_country_code
  mov r2, #0
  ldr r3, .Lppp_get
  blx r3
  b .Llanguage
.Lbox:
  ldr r0, [r0, #0x8e8]       // dataWork
  ldr r0, [r0, #0x258]       // pMyStatus
  ldrb r0, [r0, #0x1d]       // region_code
.Llanguage:
  cmp r0, #8
  ldreq r1, .Lkorean
  ldreq r2, .Lkorean_count
  ldrne r1, .Lchinese
  ldrne r2, .Lchinese_count
  ldr r3, =0xffff
.Lconvert:
  subs r6, r6, #1
  popmi {r4, r5, r6, pc}
  ldrh r0, [r4], #2
  cmp r0, r3
  strheq r0, [r5]
  popeq {r4, r5, r6, pc}
  cmp r0, r2
  addlo r0, r0, r0
  ldrhlo r0, [r1, r0]
  movhs r0, #0x3f
  strh r0, [r5], #2
  b .Lconvert
.ltorg
.org 0x88
.Lppp_get: .word 0
.Lkorean: .word 0
.Lkorean_count: .word 0
.Lchinese: .word 0
.Lchinese_count: .word 0

.section .client_nickname,"",%progbits
.arm
#if defined(B) || defined(W)
.equ SelectGet, 0x0200AE2C
.equ SelectNames, 0x0206405C
.equ SelectRaw, 0x020336F8
.equ SelectString, 0x02033454
#else
.equ SelectGet, 0x02006920
.equ SelectNames, 0x02057944
.equ SelectRaw, 0x0202AAA1
.equ SelectString, 0x0202A8F1
#endif
  push {r4-r8, lr}
  mov r4, r0
  mov r5, r2
  ldr r6, =SelectGet
  blx r6
  mov r0, r4
  mov r1, #12
  mov r2, #0
  blx r6
  cmp r0, #1
  popne {r4-r8, pc}
  mov r0, r4
  mov r1, #117
  mov r2, #0
  blx r6
  cmp r0, #0
  popne {r4-r8, pc}
  mov r0, r4
  mov r1, #5
  mov r2, #0
  blx r6
  mov r7, r0
  ldr r8, =SelectNames
  ldr r8, [r8]
  // Read section 1 through a local copy of the selection screen's message handle.
  sub sp, sp, #0x60
  ldm r8, {r0-r3, r4, r6, ip}
  stm sp, {r0-r3, r4, r6, ip}
  ldr r1, [r0, #12]
  ldr r2, [r0, #16]
  sub r4, r4, r1
  add r4, r4, r2
  str r4, [sp, #16]
  mov r0, sp
  mov r1, r7
  add r2, sp, #32
  mov r3, #32
  ldr ip, =SelectRaw
  blx ip
  add r0, r5, #8
  add r1, sp, #32
  ldr ip, =0xffff
.Lmatch:
  ldrh r2, [r0], #2
  ldrh r3, [r1], #2
  cmp r2, r3
  bne .Ldone
  cmp r2, ip
  bne .Lmatch
  mov r0, r8
  mov r1, r7
  mov r2, r5
  ldr ip, =SelectString
  blx ip
.Ldone:
  add sp, sp, #0x60
  pop {r4-r8, pc}
.ltorg
