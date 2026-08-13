#ifndef TIME_MSG_H
#define TIME_MSG_H

#include <stdint.h>

/*
 * time_msg — carries IST time from NTP task to Speech task
 * Sent through a FreeRTOS queue.
 */
typedef struct {
    uint8_t hour;       /* 0–23 */
    uint8_t minute;     /* 0–59 */
    uint8_t second;     /* 0–59 */
} time_msg;

#endif /* TIME_MSG_H */
