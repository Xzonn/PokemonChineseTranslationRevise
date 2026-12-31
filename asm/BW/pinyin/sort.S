.syntax unified
.arch armv5te
.thumb

.global Sort_ItemRank
.thumb_func
Sort_ItemRank:
    lsls r0, r0, #1
    ldr r1, =ItemRanks
    ldrh r0, [r1, r0]
    bx lr
.pool

.section .rodata
.balign 2
ItemRanks:
.incbin "items.data"
