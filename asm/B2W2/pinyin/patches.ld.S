SECTIONS
{
    .arm9_patch_error_string ErrorStringPatch : { *(.arm9_patch_error_string) }
    .arm9_patch_font_mapping FontMappingPatch : { *(.arm9_patch_font_mapping) }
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
