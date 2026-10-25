.syntax unified
.arch armv5te
.thumb

.equ FIELD_HEAP_SIZE, 64 * 1024
.equ PC_HEAP_SIZE, 704 * 1024
.equ PC_HEAP_ID, 76
.equ DEX_HEAP_SIZE, 768 * 1024
.equ NAMEIN_HEAP_SIZE, 640 * 1024

.section .field_patch_size, "ax", %progbits
    movs r2, #(FIELD_HEAP_SIZE >> 16)

.section .field_patch_shift, "ax", %progbits
    lsls r2, r2, #16

.section .pc_patch_size, "ax", %progbits
    movs r2, #(PC_HEAP_SIZE >> 16)
    lsls r2, r2, #16
    movs r1, #PC_HEAP_ID

.section .pc_patch_free, "ax", %progbits
    movs r1, #PC_HEAP_ID

.section .dex_patch_size, "ax", %progbits
    movs r2, #(DEX_HEAP_SIZE >> 16)

.section .namein_patch_size, "ax", %progbits
    movs r2, #(NAMEIN_HEAP_SIZE >> 16)
