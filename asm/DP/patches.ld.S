#define PATCH(section, address) .section address : { *(.section) }

SECTIONS
{
    .names __names_start__ : {
        *name_patches.o(.text*)
        *pokemon_name.o(.text* .rodata* .data* .bss*)
        *name_intro.o(.text* .rodata* .data* .bss*)
        *name_options.o(.text* .rodata* .data* .bss*)
        . = ALIGN(4);
    }
    PATCH(arm9_patch_name_default, NameDefault)
    PATCH(arm9_patch_name_compare_raw, NameCompareRaw)
    PATCH(arm9_patch_name_compare_string, NameCompareString)
    PATCH(arm9_patch_name_finish, NameFinish)
    PATCH(arm9_patch_name_prompt, NamePrompt)
    PATCH(arm9_patch_name_word, NameWord)
    PATCH(arm9_patch_name_hall, NameHall)
    PATCH(arm9_patch_name_evolution, NameEvolution)
    PATCH(menu_patch_name_trade, NameTradeScreen)
    /* These Overlays can use the same addresses as Pal Park. */
    .gts_patch_name_deposit NameGtsDeposit (INFO) : { *(.gts_patch_name_deposit) }
    PATCH(gts_patch_name_offer, NameGtsOffer)
    .hall_patch_name NameHallEntry (INFO) : { *(.hall_patch_name) }
    PATCH(trade_patch_names, NameTrade)
    PATCH(intro_patch_name, NameIntro)
    PATCH(config_patch_init, NameOptionsInit)
    PATCH(config_patch_input, NameOptionsInput)
    PATCH(config_patch_save, NameOptionsSave)
    PATCH(config_patch_vblank, NameOptionsVBlank)
#if defined(HG) || defined(SS)
    PATCH(config_patch_sprites, NameOptionsSprites)
    PATCH(config_patch_scroll, NameOptionsScroll)
    PATCH(config_patch_hide, NameOptionsHide)
    PATCH(config_patch_show, NameOptionsShow)
    PATCH(config_patch_touch, NameOptionsTouch)
    PATCH(config_patch_height, NameOptionsHeight)
    PATCH(config_patch_count, NameOptionsCount)
    PATCH(config_patch_cursor, NameOptionsCursor)
#else
    PATCH(config_patch_menu, NameOptionsMenu)
    PATCH(config_patch_row, NameOptionsRow)
    /* The Diamond and Pearl intro Overlay also uses this address. */
    .config_patch_frame NameOptionsFrame (INFO) : { *(.config_patch_frame) }
    PATCH(config_patch_last, NameOptionsLast)
#endif
#if defined(Pt)
    PATCH(config_patch_diff, NameOptionsDiff)
#endif
#if defined(HG) || defined(SS)
    PATCH(intro_patch_name_touch, NameIntroTouch)
    PATCH(arm9_patch_name_egg, NameEgg)
    PATCH(arm9_patch_name_gift_egg, NameGiftEgg)
    PATCH(arm9_patch_name_check_trade, NameCheckTrade)
#else
    PATCH(intro_patch_name_item, NameIntroItem)
    PATCH(field_patch_name_egg, NameEgg)
    PATCH(field_patch_name_gift_egg, NameGiftEgg)
    PATCH(box_patch_name, NameBox)
#endif

    .arm9_patch_font_load FontLoad : { *(.arm9_patch_font_load) }
    .arm9_patch_font_preload FontPreload : { *(.arm9_patch_font_preload) }
#if defined(D) || defined(P)
    .arm9_patch_font_width FontWidth : { *(.arm9_patch_font_width) }
    .arm9_patch_font_width_callback FontWidthCallback : { *(.arm9_patch_font_width_callback) }
    .arm9_patch_pal_park_convert PalParkConvert : { *(.text.ConvertRSStringToDPStringInternational) }
    .arm9_patch_pal_park_quotes PalParkQuotes : { *(.rodata.conversion_table_quote) }
    .arm9_patch_pal_park_table PalParkTable : { *(.pal_park_table) }
#else
    .arm9_patch_font_default_glyph FontDefaultGlyph : { *(.arm9_patch_font_default_glyph) }
    .pal_park_patch_convert PalParkConvert : { *(.text.ConvertRSStringToDPStringInternational) }
    .pal_park_patch_quotes PalParkQuotes : { *(.rodata.conversion_table_quote) }
    .pal_park_patch_table PalParkTable : { *(.pal_park_table) }
#endif
    .pal_park_patch_language PalParkLanguage : { *(.pal_park_patch_language) }
    .pal_park_patch_chinese PalParkChinese : { *(.pal_park_patch_chinese) }
    .status_patch_icons StatusIcons : { *(.status_patch_icons) }
    /* Platinum's menu and Pal Park Overlays share the same RAM. */
    .menu_patch_cancel MenuCancel (INFO) : { *(.menu_patch_cancel) }

#if defined(HG) || defined(SS)
    .field_patch_ap FieldAp : { *(.field_patch_ap) }
    .ap_patch_first ApFirst : { *(.ap_patch_first) }
    .ap_patch_second ApSecond : { *(.ap_patch_second) }
    .ap_patch_value ApValue : { *(.ap_patch_value) }
    .pokewalker_patch_fill_value PokeWalkerFillValue : { *(.pokewalker_patch_fill_value) }
    .pokewalker_patch_fill PokeWalkerFill : { *(.pokewalker_patch_fill) }
    .pokewalker_patch_clear PokeWalkerClear : { *(.pokewalker_patch_clear) }
    .pokewalker_patch_data PokeWalkerData : {
        *(.pokewalker_data_start)
        *(.pokewalker_clear_hook)
        *(.pokewalker_data_end)
    }
#else
    .gts_patch_species_groups GtsSpeciesGroups : { *(.gts_patch_species_groups) }
#if defined(Pt)
    .search_patch_species_groups_first SearchSpeciesGroupsFirst : { *(.search_patch_species_groups_first) }
    .search_patch_species_groups_second SearchSpeciesGroupsSecond : { *(.search_patch_species_groups_second) }
#endif
#endif
}
