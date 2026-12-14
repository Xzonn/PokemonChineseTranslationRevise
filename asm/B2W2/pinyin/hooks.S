.syntax unified
.arch armv5te
.thumb

.global Name_TradeMenu
.thumb_func
Name_TradeMenu:
    ldr r3, =0x118C
    ldr r3, [r4, r3]
    b 1f

.global Name_TradeScene
.thumb_func
Name_TradeScene:
    ldr r3, =0x118C
    ldr r3, [r5, r3]
1:
    cmp r3, #4                  // POKEMONTRADE_TYPE_EVENT
    beq 2f
    ldr r3, =RegisterNickname
    bx r3
2:
    push {r3, r4, r5, lr}
    adds r5, r0, #0
    adds r0, r2, #0
    adds r4, r1, #0
    ldr r2, [r5, #12]
    movs r1, #0x73
    bl PP_Get
    ldr r3, =RegisterNickname + 0x10
    bx r3

.global Name_Close
.thumb_func
Name_Close:
    push {r4, lr}
    bl Name_Finish
    adds r0, r6, #0
    ldr r3, =NameinRelease
    blx r3
    pop {r4, pc}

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

.global Gauge_GetPriority
.thumb_func
Gauge_GetPriority:
#if defined(B) || defined(W)
    cmp r1, #2
    blo 4f
    cmp r1, #3
    bhi 4f
#endif
    cmp r1, #3
    bne 3f
    cmp r0, #2
    blo 3f
    cmp r0, #6
    bhs 3f
    cmp r0, #4
    bhs 1f
    adds r0, #2
    b 3f
1:
    subs r0, #2
3:
    movs r1, #7
    subs r0, r1, r0
    lsls r1, r0, #1
    adds r0, r0, r1
    adds r0, r0, r2
    bx lr
#if defined(B) || defined(W)
4:
    movs r0, r2
    bx lr

.global Gauge_BasePriorityHook
.thumb_func
Gauge_BasePriorityHook:
    movs r1, #2
    b Gauge_ComponentPriorityHook

.global Gauge_HpPriorityHook
.thumb_func
Gauge_HpPriorityHook:
    movs r1, #1
Gauge_ComponentPriorityHook:
    push {r2, r3, lr}
    movs r2, r1
    @ r5 = slot * 0x80.
    lsrs r0, r5, #7
    ldr r1, [sp, #24]
    bl Gauge_GetPriority
    movs r1, r0
    add r0, sp, #96
    pop {r2, r3, pc}

.global Gauge_DamagePriorityHook
.thumb_func
Gauge_DamagePriorityHook:
    push {r2, r3, lr}
    movs r2, #0
    lsrs r0, r5, #7
    ldr r1, [sp, #24]
    bl Gauge_GetPriority
    add r1, sp, #96
    pop {r2, r3, pc}
#else
.global Gauge_PriorityHook
.thumb_func
Gauge_PriorityHook:
    push {r0, r2, r3, lr}
    movs r0, r6
    ldr r1, [sp, #28]
    movs r2, #0
    bl Gauge_GetPriority
    movs r1, r0
    pop {r0, r2, r3, pc}
#endif

#if defined(B2) || defined(W2)
.global Sort_FilterCursor
.thumb_func
Sort_FilterCursor:
    movs r0, r4
    ldrsh r1, [r0, r2]
    cmp r1, #0
    beq 2f
    subs r1, #1
    movs r3, #3
    muls r1, r3
    adds r1, #1
    adds r2, #2
    ldrsh r2, [r0, r2]
    cmp r2, #0
    bge 1f
    movs r2, #0
1:
    adds r2, r1, r2
    bx lr
2:
    movs r2, #0
    bx lr

.global Sort_FilterGroup
.thumb_func
Sort_FilterGroup:
    movs r3, #0x7D
    lsls r3, r3, #2
    ldrsh r1, [r0, r3]
    cmp r1, #0
    beq 4f
    subs r1, #1
    movs r2, #1
1:
    cmp r1, #3
    blo 2f
    subs r1, #3
    adds r2, #1
    b 1b
2:
    strh r2, [r0, r3]
    adds r3, #2
    strh r1, [r0, r3]
    movs r0, #1
    bx lr
4:
    movs r0, #0
    bx lr
#endif

.section .rodata
#if defined(B2) || defined(W2)
.balign 2
.global gFilterLetterLabels
gFilterLetterLabels:
    .hword 199
    .set filter_letter, 155
    .rept 26
    .hword filter_letter
    .set filter_letter, filter_letter + 1
    .endr
#endif
.balign 4
.global gPinyinTableBin
gPinyinTableBin:
.incbin "pinyin_table.data"

.balign 2
.global gKanaTables
gKanaTables:
.incbin "hiragana.data"
.incbin "katakana.data"
