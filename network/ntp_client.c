#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "lwip/udp.h"
#include "lwip/dns.h"
#include "lwip/ip_addr.h"
#include "lwip/pbuf.h"
#include "lwip/tcpip.h"

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#include "time_msg.h"

/* 
 * NTP works on UDP port 123. The standard packet is exactly 48 bytes.
 */
#define NTP_PORT            123
#define NTP_PACKET_SIZE     48

/* 
 * Here's a "gotcha": NTP counts seconds from 1900, but Unix counts 
 * from 1970. The difference is exactly 2,208,988,800 seconds. 
 * If you forget this, you'll think it's the year 2096!
 */
#define NTP_UNIX_DELTA      2208988800UL

/* 
 * Indian Standard Time (IST) is 5 hours and 30 minutes ahead of UTC.
 * (5 * 3600) + (30 * 60) = 19,800 seconds.
 */
#define IST_OFFSET_SEC      19800UL

/* NTP server hostname — Indian pool */
#define NTP_SERVER_HOST     "0.in.pool.ntp.org"

/* 
 * DNS can be flaky in QEMU environments, so we have a fallback IP 
 * (Google's NTP server) ready to go.
 */
#define NTP_FALLBACK_IP     "216.239.35.0"

/* 
 * This is the exact layout of an NTP packet. We use 'uint32_t' for 
 * the timestamps. Note: everything on the wire is Big-Endian.
 */
typedef struct {
    uint8_t  li_vn_mode;        /* Leap indicator, version, mode */
    uint8_t  stratum;
    uint8_t  poll;
    uint8_t  precision;
    uint32_t root_delay;
    uint32_t root_dispersion;
    uint32_t ref_id;
    uint32_t ref_ts_sec;
    uint32_t ref_ts_frac;
    uint32_t orig_ts_sec;
    uint32_t orig_ts_frac;
    uint32_t rx_ts_sec;
    uint32_t rx_ts_frac;
    uint32_t tx_ts_sec;         /* This is the one we care about: the server's time */
    uint32_t tx_ts_frac;
} ntp_packet_t;

/* 
 * These variables help us bridge the gap between the asynchronous 
 * lwIP callback and our synchronous FreeRTOS task.
 */
static SemaphoreHandle_t ntp_done_sem = NULL;
static time_msg          ntp_result;
static int               ntp_error   = -1;

/* 
 * UDP Callback: This function is called by the lwIP stack whenever 
 * a UDP packet arrives on our NTP socket.
 */
static void ntp_udp_recv_cb(void *arg, struct udp_pcb *pcb,
                             struct pbuf *p, const ip_addr_t *addr,
                             u16_t port)
{
    (void)arg; (void)addr; (void)port;

    if (p == NULL) return;

    /* Check if the packet is actually an NTP response */
    if (p->len >= NTP_PACKET_SIZE)
    {
        ntp_packet_t pkt;
        memcpy(&pkt, p->payload, NTP_PACKET_SIZE);

        /* 
         * The hardware is Little-Endian, but the network is Big-Endian.
         * 'ntohl' (Network TO Host Long) fixes the byte order for us.
         */
        uint32_t ntp_time = ntohl(pkt.tx_ts_sec);

        /* Math time: NTP Epoch -> Unix Epoch -> IST Offset */
        uint32_t unix_time = ntp_time - NTP_UNIX_DELTA;
        uint32_t ist_time  = unix_time + IST_OFFSET_SEC;

        /* 
         * Extract hours, minutes, and seconds from the total seconds.
         * There are 86,400 seconds in a day.
         */
        uint32_t day_sec   = ist_time % 86400UL;
        ntp_result.hour    = (uint8_t)(day_sec / 3600);
        ntp_result.minute  = (uint8_t)((day_sec % 3600) / 60);
        ntp_result.second  = (uint8_t)(day_sec % 60);

        ntp_error = 0;
        printf("[NTP] Server timestamp: %lu (NTP epoch)\r\n", (unsigned long)ntp_time);
    }
    else
    {
        printf("[NTP] Received packet too short (%d bytes)\r\n", (int)p->len);
        ntp_error = -2;
    }

    /* Clean up memory and close the socket */
    pbuf_free(p);
    udp_remove(pcb);

    /* 
     * Signal the waiting task that we're finished.
     * We use 'FromISR' variant just in case this gets called 
     * from an interrupt context (though lwIP usually uses its own thread).
     */
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(ntp_done_sem, &woken);
}

/* 
 * DNS Callback: This runs once the hostname "pool.ntp.org" 
 * has been resolved to an actual IP address.
 */
static struct udp_pcb *ntp_pcb_global = NULL;

static void ntp_dns_cb(const char *name, const ip_addr_t *addr, void *arg)
{
    (void)name; (void)arg;

    /* If DNS failed, use our hardcoded Google fallback IP */
    if (addr == NULL)
    {
        ip4_addr_t fb;
        ip4addr_aton(NTP_FALLBACK_IP, &fb);
        ip_addr_t fallback;
        ip_addr_set_ip4_u32(&fallback, fb.addr);
        udp_connect(ntp_pcb_global, &fallback, NTP_PORT);
    }
    else
    {
        udp_connect(ntp_pcb_global, addr, NTP_PORT);
    }

    /* 
     * Prepare the request packet. We don't need much—just 
     * tell the server we're a client (Mode 3) and we use NTP v4.
     */
    struct pbuf *p = pbuf_alloc(PBUF_TRANSPORT, NTP_PACKET_SIZE, PBUF_RAM);
    if (p == NULL)
    {
        printf("[NTP] pbuf_alloc failed\r\n");
        ntp_error = -3;
        xSemaphoreGive(ntp_done_sem);
        return;
    }

    memset(p->payload, 0, NTP_PACKET_SIZE);

    /* Setting Mode 3 (Client) and Version 4 in the first byte */
    ((uint8_t *)p->payload)[0] = 0x23;

    if (udp_send(ntp_pcb_global, p) != ERR_OK)
    {
        printf("[NTP] udp_send failed\r\n");
    }
    pbuf_free(p);

    printf("[NTP] NTP request sent.\r\n");
}

/* 
 * This is the function called by the NTP task. It wraps all 
 * the complexity of DNS, UDP, and time conversion into a 
 * single blocking call.
 */
int ntp_get_time(time_msg *out)
{
    /* Create the synchronization semaphore if it doesn't exist yet */
    if (ntp_done_sem == NULL)
    {
        ntp_done_sem = xSemaphoreCreateBinary();
        if (ntp_done_sem == NULL)
        {
            printf("[NTP] Failed to create semaphore\r\n");
            return -4;
        }
    }

    ntp_error = -1;

    /* Create a new UDP "Protocol Control Block" (socket) */
    struct udp_pcb *pcb = udp_new();
    if (pcb == NULL)
    {
        printf("[NTP] udp_new() failed\r\n");
        return -5;
    }
    ntp_pcb_global = pcb;

    /* Tell lwIP to call our function when data comes back */
    udp_recv(pcb, ntp_udp_recv_cb, NULL);

    /* 
     * Start the process! In this version, we jump straight 
     * to the fallback IP to ensure reliable operation in QEMU.
     */
    ip_addr_t fb_addr;
    ip4_addr_t fb_v4;
    ip4addr_aton(NTP_FALLBACK_IP, &fb_v4);
    ip_addr_set_ip4_u32(&fb_addr, fb_v4.addr);
    ntp_dns_cb(NTP_FALLBACK_IP, &fb_addr, NULL);

    /* 
     * Wait for the callback to signal that the time is ready.
     * If the server doesn't respond in 10 seconds, we give up.
     */
    if (xSemaphoreTake(ntp_done_sem, pdMS_TO_TICKS(10000)) != pdTRUE)
    {
        printf("[NTP] Timeout waiting for NTP response.\r\n");
        udp_remove(pcb);
        return -7;
    }

    if (ntp_error == 0)
    {
        *out = ntp_result;
    }

    return ntp_error;
}
