.syntax unified
.arch armv5te
.thumb

@ https://github.com/enler/HGSS_PokeWalkerChineseLocalization/blob/master/Patch/HG.asm

.section .pokewalker_patch_fill_value, "ax", %progbits
    movs r0, #0

.section .pokewalker_patch_fill, "ax", %progbits
    blx MI_CpuFill32

.section .pokewalker_patch_clear, "ax", %progbits
    bl HookClearPokeWalkerPlayerData
    nop
    nop
    nop
    nop
    nop

.section .pokewalker_clear_hook, "ax", %progbits
.global HookClearPokeWalkerPlayerData
.thumb_func
HookClearPokeWalkerPlayerData:
    push {r4-r5, lr}
    adds r4, r0, #0
    ldr r1, =0x12C
    ldr r5, [r4, r1]
    bl ClearPokeWalkerPlayerData
    ldr r0, =0x12C
    str r5, [r4, r0]
    pop {r4-r5, pc}
    .ltorg
