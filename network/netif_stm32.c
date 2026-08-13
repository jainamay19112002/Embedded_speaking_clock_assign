#include <string.h>
#include <stdio.h>
#include "lwip/netif.h"
#include "lwip/etharp.h"
#include "lwip/pbuf.h"
#include "netif/ethernet.h"

/*
 * netif_stm32.c
 *
 * Ethernet network interface driver for STM32F407.
 * 
 * Note: This is a skeleton driver. In a real application, you would use
 * the STM32 HAL_ETH driver or a dedicated MAC driver for the STM32 Ethernet
 * peripheral (base 0x40028000) and configured PHY (e.g. LAN8720).
 */

/* MAC address to assign to our NIC */
static const uint8_t mac_addr[6] = { 0x02, 0x00, 0x00, 0x00, 0x00, 0x01 };

/* -------------------------------------------------------
 * stm32_eth_init — placeholder for hardware init
 * ------------------------------------------------------- */
static void stm32_eth_init(void)
{
    /* 
     * In a real STM32 board, you would:
     * 1. Enable Ethernet MAC/TX/RX clocks in RCC.
     * 2. Configure GPIOs for MII/RMII (typically Port A, B, C, G).
     * 3. Reset and initialize the MAC peripheral.
     * 4. Initialize the PHY via SMI (MDIO/MDC).
     * 5. Set up DMA descriptors for RX and TX.
     */
    printf("[ETH] STM32 Ethernet hardware initialisation (skeleton)\r\n");
    printf("[ETH] MAC: %02x:%02x:%02x:%02x:%02x:%02x\r\n",
           mac_addr[0], mac_addr[1], mac_addr[2],
           mac_addr[3], mac_addr[4], mac_addr[5]);
}

/* -------------------------------------------------------
 * low_level_output — transmit a pbuf chain
 * ------------------------------------------------------- */
static err_t low_level_output(struct netif *netif, struct pbuf *p)
{
    (void)netif;
    (void)p;

    /* 
     * Here you would copy the pbuf data to the STM32 Ethernet DMA
     * transmit descriptors and trigger the transmission.
     */
    
    // printf("[ETH] Sending packet of length %d\r\n", p->tot_len);

    return ERR_OK;
}

/* -------------------------------------------------------
 * ethernetif_input — called periodically to drain RX descriptors
 * ------------------------------------------------------- */
void ethernetif_input(struct netif *netif)
{
    /* 
     * In a real driver, this would check if the DMA has received
     * new packets, allocate pbufs, and pass them to lwIP.
     */
}

/* -------------------------------------------------------
 * ethernetif_init — lwIP netif init callback
 * ------------------------------------------------------- */
err_t ethernetif_init(struct netif *netif)
{
    printf("[ETH] ethernetif_init called for STM32\r\n");

    netif->name[0] = 'e';
    netif->name[1] = '0';

    netif->output     = etharp_output;
    netif->linkoutput = low_level_output;

    netif->mtu = 1500;

    netif->flags =
        NETIF_FLAG_BROADCAST |
        NETIF_FLAG_ETHARP |
        NETIF_FLAG_LINK_UP;

    netif->hwaddr_len = ETH_HWADDR_LEN;
    memcpy(netif->hwaddr, mac_addr, ETH_HWADDR_LEN);

    stm32_eth_init();

    return ERR_OK;
}
