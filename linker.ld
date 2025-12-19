/* Entry point */
ENTRY(_start)

MEMORY
{
    FLASH (rx) : ORIGIN = 0x00000000, LENGTH = 32K
    RAM   (rwx): ORIGIN = 0x20000000, LENGTH = 10K
}

_estack = ORIGIN(RAM) + LENGTH(RAM);

SECTIONS
{
    .text : ALIGN(4) {
        *(.text)
        *(.rodata)
        _etext = .;
    } > FLASH

    .data : ALIGN(4) {
        _sdata = .;
        *(.data)
        _edata = .;
    } > RAM AT> FLASH

    _sidata = LOADADDR(.data);
    _data_size = _edata - _sdata;

    __global_pointer$ = _sdata + 0x800;

    .bss (NOLOAD) : ALIGN(4) {
        _sbss = .;
        *(.bss)
        *(.sbss)
        *(COMMON)
        _ebss = .;
    } > RAM

    _bss_size = _ebss - _sbss;
}
