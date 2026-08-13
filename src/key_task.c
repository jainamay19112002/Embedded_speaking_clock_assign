#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/* 
 * This semaphore was created in main.c. It's our way of telling 
 * the NTP task: "Hey, someone actually wants to know the time!"
 */
extern SemaphoreHandle_t time_request_sem;

/*
 * key_task
 *
 * This is our user interface. It sits in a loop waiting for you 
 * to type something into the console. We've kept it simple: 
 * only the letter 't' (or 'T') does anything.
 */
void key_task(void *pvParameters)
{
    (void)pvParameters;

    printf("[KEY] Task started. Press 't' to fetch time.\r\n");

    while(1)
    {
        /* 
         * getchar() is blocked here. It won't return until a byte 
         * actually arrives from the UART. This is great because 
         * it means this task uses 0% CPU while waiting.
         */
        int c = getchar();

        if (c == 't' || c == 'T')
        {
            /* 
             * Bingo! User wants the time. We "give" the semaphore 
             * which immediately wakes up the NTP task.
             */
            printf("[KEY] Keypress detected — signalling NTP task.\r\n");
            xSemaphoreGive(time_request_sem);
        }
        else
        {
            /* 
             * If they press anything else, we just give them a 
             * polite reminder of what they should be pressing.
             */
            printf("[KEY] Unknown key '%c'. Press 't' to fetch time.\r\n", (char)c);
        }
    }
}
