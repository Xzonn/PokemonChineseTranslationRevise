.syntax unified
.arch armv5te
.thumb

#if defined(B) || defined(W)
.section .gauge_patch_base, "ax", %progbits
    bl Gauge_BasePriorityHook

.section .gauge_patch_hp, "ax", %progbits
    bl Gauge_HpPriorityHook

.section .gauge_patch_damage, "ax", %progbits
    bl Gauge_DamagePriorityHook
#else
.section .gauge_patch_priority, "ax", %progbits
    bl Gauge_PriorityHook
    nop
    nop
#endif

.section .namein_patch_init, "ax", %progbits
    bl Pinyin_Init
    add sp, #32
    pop {r3, r4, r5, r6, r7, pc}

.section .namein_patch_setup, "ax", %progbits
    bl Pinyin_WordMap

.section .namein_patch_setup_hook, "ax", %progbits
    bl Pinyin_SetupHook

.section .namein_patch_input, "ax", %progbits
    bl Pinyin_InputHook

.section .namein_patch_action, "ax", %progbits
    bl Pinyin_GetAction

.section .namein_patch_dispatch, "ax", %progbits
    bl Pinyin_DispatchHook

.section .namein_patch_mode_first, "ax", %progbits
    cmp r0, #6

.section .namein_patch_mode_second, "ax", %progbits
    cmp r0, #6

.section .namein_patch_mode, "ax", %progbits
    .balign 4
    ldr r3, 1f
    bx r3
1:
    .word Pinyin_ModeHook
