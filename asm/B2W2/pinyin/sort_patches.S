.syntax unified
.arch armv5te
.thumb

.equ PMS_KEYS, 27
.equ PMS_MAX_HITS, 200
.equ PMS_WORDS, 0xC4
.equ PMS_MATCHES, 0x504

.section .pms_patch_groups, "ax", %progbits
    cmp r6, #PMS_KEYS

.section .pms_patch_load, "ax", %progbits
    cmp r4, #PMS_KEYS

.section .pms_patch_init, "ax", %progbits
    movs r1, #PMS_KEYS

.section .pms_patch_size, "a", %progbits
    .word PMS_MATCHES + 8 * PMS_MAX_HITS

.section .pms_patch_free, "ax", %progbits
    cmp r4, #PMS_KEYS

.section .pms_patch_limit, "ax", %progbits
    cmp r0, #PMS_KEYS

@ Keep word IDs in the old search buffer and the larger match list after the work area.
.section .pms_patch_search, "ax", %progbits
    movs r1, r0
    ldr r6, =PMS_MATCHES
    adds r6, r5, r6
    str r6, [sp]
    movs r0, #PMS_MAX_HITS
    str r0, [sp, #4]
    movs r0, #0xC0
    ldr r0, [r5, r0]
    movs r2, #0
    ldr r3, =0x4EC
    ldr r3, [r5, r3]
    bl PmsSearch
    add r7, sp, #0x10
    movs r4, r0
    beq 2f
1:
    ldr r0, [r5, #4]
    ldr r1, [sp, #8]
    ldr r2, [r6, #4]
    bl PmsGetWordToOriginalPos
    strh r0, [r7]
    adds r7, #2
    adds r6, #8
    subs r4, #1
    bne 1b
2:
    movs r2, #0
    mvns r2, r2
    strh r2, [r7]
    ldr r0, [r5, #4]
    add r1, sp, #0x10
    movs r2, #PMS_WORDS
    adds r2, r5, r2
    bl PmsFilter
    ldr r1, =0x501
    strb r0, [r5, r1]
    cmp r0, #0
    beq 3f
    movs r0, #1
3:
    add sp, #0x1BC
    pop {r4-r7, pc}
    .ltorg

.section .pms_patch_string, "a", %progbits
    .word PMS_WORDS

.section .pms_patch_word, "a", %progbits
    .word PMS_WORDS

.section .pms_patch_keys, "ax", %progbits
    movs r0, #PMS_KEYS

@ Return from Select, Delete or Exit to the previous column if it leads to that button.
.macro pms_return edge, direction, select, erase, exit
    movs r1, r4
    adds r1, #0x4C
    ldrh r2, [r1]
    ldrh r0, [r1, #2]
    cmp r0, #PMS_KEYS
    bhs 1f
    movs r3, #10
    muls r0, r3
    ldr r3, =PmsBase + 0xA1F8
    adds r0, r3, r0
    ldrb r0, [r0, #\edge]
    movs r4, #10
    muls r4, r0
    adds r3, r3, r4
    ldrb r3, [r3, #\direction]
    cmp r3, r2
    beq 2f
1:
    movs r0, #\select
    cmp r2, #0xFC
    beq 2f
    movs r0, #\erase
    cmp r2, #0xFD
    beq 2f
    movs r0, #\exit
2:
    strh r0, [r1]
    movs r0, #1
    pop {r4, pc}
    .ltorg
.endm

.section .pms_patch_up, "ax", %progbits
    beq . + 0x56
    pms_return 9, 5, 20, 23, 25

.section .pms_patch_down, "ax", %progbits
    pms_return 8, 4, 2, 5, 8

.section .search_patch_count_first, "ax", %progbits
    cmp r4, #26

.section .search_patch_count_second, "ax", %progbits
    cmp r4, #26

.section .country_patch_group, "ax", %progbits
    nop

.section .trainer_patch_count, "ax", %progbits
    cmp r4, #77

#if defined(B2) || defined(W2)
.section .pc_patch_filter_cursor_pokemon, "ax", %progbits
    bl Sort_FilterCursor

.section .pc_patch_filter_cursor_ability, "ax", %progbits
    bl Sort_FilterCursor

.section .pc_patch_filter_back_pokemon, "ax", %progbits
    movs r0, #3

.section .pc_patch_filter_back_ability, "ax", %progbits
    movs r0, #15

.section .pc_patch_filter_count_pokemon, "ax", %progbits
    movs r0, #27

.section .pc_patch_filter_count_ability, "ax", %progbits
    movs r0, #27

.section .pc_patch_filter_labels, "a", %progbits
    .word gFilterLetterLabels

.section .pc_patch_filter_select_pokemon, "ax", %progbits
    movs r0, r4
    bl Sort_FilterGroup
    cmp r0, #0
    beq 1f
    movs r0, #9
    pop {r3, r4, r5, pc}
1:
    movs r0, #0
    pop {r3, r4, r5, pc}

.section .pc_patch_filter_select_ability, "ax", %progbits
    movs r0, r4
    bl Sort_FilterGroup
    cmp r0, #0
    beq 1f
    movs r0, #21
    pop {r3, r4, r5, pc}
1:
    movs r0, #0
    pop {r3, r4, r5, pc}
#endif
