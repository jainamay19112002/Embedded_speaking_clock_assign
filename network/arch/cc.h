#ifndef LWIP_ARCH_CC_H
#define LWIP_ARCH_CC_H

/*
 * arch/cc.h
 * lwIP compiler/platform abstraction for ARM GCC bare-metal (Cortex-M3)
 *
 * Place this file at: network/arch/cc.h
 */

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

/* -------------------------------------------------------
 * Basic integer types
 * ------------------------------------------------------- */
typedef uint8_t   u8_t;
typedef int8_t    s8_t;
typedef uint16_t  u16_t;
typedef int16_t   s16_t;
typedef uint32_t  u32_t;
typedef int32_t   s32_t;
typedef uintptr_t mem_ptr_t;

/* -------------------------------------------------------
 * Printf format strings for lwIP types
 * ------------------------------------------------------- */
#define U16_F   "hu"
#define S16_F   "hd"
#define X16_F   "hx"
#define U32_F   "lu"
#define S32_F   "ld"
#define X32_F   "lx"
#define SZT_F   "u"

/* -------------------------------------------------------
 * Compiler hints
 * ------------------------------------------------------- */
#define PACK_STRUCT_FIELD(x)    x
#define PACK_STRUCT_STRUCT      __attribute__((packed))
#define PACK_STRUCT_BEGIN
#define PACK_STRUCT_END

/* -------------------------------------------------------
 * Byte order — ARM is little-endian
 * ------------------------------------------------------- */
#define BYTE_ORDER  LITTLE_ENDIAN

/* -------------------------------------------------------
 * Diagnostic output — route through printf → UART
 * ------------------------------------------------------- */
#define LWIP_PLATFORM_DIAG(x)   do { printf x; } while(0)
#define LWIP_PLATFORM_ASSERT(x) do { printf("ASSERT FAILED: %s\n", x); \
                                     for(;;); } while(0)

/* -------------------------------------------------------
 * Checksum — use software (no hardware accelerator)
 * ------------------------------------------------------- */
#define LWIP_CHKSUM_ALGORITHM   2

/* -------------------------------------------------------
 * No file I/O on bare metal
 * ------------------------------------------------------- */
#define LWIP_NO_STDINT_H    0
#define LWIP_NO_INTTYPES_H  0
#define LWIP_NO_LIMITS_H    0
#define LWIP_NO_CTYPE_H     0

/* -------------------------------------------------------
 * Random number generator — required by lwIP DNS
 * ------------------------------------------------------- */

/* random */
#include <stdlib.h>
#define LWIP_RAND() ((u32_t)rand())

/* errno */
#define EPERM           1
#define ENOENT          2
#define EIO             5
#define ENOMEM          12
#define EACCES          13
#define EBUSY           16
#define EEXIST          17
#define EINVAL          22
#define ENOSPC          28
#define ENOSYS          38
#define EADDRINUSE      98
#define EADDRNOTAVAIL   99
#define ENETDOWN        100
#define ENETUNREACH     101
#define ECONNABORTED    103
#define ECONNRESET      104
#define ENOBUFS         105
#define EISCONN         106
#define ENOTCONN        107
#define ETIMEDOUT       110
#define ECONNREFUSED    111
#define EHOSTUNREACH    113
#define EALREADY        114
#define EINPROGRESS     115
#define EAGAIN          11
#define EWOULDBLOCK     EAGAIN



#endif /* LWIP_ARCH_CC_H */
