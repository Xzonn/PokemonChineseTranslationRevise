OUTPUT_FORMAT("elf32-littlearm")
OUTPUT_ARCH(arm)
SECTIONS
{
    .text MODULE_ADDRESS : { *(.text*) }
    . = ALIGN(4);
    .rodata : { *(.rodata*) . = ALIGN(4); }
    .data : { *(.data*) }
    . = ALIGN(4);
    .bss : { *(.bss*) *(COMMON) }
    . = ALIGN(4);
    __size__ = . - ADDR(.text);
    /DISCARD/ : { *(.comment*) *(.ARM.attributes*) *(.ARM.exidx*) *(.ARM.extab*) }
}
