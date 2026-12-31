.syntax unified
.arch armv5te
.thumb

.section .arm9_patch_font_load, "a", %progbits
    .word DecompressGlyphTiles_LazyFromNarc + 1

.section .arm9_patch_font_preload, "ax", %progbits
    nop

#if defined(D) || defined(P)
.section .arm9_patch_font_width, "ax", %progbits
.global GetGlyphWidth_VariableWidth
.thumb_func
GetGlyphWidth_VariableWidth:
    ldr r2, [r0, #0x64]
    cmp r1, r2
    bhs .Ldefault_width
    ldr r0, [r0, #0x74]
    ldrb r0, [r0, r1]
    bx lr

.Ldefault_width:
    ldr r1, [r0, #0x74]
    ldr r0, =0x1FA
    ldrb r0, [r1, r0]
    bx lr
    .ltorg

.section .arm9_patch_font_width_callback, "a", %progbits
    .word GetGlyphWidth_VariableWidth
#else
.section .arm9_patch_font_default_glyph, "a", %progbits
    .word 0x1FA
#endif
