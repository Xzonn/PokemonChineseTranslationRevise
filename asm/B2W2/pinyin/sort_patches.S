.syntax unified
.arch armv5te
.thumb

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
