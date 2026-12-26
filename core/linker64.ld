ENTRY(_start64)

SECTIONS
{
    /* The multiboot bootstrap copies the flattened kernel here. */
    . = 0x00200000;

    .text ALIGN(4K) :
    {
        KEEP(*(.text.entry))
        *(.text*)
    }

    .rodata ALIGN(4K) :
    {
        *(.rodata*)
    }

    .data ALIGN(4K) :
    {
        *(.data*)
    }

    __bss_start = .;
    .bss ALIGN(4K) :
    {
        *(COMMON)
        *(.bss*)
    }
    __bss_end = .;

    /DISCARD/ :
    {
        *(.comment)
        *(.eh_frame*)
        *(.note*)
    }
}
