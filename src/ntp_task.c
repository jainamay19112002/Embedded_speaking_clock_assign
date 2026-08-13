#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "queue.h"

#include "time_msg.h"

/* 
 * Bringing in the handles we need to talk to other tasks.
 */
extern SemaphoreHandle_t time_request_sem;
extern QueueHandle_t     time_queue;

/* 
 * These helpers are defined in the network folder. 
 * One gets the time, the other makes sure we don't try to 
 * talk to the internet before our local network is ready.
 */
extern int ntp_get_time(time_msg *out);
extern void network_wait_for_ip(void);

/*
 * ntp_task
 *
 * This task is the "middleman". It waits for a signal from the keyboard, 
 * does the hard work of fetching time from a server, and then hands 
 * that time off to the speech system.
 */
void ntp_task(void *pvParameters)
{
    (void)pvParameters;

    printf("[NTP] Task started. Waiting for network readiness.\r\n");

    /* 
     * First things first: we can't do anything until DHCP gives 
     * us an IP address. We'll just hang out here until that happens.
     */
    network_wait_for_ip();

    while(1)
    {
        /* 
         * Sleep until the Key Task gives us the green light (the semaphore).
         * portMAX_DELAY means we'll wait forever if we have to.
         */
        xSemaphoreTake(time_request_sem, portMAX_DELAY);

        printf("[NTP] Semaphore received — fetching time from NTP server.\r\n");

        time_msg msg;

        /* 
         * This function handles all the UDP networking magic. 
         * It sends a packet to an NTP server and waits for a response.
         */
        int result = ntp_get_time(&msg);

        if (result == 0)
        {
            /* 
             * Success! We have the time in IST. 
             * Now we wrap it in a 'time_msg' and send it to the speech task.
             */
            printf("[NTP] Time fetched: %02d:%02d:%02d IST\r\n",
                   msg.hour, msg.minute, msg.second);

            /* 
             * We give the queue a 1-second timeout just in case the 
             * speech task is somehow stuck.
             */
            if (xQueueSend(time_queue, &msg, pdMS_TO_TICKS(1000)) != pdTRUE)
            {
                printf("[NTP] WARNING: queue full, time message dropped.\r\n");
            }
        }
        else
        {
            /* 
             * Networking is never 100% reliable, so we handle errors 
             * gracefully rather than crashing.
             */
            printf("[NTP] ERROR: failed to get NTP time (error %d).\r\n", result);
            printf("[NTP] Check network connectivity.\r\n");
        }
    }
}
