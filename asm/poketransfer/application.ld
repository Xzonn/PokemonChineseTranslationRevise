SECTIONS
{
    . = 0x02250000;
    .application : { KEEP(*(.application)) }
    .text : { *(.text*) }
    .rodata : { *(.rodata*) }
    .data : { *(.data*) }
    . = ALIGN(4);
    __bss_start__ = .;
    .bss (NOLOAD) : { *(.bss*) *(COMMON) }
    __bss_end__ = .;
    /DISCARD/ : { *(.comment) *(.ARM.attributes) *(.ARM.exidx*) }
}
