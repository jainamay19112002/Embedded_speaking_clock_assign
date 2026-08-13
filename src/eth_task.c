#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "lwip/netif.h"

/* 
 * We need access to the global network interface structure 
 * and the function that feeds packets into the lwIP stack.
 */
extern struct netif gnetif;
extern void ethernetif_input(struct netif *netif);

/*
 * eth_task
 *
 * This task is like a postman who checks the mailbox every 10 milliseconds.
 * In a sophisticated hardware setup, we'd use interrupts (the "doorbell")
 * to tell us when a packet arrives. But here in QEMU, we just poll the 
 * virtual hardware periodically to see if anything has shown up.
 */
void eth_task(void *pvParameters)
{
    (void)pvParameters;

    printf("[ETH] Polling task started.\r\n");

    while(1)
    {
        /* 
         * Go check the LAN9118 controller for any new incoming data.
         * If there's a packet, ethernetif_input will grab it and 
         * pass it up to the lwIP TCP/IP stack.
         */
        ethernetif_input(&gnetif);
        
        /* 
         * We don't want to hog the CPU, so we take a quick 10ms nap.
         * This gives other tasks like NTP or Speech a chance to run.
         */
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
