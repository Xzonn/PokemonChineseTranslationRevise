SECTIONS
{
    .arm9_patch_name_setup SetupNamePatch : { *(.arm9_patch_name_setup) }
    .arm9_patch_name_change SetupNamePatch + 0x256 : { *(.arm9_patch_name_change) }
    .arm9_patch_name_birth SetupNamePatch + 0x488 : { *(.arm9_patch_name_birth) }
    .arm9_patch_name_party (RegisterWord & ~1) + 0xC4 : { *(.arm9_patch_name_party) }
    .arm9_patch_name_box (RegisterWord & ~1) + 0xE4 : { *(.arm9_patch_name_box) }
    .field_patch_egg ScriptEggPatch : { *(.field_patch_egg) }
    .status_patch_name StatusBase + 0x2B04 : { *(.status_patch_name) }
    .hall_patch_name HallBase + 0x15BA : { *(.hall_patch_name) }
    .search_patch_party SearchBase + 0x1180 : { *(.search_patch_party) }
    .evolution_patch_original EvolutionBase + 0x5A : { *(.evolution_patch_original) }
    .arm9_patch_error_string ErrorStringPatch : { *(.arm9_patch_error_string) }
    .arm9_patch_twl_heap TwlAppHeapSize : { *(.arm9_patch_twl_heap) }
    .arm9_patch_font_setup (FontCreate & ~1) + 0x40 : { *(.arm9_patch_font_setup) }
    .arm9_patch_font_mapping FontMappingPatch : { *(.arm9_patch_font_mapping) }
    FontLookup = (FontCreate & ~1) + 0x334;
    .arm9_patch_font_lookup FontLookup : { *(.arm9_patch_font_lookup) }
    .arm9_patch_font_free FontMappingFreePatch : { *(.arm9_patch_font_free) }
    .arm9_patch_font_cache FontCachePatch : { *(.arm9_patch_font_cache) }
    .wireless_patch_size WirelessBase + 0x106E : { *(.wireless_patch_size) }
    .wireless_patch_font_create WirelessBase + 0x654 : { *(.wireless_patch_font_create) }
    .wireless_patch_font_setup WirelessBase + 0x786 : { *(.wireless_patch_font_setup) }
    .multi_patch_size MultiBase + 0x4 : { *(.multi_patch_size) }
    .field_patch_size FieldBase + 0x3E : { *(.field_patch_size) }
    .field_patch_shift FieldBase + 0x44 : { *(.field_patch_shift) }
    .dex_patch_size DexBase + 0x82E : { *(.dex_patch_size) }
    .trainer_patch_count TrainerBase + 0x413E : { *(.trainer_patch_count) }
    .pms_patch_groups PmsBase + 0x32E : { *(.pms_patch_groups) }
    .pms_patch_load PmsBase + 0x1952 : { *(.pms_patch_load) }
    .pms_patch_init PmsBase + 0x195C : { *(.pms_patch_init) }
    .pms_patch_size PmsBase + 0x1978 : { *(.pms_patch_size) }
    .pms_patch_free PmsBase + 0x19AC : { *(.pms_patch_free) }
    .pms_patch_limit PmsBase + 0x1AA2 : { *(.pms_patch_limit) }
    .pms_patch_search PmsBase + 0x1AC4 : { *(.pms_patch_search) }
    .pms_patch_string PmsBase + 0x1C0C : { *(.pms_patch_string) }
    .pms_patch_word PmsBase + 0x1C20 : { *(.pms_patch_word) }
    .pms_patch_keys PmsBase + 0x1C24 : { *(.pms_patch_keys) }
    .pms_patch_up PmsBase + 0x568C : { *(.pms_patch_up) }
    .pms_patch_down PmsBase + 0x56E8 : { *(.pms_patch_down) }
    PmsGetWordToOriginalPos = PmsBase + 0x435;
    PmsFilter = PmsBase + 0x41D;
#if defined(B) || defined(W)
    .arm9_patch_name_section MessageSection - 0x30 : { *(.arm9_patch_name_section) }
    .arm9_patch_name_check SetupNamePatch + 0x23D4 : { *(.arm9_patch_name_check) }
    .arm9_patch_name_reset SetupNamePatch + 0x246C : { *(.arm9_patch_name_reset) }
    .common_patch_egg CommonBase + 0x3132 : { *(.common_patch_egg) }
    .common_patch_egg_gift CommonBase + 0x7272 : { *(.common_patch_egg_gift) }
    .field_patch_trade_name FieldBase + 0x2E620 : { *(.field_patch_trade_name) }
    .evolution_patch_display EvolutionBase + 0x16F0 : { *(.evolution_patch_display) }
    .evolution_patch_shedinja EvolutionBase + 0x180C : { *(.evolution_patch_shedinja) }
    .gauge_patch_name GaugeBase + 0x11BB8 : { *(.gauge_patch_name) }
    .country_patch_deposit CountryBase + 0x3EB4 : { *(.country_patch_deposit) }
    .country_patch_details CountryBase + 0x83CE : { *(.country_patch_details) }
    .namein_patch_prompt NameinBase + 0x2A6C : { *(.namein_patch_prompt) }
    .search_patch_offer SearchBase + 0x565C : { *(.search_patch_offer) }
    .search_patch_received SearchBase + 0x7520 : { *(.search_patch_received) }
    .search_patch_confirm SearchBase + 0x75C8 : { *(.search_patch_confirm) }
    .search_patch_menu SearchBase + 0x8AF4 : { *(.search_patch_menu) }
    .namein_patch_finish NameinBase + 0x2DC : { *(.namein_patch_finish) }
    PmsSearch = PmsBase - 0x28C4 + 1;
    .wireless_patch_caster_position WirelessBase + 0x1560 : { *(.wireless_patch_caster_position) }
    .gsync_patch_label_left GsyncBase + 0x6760 : { *(.gsync_patch_label_left) }
    .field_patch_feeling_position FieldBase + 0x559A4 : { *(.field_patch_feeling_position) }
    .gauge_patch_base GaugeBase + 0x110AE : { *(.gauge_patch_base) }
    .gauge_patch_hp GaugeBase + 0x110E0 : { *(.gauge_patch_hp) }
    .gauge_patch_damage GaugeBase + 0x11192 : { *(.gauge_patch_damage) }
    .field_patch_intrude_reserve FieldBase + 0x22 : { *(.field_patch_intrude_reserve) }
    .field_patch_intrude_size FieldBase + 0x32 : { *(.field_patch_intrude_size) }
    .field_patch_comm_size FieldBase + 0xF96A : { *(.field_patch_comm_size) }
    .gsync_patch_font_create GsyncBase + 0x616 : { *(.gsync_patch_font_create) }
    .gsync_patch_font_setup GsyncBase + 0x76A : { *(.gsync_patch_font_setup) }
    .gsync_patch_size GsyncBase + 0xE96 : { *(.gsync_patch_size) }
    .pc_patch_font_create PcBase + 0x5CA : { *(.pc_patch_font_create) }
    .pc_patch_size PcBase + 0x5640 : { *(.pc_patch_size) }
    .pc_patch_free PcBase + 0x56F8 : { *(.pc_patch_free) }
    .namein_patch_size NameinBase + 0x1A : { *(.namein_patch_size) }
    .namein_patch_init NameinBase + 0x228 : { *(.namein_patch_init) }
    .namein_patch_setup NameinBase + 0x1144 : { *(.namein_patch_setup) }
    .namein_patch_setup_hook NameinBase + 0x114A : { *(.namein_patch_setup_hook) }
    .namein_patch_input NameinBase + 0x24A0 : { *(.namein_patch_input) }
    .namein_patch_action NameinBase + 0x32FE : { *(.namein_patch_action) }
    .namein_patch_dispatch NameinBase + 0x3370 : { *(.namein_patch_dispatch) }
    .namein_patch_mode_first NameinBase + 0x11F8 : { *(.namein_patch_mode_first) }
    .namein_patch_mode_second NameinBase + 0x1312 : { *(.namein_patch_mode_second) }
    .namein_patch_mode NameinBase + 0x1F58 : { *(.namein_patch_mode) }
    .bag_patch_rank BagBase + 0x1E90 : { *(.bag_patch_rank) }
    .search_patch_count_first SearchBase + 0xD3D0 : { *(.search_patch_count_first) }
    .search_patch_count_second SearchBase + 0xD45C : { *(.search_patch_count_second) }
    .country_patch_group CountryBase + 0x578E : { *(.country_patch_group) }
#else
    .arm9_patch_name_section (MessageSection & ~1) - 0x1C : { *(.arm9_patch_name_section) }
    .arm9_patch_name_check SetupNamePatch + 0x2784 : { *(.arm9_patch_name_check) }
    .arm9_patch_name_reset SetupNamePatch + 0x281C : { *(.arm9_patch_name_reset) }
    .common_patch_egg CommonBase + 0x3186 : { *(.common_patch_egg) }
    .common_patch_egg_gift CommonBase + 0x6E82 : { *(.common_patch_egg_gift) }
    .field_patch_trade_name FieldBase + 0x30264 : { *(.field_patch_trade_name) }
    .evolution_patch_display EvolutionBase + 0x16F8 : { *(.evolution_patch_display) }
    .evolution_patch_shedinja EvolutionBase + 0x1814 : { *(.evolution_patch_shedinja) }
    .gauge_patch_name GaugeBase + 0x134B4 : { *(.gauge_patch_name) }
    .country_patch_deposit CountryBase + 0x3E30 : { *(.country_patch_deposit) }
    .country_patch_details CountryBase + 0x8376 : { *(.country_patch_details) }
    .namein_patch_prompt NameinBase + 0x2BF4 : { *(.namein_patch_prompt) }
    .search_patch_offer SearchBase + 0x56C8 : { *(.search_patch_offer) }
    .search_patch_received SearchBase + 0x758C : { *(.search_patch_received) }
    .search_patch_confirm SearchBase + 0x7634 : { *(.search_patch_confirm) }
    .search_patch_menu SearchBase + 0x8BC0 : { *(.search_patch_menu) }
    .pokewood_patch_player PokewoodBase + 0xD64 : { *(.pokewood_patch_player) }
    .pokewood_patch_opponent PokewoodBase + 0xDDA : { *(.pokewood_patch_opponent) }
    .namein_patch_finish NameinBase + 0x342 : { *(.namein_patch_finish) }
    PmsSearch = PmsBase - 0x29E0 + 1;
    .wireless_patch_caster_position WirelessBase + 0x1580 : { *(.wireless_patch_caster_position) }
    .gsync_patch_label_left GsyncBase + 0x6980 : { *(.gsync_patch_label_left) }
    .field_patch_feeling_position FieldBase + 0x554A4 : { *(.field_patch_feeling_position) }
    .pc_patch_filter_cursor_pokemon PcBase + 0x18E7C : { *(.pc_patch_filter_cursor_pokemon) }
    .pc_patch_filter_cursor_ability PcBase + 0x19818 : { *(.pc_patch_filter_cursor_ability) }
    .pc_patch_filter_back_pokemon PcBase + 0x195B6 : { *(.pc_patch_filter_back_pokemon) }
    .pc_patch_filter_back_ability PcBase + 0x19F3A : { *(.pc_patch_filter_back_ability) }
    .pc_patch_filter_count_pokemon PcBase + 0x1AFCE : { *(.pc_patch_filter_count_pokemon) }
    .pc_patch_filter_count_ability PcBase + 0x1B020 : { *(.pc_patch_filter_count_ability) }
    .pc_patch_filter_labels PcBase + 0x1B2DC : { *(.pc_patch_filter_labels) }
    .pc_patch_filter_select_pokemon PcBase + 0x190D6 : { *(.pc_patch_filter_select_pokemon) }
    .pc_patch_filter_select_ability PcBase + 0x19A76 : { *(.pc_patch_filter_select_ability) }
    .gauge_patch_priority GaugeBase + 0x12874 : { *(.gauge_patch_priority) }
    .field_patch_comm_size FieldBase + 0xF33E : { *(.field_patch_comm_size) }
    .gsync_patch_font_create GsyncBase + 0x618 : { *(.gsync_patch_font_create) }
    .gsync_patch_font_setup GsyncBase + 0x76E : { *(.gsync_patch_font_setup) }
    .gsync_patch_size GsyncBase + 0xE9A : { *(.gsync_patch_size) }
    .pc_patch_font_create PcBase + 0x5BE : { *(.pc_patch_font_create) }
    .pc_patch_size PcBase + 0x7234 : { *(.pc_patch_size) }
    .pc_patch_free PcBase + 0x72EC : { *(.pc_patch_free) }
    .namein_patch_size NameinBase + 0x46 : { *(.namein_patch_size) }
    .namein_patch_init NameinBase + 0x288 : { *(.namein_patch_init) }
    .namein_patch_setup NameinBase + 0x1284 : { *(.namein_patch_setup) }
    .namein_patch_setup_hook NameinBase + 0x128A : { *(.namein_patch_setup_hook) }
    .namein_patch_input NameinBase + 0x25E8 : { *(.namein_patch_input) }
    .namein_patch_action NameinBase + 0x378C : { *(.namein_patch_action) }
    .namein_patch_dispatch NameinBase + 0x37FC : { *(.namein_patch_dispatch) }
    .namein_patch_mode_first NameinBase + 0x1338 : { *(.namein_patch_mode_first) }
    .namein_patch_mode_second NameinBase + 0x1452 : { *(.namein_patch_mode_second) }
    .namein_patch_mode NameinBase + 0x20A0 : { *(.namein_patch_mode) }
    .search_patch_count_first SearchBase + 0xD49C : { *(.search_patch_count_first) }
    .search_patch_count_second SearchBase + 0xD528 : { *(.search_patch_count_second) }
    .country_patch_group CountryBase + 0x5706 : { *(.country_patch_group) }
#endif
}
