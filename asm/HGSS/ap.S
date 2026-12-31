.syntax unified
.arch armv5te
.thumb

.section .field_patch_ap, "ax", %progbits
    b FieldApContinue

.section .ap_patch_first, "ax", %progbits
.arm
    b ApFirstContinue

.section .ap_patch_second, "ax", %progbits
    b ApSecondContinue

.section .ap_patch_value, "a", %progbits
    .byte 0x7B
