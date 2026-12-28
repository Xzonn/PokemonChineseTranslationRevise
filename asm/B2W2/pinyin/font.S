.syntax unified
.arch armv5te
.thumb

.equ TWL_APP_HEAP_EXTRA, 768 * 1024
.equ FIELD_HEAP_SIZE, 64 * 1024
.equ PC_HEAP_SIZE, 704 * 1024
.equ PC_HEAP_ID, 76
.equ DEX_HEAP_SIZE, 768 * 1024
.equ NAMEIN_HEAP_SIZE, 640 * 1024
.equ GSYNC_HEAP_SIZE, 128 * 1024
.equ WIRELESS_HEAP_SIZE, 128 * 1024
.equ COMM_HEAP_SIZE, 128 * 1024
.equ MULTI_HEAP_SIZE, 128 * 1024
.equ INTRUDE_HEAP_SIZE, 96 * 1024
.equ ERROR_TEXT_CAPACITY, 255

.section .arm9_patch_twl_heap, "a", %progbits
#if defined(B) || defined(W)
    .word 4632 * 1024 + TWL_APP_HEAP_EXTRA
#else
    .word 4650 * 1024 + TWL_APP_HEAP_EXTRA
#endif

.section .arm9_patch_font_setup, "ax", %progbits
    bl Font_Setup

.section .arm9_patch_error_string, "ax", %progbits
    movs r0, #ERROR_TEXT_CAPACITY
    movs r1, #1
#if defined(B) || defined(W)
    blx CreateStringBuffer
#else
    bl CreateStringBuffer
#endif

.section .field_patch_size, "ax", %progbits
    movs r2, #(FIELD_HEAP_SIZE >> 16)

.section .field_patch_shift, "ax", %progbits
    lsls r2, r2, #16

.section .pc_patch_font_create, "ax", %progbits
    movs r2, #0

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

.section .gsync_patch_size, "ax", %progbits
    movs r2, #(GSYNC_HEAP_SIZE >> 14)

.section .wireless_patch_size, "ax", %progbits
    movs r2, #(WIRELESS_HEAP_SIZE >> 14)

.section .field_patch_comm_size, "ax", %progbits
    movs r2, #(COMM_HEAP_SIZE >> 14)

.section .multi_patch_size, "ax", %progbits
    movs r2, #(MULTI_HEAP_SIZE >> 14)

#if defined(B) || defined(W)
.section .field_patch_intrude_reserve, "ax", %progbits
    movs r1, #(INTRUDE_HEAP_SIZE >> 12)

.section .field_patch_intrude_size, "ax", %progbits
    movs r2, #(INTRUDE_HEAP_SIZE >> 12)
#endif

.section .arm9_patch_font_mapping, "ax", %progbits
    movs r0, r5
    movs r1, r7
    bl Font_LoadMapping
    b FontMappingContinue

Font_LookupHook:
    ldr r2, [r0, #0x54]
    cmp r2, #3
    bhs 1f
    ldr r3, =Font_GetGlyphIndex
    bx r3
1:
    push {r4, r5, r6, r7}
    b FontLookup + 2
    .pool

.section .arm9_patch_font_lookup, "ax", %progbits
    b Font_LookupHook

.section .arm9_patch_font_free, "ax", %progbits
    bl Font_FreeMapping

.section .arm9_patch_font_cache, "ax", %progbits
    ldr r0, [r5, #0x64]
    subs r0, #8

.section .wireless_patch_font_create, "ax", %progbits
    movs r0, #0
    nop

.section .gsync_patch_font_create, "ax", %progbits
    movs r0, #0
    nop

.section .wireless_patch_font_setup, "ax", %progbits
    bl Font_SetupWireless

.section .wireless_patch_caster_position, "a", %progbits
    .word 19, 6

.section .gsync_patch_label_left, "a", %progbits
    .word 13

.section .field_patch_feeling_position, "a", %progbits
    .word 13, 12

.section .gsync_patch_font_setup, "ax", %progbits
    bl Font_SetupGsync
