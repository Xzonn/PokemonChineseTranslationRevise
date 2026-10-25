.syntax unified
.arch armv5te
.thumb

.section .bag_patch_rank, "ax", %progbits
    ldr r0, [sp, #20]
    ldrh r0, [r5, r0]
    bl Sort_ItemRank
