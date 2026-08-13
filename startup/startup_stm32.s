/* startup_stm32.s — Cortex-M3 startup for ARM MPS2-AN385 under QEMU */

    .syntax unified
    .cpu cortex-m3
    .thumb

/* Stack top symbol from linker script */
    .word _stack_top

/* -------------------------------------------------------
   Vector Table
   ------------------------------------------------------- */
    .section .isr_vector, "a", %progbits
    .type  g_pfnVectors, %object

g_pfnVectors:
    .word  _stack_top           /* 0  Initial Stack Pointer   */
    .word  Reset_Handler        /* 1  Reset                   */
    .word  NMI_Handler          /* 2  NMI                     */
    .word  HardFault_Handler    /* 3  Hard Fault              */
    .word  MemManage_Handler    /* 4  MPU Fault               */
    .word  BusFault_Handler     /* 5  Bus Fault               */
    .word  UsageFault_Handler   /* 6  Usage Fault             */
    .word  0                    /* 7  Reserved                */
    .word  0                    /* 8  Reserved                */
    .word  0                    /* 9  Reserved                */
    .word  0                    /* 10 Reserved                */
    .word  vPortSVCHandler      /* 11 SVCall  (FreeRTOS)      */
    .word  DebugMon_Handler     /* 12 Debug Monitor           */
    .word  0                    /* 13 Reserved                */
    .word  xPortPendSVHandler   /* 14 PendSV  (FreeRTOS)      */
    .word  xPortSysTickHandler  /* 15 SysTick (FreeRTOS)      */
    /* External interrupts — add more if needed */
    .word  Default_Handler      /* 16 */
    .word  Default_Handler      /* 17 */
    .word  Default_Handler      /* 18 */
    .word  Default_Handler      /* 19 */
    .word  Default_Handler      /* 20 */

/* -------------------------------------------------------
   Reset Handler — copies .data, zeroes .bss, calls main
   ------------------------------------------------------- */
    .section .text.Reset_Handler
    .weak  Reset_Handler
    .type  Reset_Handler, %function

Reset_Handler:
    /* Copy .data section from FLASH to RAM */
    ldr   r0, =_sdata
    ldr   r1, =_edata
    ldr   r2, =_sidata
    movs  r3, #0
    b     LoopCopyDataInit

CopyDataInit:
    ldr   r4, [r2, r3]
    str   r4, [r0, r3]
    adds  r3, r3, #4

LoopCopyDataInit:
    adds  r4, r0, r3
    cmp   r4, r1
    bcc   CopyDataInit

    /* Zero .bss section */
    ldr   r2, =_sbss
    ldr   r4, =_ebss
    movs  r3, #0
    b     LoopFillZerobss

FillZerobss:
    str   r3, [r2]
    adds  r2, r2, #4

LoopFillZerobss:
    cmp   r2, r4
    bcc   FillZerobss

    /* Call main */
    bl    main
    bx    lr

/* -------------------------------------------------------
   Default / Weak Handlers
   ------------------------------------------------------- */
    .weak  NMI_Handler
    .thumb_set NMI_Handler, Default_Handler

    .weak  HardFault_Handler
    .thumb_set HardFault_Handler, Default_Handler

    .weak  MemManage_Handler
    .thumb_set MemManage_Handler, Default_Handler

    .weak  BusFault_Handler
    .thumb_set BusFault_Handler, Default_Handler

    .weak  UsageFault_Handler
    .thumb_set UsageFault_Handler, Default_Handler

    .weak  DebugMon_Handler
    .thumb_set DebugMon_Handler, Default_Handler

    .section .text.Default_Handler, "ax", %progbits
Default_Handler:
    b  Default_Handler          /* Infinite loop on unhandled interrupt */
