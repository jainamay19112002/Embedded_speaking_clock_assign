#ifndef LWIPOPTS_H
#define LWIPOPTS_H

/*-----------------------------------------------------------
 * lwIP options for speaking clock — UDP only, no TCP
 *----------------------------------------------------------*/

/* Operating system mode — use FreeRTOS */
#define NO_SYS                          0
#define LWIP_SOCKET                     0
#define LWIP_NETCONN                    1

/* Memory */
#define MEM_ALIGNMENT                   4
#define MEM_SIZE                        (8 * 1024)      /* 8 KB heap for lwIP */
#define MEMP_NUM_PBUF                   16
#define MEMP_NUM_UDP_PCB                4
#define MEMP_NUM_TCP_PCB                0
#define MEMP_NUM_TCP_PCB_LISTEN         0
#define MEMP_NUM_TCP_SEG                0
#define MEMP_NUM_SYS_TIMEOUT            8
#define MEMP_NUM_NETBUF                 4
#define MEMP_NUM_NETCONN                4
#define MEMP_NUM_TCPIP_MSG_API          8
#define MEMP_NUM_TCPIP_MSG_INPKT        8

/* Buffers */
#define PBUF_POOL_SIZE                  8
#define PBUF_POOL_BUFSIZE               512

/* ARP */
#define LWIP_ARP                        1
#define ARP_TABLE_SIZE                  4
#define ARP_QUEUEING                    1

/* IP */
#define IP_FORWARD                      0
#define IP_OPTIONS_ALLOWED              1
#define IP_REASSEMBLY                   0
#define IP_FRAG                         0
#define IP_REASS_MAX_PBUFS              4

/* ICMP */
#define LWIP_ICMP                       1

/* DHCP */
#define LWIP_DHCP                       1
#define DHCP_DOES_ARP_CHECK             0

/* UDP — this is all we need for NTP */
#define LWIP_UDP                        1

/* TCP — disabled */
#define LWIP_TCP                        0

/* DNS — we resolve NTP hostname manually for simplicity */
#define LWIP_DNS                        1
#define DNS_MAX_SERVERS                 2
#define DNS_TABLE_SIZE                  4

/* Checksum — let software handle it */
#define CHECKSUM_BY_HARDWARE            0
#define CHECKSUM_GEN_IP                 1
#define CHECKSUM_GEN_UDP                1
#define CHECKSUM_GEN_TCP                0
#define CHECKSUM_CHECK_IP               0
#define CHECKSUM_CHECK_UDP              0
#define CHECKSUM_CHECK_TCP              0

/* Stats — disable to save RAM */
#define LWIP_STATS                      0
#define LWIP_STATS_DISPLAY              0

/* Threading — integrate with FreeRTOS */
#define LWIP_TCPIP_CORE_LOCKING         1
#define TCPIP_THREAD_NAME               "tcpip"
#define TCPIP_THREAD_STACKSIZE          512
#define TCPIP_THREAD_PRIO               4
#define TCPIP_MBOX_SIZE                 8
#define DEFAULT_UDP_RECVMBOX_SIZE       8
#define DEFAULT_ACCEPTMBOX_SIZE         0
#define DEFAULT_THREAD_STACKSIZE        256

/* Debugging — disable for clean output */
#define LWIP_DEBUG                      0
#define UDP_DEBUG                       LWIP_DBG_OFF
#define ETHARP_DEBUG                    LWIP_DBG_OFF
#define NETIF_DEBUG                     LWIP_DBG_OFF
#define IP_DEBUG                        LWIP_DBG_OFF
#define ICMP_DEBUG                      LWIP_DBG_OFF
#define DHCP_DEBUG                      LWIP_DBG_OFF
#define PBUF_DEBUG                      LWIP_DBG_OFF
#define MEM_DEBUG                       LWIP_DBG_OFF
#define MEMP_DEBUG                      LWIP_DBG_OFF
#define TCPIP_DEBUG                     LWIP_DBG_OFF

#endif /* LWIPOPTS_H */
