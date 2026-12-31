@ GTS Pokemon name sorting

.macro species_groups
  .short 0x0000
  .short 0x0025
  .short 0x0076
  .short 0x0090
  .short 0x00CE
  .short 0x010B
  .short 0x013C
  .short 0x0160
  .short 0x0193
  .short 0x01BD
  .short 0x01ED
.endm

.section .gts_patch_species_groups, "a", %progbits
    species_groups

#if defined(Pt)
.section .search_patch_species_groups_first, "a", %progbits
    species_groups

.section .search_patch_species_groups_second, "a", %progbits
    species_groups
#endif
