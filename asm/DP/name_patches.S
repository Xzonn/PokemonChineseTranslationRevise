.syntax unified
.arch armv5te
.thumb

.macro name_call section, target
    .section .\section, "ax", %progbits
    bl \target
.endm

name_call arm9_patch_name_default, Name_CreateDefault
name_call arm9_patch_name_compare_raw, Name_DefaultRaw
name_call arm9_patch_name_compare_string, Name_DefaultRaw
name_call arm9_patch_name_finish, Name_FinishHook
name_call arm9_patch_name_prompt, Name_PromptHook
name_call arm9_patch_name_word, Name_Display
name_call arm9_patch_name_hall, Name_HallHook
name_call menu_patch_name_trade, Name_Display
name_call gts_patch_name_deposit, Name_Display
name_call gts_patch_name_offer, Name_Display
name_call hall_patch_name, Name_Display
name_call trade_patch_names, Name_Trade
name_call intro_patch_name, Name_Intro
name_call config_patch_init, Name_OptionsInit
name_call config_patch_input, Name_OptionsInput
name_call config_patch_save, Name_OptionsSave
name_call config_patch_vblank, Name_OptionsVBlankHook
#if defined(HG) || defined(SS)
name_call config_patch_sprites, Name_OptionsSprites
name_call config_patch_scroll, SetScroll
name_call config_patch_hide, Name_OptionsCursor
name_call config_patch_show, Name_OptionsCursor
name_call config_patch_touch, Name_OptionsCursor
.section .config_patch_height, "ax", %progbits
    movs r0, #21
.section .config_patch_count, "ax", %progbits
    movs r2, #10
.section .config_patch_cursor, "a", %progbits
    .word 192 - 156
#else
name_call config_patch_menu, Name_OptionsMenu
name_call config_patch_row, Name_OptionsRefresh
name_call config_patch_frame, Name_OptionsRefresh
.section .config_patch_last, "ax", %progbits
    cmp r1, #7
#endif
#if defined(Pt)
name_call config_patch_diff, Name_OptionsChanged
#endif

#if defined(HG) || defined(SS)
name_call intro_patch_name_touch, Name_IntroTouch
name_call arm9_patch_name_egg, Name_CreateDefault
name_call arm9_patch_name_gift_egg, Name_CreateDefault

.section .arm9_patch_name_check_trade, "ax", %progbits
    adds r0, r5, #0
    adds r1, r6, #0
    bl Name_CheckTrade
    add sp, #8
    pop {r3-r7, pc}
#else
name_call intro_patch_name_item, Name_IntroItem
name_call field_patch_name_egg, Name_CreateDefault
name_call field_patch_name_gift_egg, Name_CreateDefault
name_call box_patch_name, Name_Display
#endif

@ Register the old display name before changing the species.
.section .arm9_patch_name_evolution, "ax", %progbits
    ldr r0, [r4, #0x28]
    bl Pokemon_Box
    adds r2, r0, #0
    ldr r0, [r4, #0x0c]
    movs r1, #0
    bl RegisterPokemonName
    ldr r0, [r4, #0x28]
    movs r1, #5
    adds r2, r4, #0
    adds r2, #0x62
    bl Pokemon_Set
    ldr r0, [r4, #0x28]
    bl Pokemon_SetAbility
    ldr r0, [r4, #0x28]
    bl Pokemon_CalcStats

.text
.thumb_func
Name_FinishHook:
#if defined(D) || defined(P)
    adds r2, r4, #0
#else
    adds r2, r5, #0
#endif
    b Name_Finish

.thumb_func
Name_PromptHook:
    ldr r2, [r4, #4]
    b Name_DisplayText

.thumb_func
Name_HallHook:
    ldrh r2, [r5]
    b Name_DisplayText

.thumb_func
Name_OptionsVBlankHook:
    adds r0, r4, #0
    b Name_OptionsVBlank
