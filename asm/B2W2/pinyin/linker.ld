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
    /DISCARD/ : { *(.comment*) *(.ARM.attributes*) *(.ARM.exidx*) *(.ARM.extab*) }
}
