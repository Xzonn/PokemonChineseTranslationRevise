.syntax unified
.arch armv5te
.thumb

@ Remove language restrictions
@ https://bbs.oldmantvg.net/thread-31283.htm

.section .pal_park_patch_language, "ax", %progbits
    nop

.section .pal_park_table, "a", %progbits
.global conversion_table
conversion_table:
    .short 0x0001, 0x01DE
