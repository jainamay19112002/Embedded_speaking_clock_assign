#include <string.h>
#include <stdio.h>
#include "lwip/netif.h"
#include "lwip/etharp.h"
#include "lwip/pbuf.h"
#include "netif/ethernet.h"

/*
 * netif_qemu.c
 *
 * This is our "bare-metal" driver for the LAN9118 Ethernet controller.
 * Because we are running in QEMU's MPS2-AN385 machine, we know exactly 
 * where the hardware lives in memory. It's like having a map of a house; 
 * we know which "rooms" (registers) store the data we need.
 */

#define LAN9118_BASE        0x40200000UL

/* 
 * A helper macro to read/write hardware registers. 
 * We use 'volatile' to tell the compiler: "Don't try to optimize this! 
 * The hardware might change the value behind your back."
 */
#define REG(offset)         (*(volatile uint32_t *)(LAN9118_BASE + (offset)))

/* 
 * These are the "buttons and levers" of the Ethernet chip.
 * We push data into TX_DATA_FIFO to send a packet, 
 * and pull it out of RX_DATA_FIFO to receive one.
 */
#define RX_DATA_FIFO        REG(0x00)
#define TX_DATA_FIFO        REG(0x20)
#define RX_STATUS_FIFO      REG(0x40)
#define TX_STATUS_FIFO      REG(0x48)
#define ID_REV              REG(0x50)
#define INT_STS             REG(0x64)
#define INT_EN              REG(0x68)
#define BYTE_TEST           REG(0x64)
#define FIFO_INT            REG(0x68)
#define RX_CFG              REG(0x6C)
#define TX_CFG              REG(0x70)
#define HW_CFG              REG(0x74)
#define RX_DP_CTRL          REG(0x78)
#define RX_FIFO_INF         REG(0x7C)
#define TX_FIFO_INF         REG(0x80)
#define MAC_CSR_CMD         REG(0xA4)
#define MAC_CSR_DATA        REG(0xA8)

/* 
 * The LAN9118 is a bit weird—it has internal "MAC" registers 
 * that you have to access through a command/data portal.
 */
#define MAC_CR              1
#define MAC_ADDRH           2
#define MAC_ADDRL           3
#define MAC_MII_ACC         6
#define MAC_MII_DATA        7

#define MAC_CSR_CMD_BUSY    (1u << 31)
#define MAC_CSR_CMD_READ    (1u << 30)
#define HW_CFG_SRST         (1u << 0)
#define TX_CFG_TX_ON        (1u << 1)
#define MAC_CR_TXEN         (1u << 3)
#define MAC_CR_RXEN         (1u << 2)

/* 
 * A unique identity for our virtual clock on the network.
 * 02:00:00:00:00:01 is a "locally administered" address.
 */
static const uint8_t mac_addr[6] = { 0x02, 0x00, 0x00, 0x00, 0x00, 0x01 };

/* 
 * To talk to the MAC part of the chip, we have to:
 * 1. Write the register index to a command register.
 * 2. Wait for the "Busy" bit to clear.
 * 3. Read or write the data register.
 * It's a bit slow, but we only do it during setup.
 */
static uint32_t mac_read(uint32_t reg)
{
    MAC_CSR_CMD = MAC_CSR_CMD_BUSY | MAC_CSR_CMD_READ | reg;
    while (MAC_CSR_CMD & MAC_CSR_CMD_BUSY);
    return MAC_CSR_DATA;
}

static void mac_write(uint32_t reg, uint32_t val)
{
    MAC_CSR_DATA = val;
    MAC_CSR_CMD  = MAC_CSR_CMD_BUSY | reg;
    while (MAC_CSR_CMD & MAC_CSR_CMD_BUSY);
}

/* 
 * Waking up the chip and telling it its name (MAC address).
 */
static void lan9118_init(void)
{
    /* 
     * Give the chip a "reset" kick to make sure it's in a clean state.
     */
    HW_CFG = HW_CFG_SRST;
    volatile int i;
    for (i = 0; i < 100000; i++);   /* A quick wait for the reset to settle */

    /* 
     * We pack our 6-byte MAC address into two 32-bit registers.
     * It's like splitting a long phone number into two parts.
     */
    uint32_t addrlo = (uint32_t)mac_addr[0]
                    | ((uint32_t)mac_addr[1] << 8)
                    | ((uint32_t)mac_addr[2] << 16)
                    | ((uint32_t)mac_addr[3] << 24);
    uint32_t addrhi = (uint32_t)mac_addr[4]
                    | ((uint32_t)mac_addr[5] << 8);

    mac_write(MAC_ADDRL, addrlo);
    mac_write(MAC_ADDRH, addrhi);

    /* Turn on the transmitters and receivers */
    uint32_t cr = mac_read(MAC_CR);
    cr |= MAC_CR_TXEN | MAC_CR_RXEN;
    mac_write(MAC_CR, cr);

    /* Power up the TX hardware */
    TX_CFG = TX_CFG_TX_ON;

    printf("[ETH] LAN9118 initialised. MAC: %02x:%02x:%02x:%02x:%02x:%02x\r\n",
           mac_addr[0], mac_addr[1], mac_addr[2],
           mac_addr[3], mac_addr[4], mac_addr[5]);
}

/* 
 * This function is called by lwIP when it has a packet to send.
 * We have to chop the packet into 32-bit chunks and shove them 
 * into the chip's TX FIFO.
 */
static err_t low_level_output(struct netif *netif, struct pbuf *p)
{
    (void)netif;

    /* 
     * The LAN9118 expects a "command header" before the actual data.
     * We tell it how big the packet is and that this is a complete frame.
     */
    uint32_t frame_len = p->tot_len;
    uint32_t cmd_a = (1u << 12)       /* first segment */
                   | (1u << 13)       /* last segment  */
                   | (frame_len & 0x7FF);
    uint32_t cmd_b = (frame_len & 0x7FF);

    TX_DATA_FIFO = cmd_a;
    TX_DATA_FIFO = cmd_b;

    /* 
     * Now we iterate through the 'pbuf' chain. lwIP often splits 
     * a single packet into multiple memory buffers (e.g., header in one, 
     * payload in another). We gather them all and send them to the hardware.
     */
    struct pbuf *q;
    for (q = p; q != NULL; q = q->next)
    {
        uint8_t *src = (uint8_t *)q->payload;
        uint16_t len = q->len;
        uint16_t i;

        /* Push data 4 bytes at a time (32-bit words) */
        for (i = 0; i + 3 < len; i += 4)
        {
            uint32_t word = (uint32_t)src[i]
                          | ((uint32_t)src[i+1] << 8)
                          | ((uint32_t)src[i+2] << 16)
                          | ((uint32_t)src[i+3] << 24);
            TX_DATA_FIFO = word;
        }

        /* 
         * If the buffer isn't a multiple of 4 bytes, we have 
         * to handle the "leftovers" carefully.
         */
        if (i < len)
        {
            uint32_t word = 0;
            uint16_t j;
            for (j = 0; j < (len - i); j++)
                word |= ((uint32_t)src[i+j] << (j * 8));
            TX_DATA_FIFO = word;
        }
    }

    return ERR_OK;
}

/* 
 * This is the "Inbox Checker". It gets called periodically to see 
 * if any data has arrived from the outside world.
 */
void ethernetif_input(struct netif *netif)
{
    /* Ask the chip: "Do you have any packets for me?" */
    uint32_t rxinfo = RX_FIFO_INF;
    uint32_t pkt_cnt = (rxinfo >> 16) & 0xFF;

    while (pkt_cnt > 0)
    {
        /* Grab the status and see how long the packet is */
        uint32_t status = RX_STATUS_FIFO;
        uint32_t pkt_len = (status >> 16) & 0x3FFF;

        if (pkt_len == 0)
            break;

        /* 
         * Try to allocate a memory buffer (pbuf) from lwIP's pool.
         * If we can't get memory, we have to throw the packet away.
         */
        struct pbuf *p = pbuf_alloc(PBUF_RAW, (u16_t)pkt_len, PBUF_POOL);
        if (p == NULL)
        {
            /* 
             * Emergency disposal: we still have to read the data 
             * from the hardware FIFO to clear it out, even if 
             * we have nowhere to store it.
             */
            uint32_t words = (pkt_len + 3) / 4;
            uint32_t w;
            for (w = 0; w < words; w++)
                (void)RX_DATA_FIFO;
        }
        else
        {
            /* 
             * Pull the packet data out of the hardware and into our pbuf.
             */
            struct pbuf *q;
            for (q = p; q != NULL; q = q->next)
            {
                uint8_t *dst = (uint8_t *)q->payload;
                uint16_t len = q->len;
                uint16_t i;
                for (i = 0; i + 3 < len; i += 4)
                {
                    uint32_t word = RX_DATA_FIFO;
                    dst[i]   = (uint8_t)(word);
                    dst[i+1] = (uint8_t)(word >> 8);
                    dst[i+2] = (uint8_t)(word >> 16);
                    dst[i+3] = (uint8_t)(word >> 24);
                }
                /* Handle those pesky leftover bytes again */
                if (i < len)
                {
                    uint32_t word = RX_DATA_FIFO;
                    uint16_t j;
                    for (j = 0; j < (len - i); j++)
                        dst[i+j] = (uint8_t)(word >> (j * 8));
                }
            }

            /* 
             * Handoff! Give the packet to lwIP to process. 
             * If it's a DHCP reply, lwIP will handle it. 
             * If it's an NTP packet, it'll eventually find our NTP task.
             */
            if (netif->input(p, netif) != ERR_OK)
                pbuf_free(p);
        }

        pkt_cnt--;
    }
}

/* 
 * This function tells lwIP how to use our driver. 
 * We set the MAC address, the Maximum Transmission Unit (MTU), 
 * and link our low-level send function.
 */
err_t ethernetif_init(struct netif *netif)
{
    netif->name[0] = 'e';
    netif->name[1] = '0';

    /* Standard lwIP/Ethernet callbacks */
    netif->output     = etharp_output;
    netif->linkoutput = low_level_output;

    /* Ethernet frames are usually up to 1500 bytes */
    netif->mtu = 1500;

    /* Enable common features like broadcasting and ARP */
    netif->flags =
        NETIF_FLAG_BROADCAST |
        NETIF_FLAG_ETHARP |
        NETIF_FLAG_LINK_UP;

    netif->hwaddr_len = ETH_HWADDR_LEN;
    memcpy(netif->hwaddr, mac_addr, ETH_HWADDR_LEN);

    /* Initialize the physical (virtual) hardware */
    lan9118_init();

    return ERR_OK;
}
