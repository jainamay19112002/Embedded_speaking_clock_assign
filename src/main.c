#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "queue.h"

#include "time_msg.h"

/* 
 * This is our "Grand Central Station" for communication.
 * We use a binary semaphore to wake up the NTP task when a button (key) is pressed,
 * and a queue to pass the actual time data over to the Speech task.
 * Think of the semaphore as a "wake up!" shout and the queue as a "here's the data" handoff.
 */
SemaphoreHandle_t time_request_sem;   /* Key task  → NTP task  */
QueueHandle_t     time_queue;         /* NTP task  → Speech task */

/* 
 * We've got four main workers (tasks) running in parallel:
 * 1. Key Task: Watches for user input.
 * 2. NTP Task: Talks to the internet to get the time.
 * 3. Speech Task: Translates time into speech tokens.
 * 4. Eth Task: Handles the heavy lifting of moving network packets.
 */
extern void key_task(void *pvParameters);
extern void ntp_task(void *pvParameters);
extern void speech_task(void *pvParameters);
extern void eth_task(void *pvParameters);

/* 
 * Hardware registers for the UART0 on the MPS2-AN385 board.
 * We're talking directly to the hardware here, so we use 'volatile' 
 * to make sure the compiler doesn't try to get clever and "optimize" 
 * away our register writes.
 */
#define UART0_BASE      0x40004000UL
#define UART0_DATA      (*(volatile unsigned int *)(UART0_BASE + 0x00))
#define UART0_STATE     (*(volatile unsigned int *)(UART0_BASE + 0x04))
#define UART0_CTRL      (*(volatile unsigned int *)(UART0_BASE + 0x08))
#define UART0_BAUDDIV   (*(volatile unsigned int *)(UART0_BASE + 0x10))

#define UART_TX_FULL    (1u << 0)
#define UART_TX_EN      (1u << 0)
#define UART_RX_EN      (1u << 1)

/*
 * Standard UART setup. We're running at 115200 baud which is pretty standard.
 * The baud divider calculation depends on our 25MHz system clock.
 */
static void uart_init(void)
{
    UART0_BAUDDIV = 217;
    UART0_CTRL    = UART_TX_EN | UART_RX_EN;
}

/* 
 * This is a low-level helper. If the hardware buffer is full, we just 
 * spin our wheels (busy-wait) until there's room to drop the next character.
 */
void uart_putc(char c)
{
    while (UART0_STATE & UART_TX_FULL);
    UART0_DATA = (unsigned int)c;
}

/* 
 * We're "retargeting" printf here. By defining __io_putchar, 
 * every time we call printf() in our code, it eventually ends up 
 * calling our uart_putc() function to send data out the serial port.
 */
int __io_putchar(int ch)
{
    uart_putc((char)ch);
    return ch;
}

#define UART_RX_FULL (1u << 1)

/* 
 * Same thing for input. We wait for a character to arrive in the UART's 
 * receive buffer and then return it.
 */
int __io_getchar(void)
{
    while (!(UART0_STATE & UART_RX_FULL));
    return (int)(UART0_DATA & 0xFF);
}

/* 
 * Getting the basic hardware ready before we start the OS.
 */
static void system_init(void)
{
    uart_init();
    printf("\r\n=== Speaking Clock starting ===\r\n");
    printf("Press 't' to announce the current IST time\r\n");
}

extern void network_init(void);

/* 
 * FreeRTOS Safety Nets: 
 * These functions get called if something goes horribly wrong, 
 * like running out of memory or a task scribbling over its stack.
 * In a real product, you'd want a watchdog reset here, but for 
 * development, printing a FATAL error and halting is best.
 */
void vApplicationMallocFailedHook(void)
{
    printf("FATAL: malloc failed\r\n");
    taskDISABLE_INTERRUPTS();
    for(;;);
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    printf("FATAL: stack overflow in task %s\r\n", pcTaskName);
    taskDISABLE_INTERRUPTS();
    for(;;);
}

void vApplicationIdleHook(void) { }

/* 
 * The main entry point. We set up the hardware, create our 
 * communication objects, spawn our tasks, and then hand over 
 * control to the FreeRTOS scheduler.
 */
int main(void)
{
    system_init();
    network_init();

    /* 
     * Initialize our IPC (Inter-Process Communication) primitives.
     * Binary semaphore is perfect for "trigger" events.
     * The queue holds up to 4 time messages in case the speech 
     * task is busy talking.
     */
    time_request_sem = xSemaphoreCreateBinary();
    configASSERT(time_request_sem != NULL);

    time_queue = xQueueCreate(4, sizeof(time_msg));
    configASSERT(time_queue != NULL);

    /* 
     * Spawning the tasks. 
     * Note the priorities: 
     * ETH (3) is highest because networking needs fast response times.
     * NTP (2) is in the middle.
     * KEY and SPEECH (1) are lowest as they are less time-sensitive.
     */
    xTaskCreate(key_task,    "KEY",    256,  NULL, 1, NULL);
    xTaskCreate(ntp_task,    "NTP",    1024, NULL, 2, NULL);
    xTaskCreate(speech_task, "SPEECH", 512,  NULL, 1, NULL);
    xTaskCreate(eth_task,    "ETH",    512,  NULL, 3, NULL);

    printf("Tasks created. Starting scheduler.\r\n");

    /* 
     * The scheduler takes over here. This function only returns 
     * if the kernel runs out of memory or crashes.
     */
    vTaskStartScheduler();

    printf("FATAL: scheduler returned\r\n");
    while(1);
    return 0;
}
