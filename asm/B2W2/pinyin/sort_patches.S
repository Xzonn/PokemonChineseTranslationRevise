.syntax unified
.arch armv5te
.thumb

.section .search_patch_count_first, "ax", %progbits
    cmp r4, #27

.section .search_patch_count_second, "ax", %progbits
    cmp r4, #27

.section .country_patch_group, "ax", %progbits
    nop

.section .trainer_patch_count, "ax", %progbits
    cmp r4, #77
