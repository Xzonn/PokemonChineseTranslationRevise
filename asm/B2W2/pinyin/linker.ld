OUTPUT_FORMAT("elf32-littlearm")
OUTPUT_ARCH(arm)
SECTIONS
{
    .text : { *(.text*) }
    . = ALIGN(4);
    .rodata : { *(.rodata*) . = ALIGN(4); }
    . = ALIGN(4);
    .data : { *(.data*) }
    . = ALIGN(4);
    __ram_size__ = . - ADDR(.text);
    .bss : { *(.bss*) *(COMMON) }
    . = ALIGN(4);
    __size__ = . - ADDR(.text);
    __bss_size__ = . - ADDR(.bss);
    .ap_hook AP_HOOK_ADDRESS : { *(.ap_hook) }
    .ap_code AP_CODE_ADDRESS : { *(.ap_code) }
    /DISCARD/ : { *(.comment*) *(.ARM.attributes*) *(.ARM.exidx*) *(.ARM.extab*) }
}
