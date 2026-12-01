
ENTRY(reset_handler)

MEMORY
{
    SDRAM (rwx) : ORIGIN = 0xD0000000, LENGTH = 8M
}

/* ELF program headers */
PHDRS
{
    code PT_LOAD FLAGS(5); /* R + X */
    data PT_LOAD FLAGS(6); /* R + W */
}

__stack_size = 4K;

__estack = ORIGIN(SDRAM) + LENGTH(SDRAM);
__stack_limit = __estack - __stack_size;

SECTIONS
{
    .isr_vector :
    {
        . = ALIGN(512);
        __image_start = .;

        KEEP(*(.isr_vector))
    } > SDRAM :code

    .text :
    {
        . = ALIGN(4);
        *(.text*)
        . = ALIGN(4);
    } > SDRAM :code

    .rodata :
    {
        . = ALIGN(4);
        *(.rodata*)
        . = ALIGN(4);
    } > SDRAM :code

    .data :
    {
        . = ALIGN(4);

        __sdata = .;
        *(.data*)
        . = ALIGN(4);
        __edata = .;

        __image_end = .;
    } > SDRAM :data

    __sidata = LOADADDR(.data);

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        __sbss = .;

        *(.bss*)
        *(COMMON)

        . = ALIGN(4);
        __ebss = .;
    } > SDRAM :data

    ASSERT(vector_table == ORIGIN(SDRAM),
        "ERROR: Vector table must start at SDRAM base!")

    ASSERT((vector_table % 512) == 0,
        "ERROR: Vector table is not aligned!")

    ASSERT(__ebss <= __stack_limit,
        "ERROR: Payload SDRAM data overlaps reserved stack!")

    ASSERT((__sidata % 4) == 0,
        "ERROR: .data LMA is not word-aligned!")

    ASSERT((__sdata % 4) == 0,
        "ERROR: .data VMA is not word-aligned!")

    ASSERT(((__edata - __sdata) % 4) == 0,
        "ERROR: .data size is not word-aligned!")

    ASSERT((__sbss % 4) == 0,
        "ERROR: .bss start is not word-aligned!")

    ASSERT(((__ebss - __sbss) % 4) == 0,
        "ERROR: .bss size is not word-aligned!")

    ASSERT(LOADADDR(.data) == ADDR(.data),
        "ERROR: Stage 2 requires .data LMA == VMA!")
}
