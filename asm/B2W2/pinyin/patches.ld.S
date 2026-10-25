SECTIONS
{
    .field_patch_size FieldBase + 0x3E : { *(.field_patch_size) }
    .field_patch_shift FieldBase + 0x44 : { *(.field_patch_shift) }
    .dex_patch_size DexBase + 0x82E : { *(.dex_patch_size) }
    .trainer_patch_count TrainerBase + 0x413E : { *(.trainer_patch_count) }
#if defined(B) || defined(W)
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
