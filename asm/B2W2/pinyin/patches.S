.syntax unified
.arch armv5te
.thumb

.section .arm9_patch_name_section, "ax", %progbits
#if defined(B) || defined(W)
    .arm
    mov r0, r4
    bl Name_Section
    .thumb
#else
    adds r0, r4, #0
    bl Name_Section
#endif

.section .arm9_patch_name_setup, "ax", %progbits
    bl Name_DefaultRaw
.section .arm9_patch_name_change, "ax", %progbits
    bl Name_DefaultRaw
.section .arm9_patch_name_birth, "ax", %progbits
    bl Name_DefaultRaw
.section .arm9_patch_name_check, "ax", %progbits
    bl Name_DefaultRaw
.section .arm9_patch_name_reset, "ax", %progbits
    bl Name_DefaultRaw
.section .arm9_patch_name_party, "ax", %progbits
    bl Name_Display
.section .arm9_patch_name_box, "ax", %progbits
    bl Name_Display
.section .common_patch_egg, "ax", %progbits
    bl Name_CreateDefault
.section .common_patch_egg_gift, "ax", %progbits
    bl Name_CreateDefault
.section .field_patch_egg, "ax", %progbits
    bl Name_CreateDefault
.section .evolution_patch_shedinja, "ax", %progbits
    bl Name_CreateDefault
.section .evolution_patch_original, "ax", %progbits
    bl Name_BeforeEvolution
.section .evolution_patch_display, "ax", %progbits
    bl Name_Evolution
.section .status_patch_name, "ax", %progbits
    bl Name_Display
.section .gauge_patch_name, "ax", %progbits
    bl Name_Display
.section .country_patch_deposit, "ax", %progbits
    bl Name_Display
.section .country_patch_details, "ax", %progbits
    bl Name_Display
.section .hall_patch_name, "ax", %progbits
    adds r3, r7, #0
    bl Name_Hall
.section .field_patch_trade_name, "ax", %progbits
    adds r2, r4, #0
    bl Name_Trade
    b . + 26
.section .namein_patch_prompt, "ax", %progbits
    bl Name_BoxPrompt
.section .namein_patch_finish, "ax", %progbits
    adds r0, r5, #0
    bl Name_Close
.section .search_patch_party, "ax", %progbits
    bl Name_TradeScene
.section .search_patch_offer, "ax", %progbits
    bl Name_TradeScene
.section .search_patch_received, "ax", %progbits
    bl Name_TradeScene
.section .search_patch_confirm, "ax", %progbits
    bl Name_TradeScene
.section .search_patch_menu, "ax", %progbits
    bl Name_TradeMenu

#if defined(B) || defined(W)
.section .gauge_patch_base, "ax", %progbits
    bl Gauge_BasePriorityHook

.section .gauge_patch_hp, "ax", %progbits
    bl Gauge_HpPriorityHook

.section .gauge_patch_damage, "ax", %progbits
    bl Gauge_DamagePriorityHook
#else
.section .pokewood_patch_player, "ax", %progbits
    bl Name_Display
.section .pokewood_patch_opponent, "ax", %progbits
    bl Name_Display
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
