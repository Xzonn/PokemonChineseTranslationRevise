SECTIONS
{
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
