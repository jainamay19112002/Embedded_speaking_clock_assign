#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "lwip/init.h"
#include "lwip/netif.h"
#include "lwip/dhcp.h"
#include "lwip/tcpip.h"
#include "lwip/ip_addr.h"
#include "netif/etharp.h"

/* 
 * This is our global handle for the network interface. 
 * Most networking functions in lwIP will need a pointer to this.
 */
struct netif gnetif;

/* These low-level functions are implemented in our QEMU driver (netif_qemu.c) */
extern err_t ethernetif_init(struct netif *netif);
extern void  ethernetif_input(struct netif *netif);

/*
 * tcpip_init_done_cb
 *
 * This is a "callback" function. It gets called by the lwIP internal thread 
 * once the stack is fully booted and ready to go. We can't really do 
 * any networking until this fires.
 */
static void tcpip_init_done_cb(void *arg)
{
    ip4_addr_t ipaddr, netmask, gw;

    /* 
     * Since we're using DHCP, we start with all IP addresses set to 0.0.0.0.
     * The DHCP client will fill these in once it talks to the router.
     */
    ip4_addr_set_zero(&ipaddr);
    ip4_addr_set_zero(&netmask);
    ip4_addr_set_zero(&gw);

    /* 
     * Register our interface with the stack. 
     * ethernetif_init: our driver's setup function.
     * tcpip_input: the standard lwIP function to receive packets.
     */
    netif_add(&gnetif, &ipaddr, &netmask, &gw,
              NULL, ethernetif_init, tcpip_input);

    /* 
     * Now we "turn on" the interface.
     */
    netif_set_default(&gnetif);
    netif_set_up(&gnetif);
    netif_set_link_up(&gnetif);

    /* 
     * Kick off the DHCP process. It will run in the background.
     */
    dhcp_start(&gnetif);

    LWIP_DEBUGF(NETIF_DEBUG, ("lwIP netif set up\n"));
    printf("[NET] lwIP initialised. Starting DHCP...\r\n");
}

/*
 * network_init
 *
 * The entry point for networking. This gets called from main().
 * It starts the lwIP "core" which runs as its own FreeRTOS task.
 */
void network_init(void)
{
    tcpip_init(tcpip_init_done_cb, NULL);
}

/*
 * network_wait_for_ip
 *
 * A simple blocking function. We don't want to start the NTP client 
 * if we don't have an IP address yet. So we just sit in a loop 
 * checking the interface every 250ms until it's no longer 0.0.0.0.
 */
void network_wait_for_ip(void)
{
    printf("[NET] Waiting for DHCP to assign IP address...\r\n");

    /* Loop until the IP address is something other than zero */
    while (ip4_addr_isany_val(*netif_ip4_addr(&gnetif))) {
        /* Take a nap to avoid burning CPU cycles */
        vTaskDelay(pdMS_TO_TICKS(250));
    }

    /* Success! Print the IP so we know we're online. */
    printf("[NET] DHCP Bound! IP address: %s\r\n", ip4addr_ntoa(netif_ip4_addr(&gnetif)));
}
