/* 
 * Linker script for ARM MPS2-AN385 (Cortex-M3) under QEMU
 */

MEMORY
{
    FLASH (rx) : ORIGIN = 0x00000000, LENGTH = 4M
    RAM  (rwx) : ORIGIN = 0x20000000, LENGTH = 4M
}

/* Entry point */
ENTRY(Reset_Handler)

/* FreeRTOS handler aliases */
vPortSVCHandler = SVC_Handler;
xPortPendSVHandler = PendSV_Handler;
xPortSysTickHandler = SysTick_Handler;

SECTIONS
{
    .text :
    {
        . = ALIGN(4);
        KEEP(*(.isr_vector))
        *(.text)
        *(.text*)
        *(.rodata)
        *(.rodata*)
        *(.glue_7)
        *(.glue_7t)
        . = ALIGN(4);
        _etext = .;
    } > FLASH

    /* Used by startup to initialize data */
    _sidata = LOADADDR(.data);

    .data : 
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    .bss :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    . = ALIGN(4);
    _end = . ;
    __end__ = . ;

    /* Stack top at end of RAM */
    _stack_top = ORIGIN(RAM) + LENGTH(RAM);
}
