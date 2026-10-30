.syntax unified
.arch armv5te
.thumb

#if defined(B) || defined(W)
.equ NAMEIN_WORK, 0x68
#else
.equ NAMEIN_WORK, 0x74
#endif

.global Pinyin_SetupHook
.thumb_func
Pinyin_SetupHook:
    cmp r5, #0
    beq 1f
    cmp r5, #4
    bhi 2f
    ldr r0, =SetupOriginal
    bx r0
1:
    movs r0, #13
    strh r0, [r4, #28]
    movs r0, #6
    strh r0, [r4, #30]
    ldr r0, =MoveHorizontal
    str r0, [r4, #16]
    ldr r0, =MoveVertical
    str r0, [r4, #20]
    ldr r0, =Pinyin_KeyAction
    str r0, [r4, #24]
2:
    ldr r0, =SetupContinue
    bx r0
.pool

.global Pinyin_InputHook
.thumb_func
Pinyin_InputHook:
    cmp r1, #13
    blo 2f
    cmp r1, #17
    bhi 1f
    subs r1, #1
    movs r0, r4
    adds r0, #0xE0
    str r1, [r0, #4]
    cmp r1, #12
    bne 1f
    movs r1, #1
    str r1, [r0]
1:
    ldr r0, =InputContinue
    bx r0
2:
    ldr r0, =InputOriginal
    bx r0
.pool

.global Pinyin_ModeHook
.thumb_func
Pinyin_ModeHook:
    push {r3, r4, r5, lr}
    movs r4, r0
    bl Pinyin_ChangeMode
    movs r1, r0
    movs r0, r4
    movs r4, #0x43
    lsls r4, #2
    ldr r2, [r0, r4]
    ldr r3, =ModeContinue
    bx r3
.pool

.global Pinyin_DispatchHook
.thumb_func
Pinyin_DispatchHook:
    cmp r5, #12
    blo 2f
    cmp r5, #16
    bhi 1f
    movs r0, r4
    adds r0, #NAMEIN_WORK
    add r1, sp, #4
    movs r2, r5
    bl Pinyin_Action
    bl PlaySound
1:
    ldr r0, =DispatchContinue
    bx r0
2:
    movs r0, r4
    adds r0, #NAMEIN_WORK
    add r1, sp, #4
    movs r2, r5
    bl Pinyin_BeforeAction
    ldr r0, =DispatchOriginal
    bx r0
.pool

.global Font_LoadMappingHook
.thumb_func
Font_LoadMappingHook:
    movs r1, r0
    movs r0, r5
    movs r2, r7
    bl Font_LoadMapping
    ldr r0, =FontMappingContinue
    bx r0
.pool

.section .rodata
.balign 4
.global gPinyinTableBin
gPinyinTableBin:
.incbin "pinyin_table.data"

.balign 2
.global gKanaTables
gKanaTables:
.incbin "hiragana.data"
.incbin "katakana.data"
