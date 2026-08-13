#ifndef LWIP_ARCH_SYS_ARCH_H
#define LWIP_ARCH_SYS_ARCH_H

/*
 * sys_arch.h
 * lwIP OS abstraction types — backed by FreeRTOS primitives.
 */

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

/* Mailbox = FreeRTOS queue of void pointers */
typedef QueueHandle_t   sys_mbox_t;

/* Semaphore = FreeRTOS counting semaphore */
typedef SemaphoreHandle_t sys_sem_t;

/* Mutex = FreeRTOS mutex */
typedef SemaphoreHandle_t sys_mutex_t;

/* Thread = FreeRTOS task handle */
typedef TaskHandle_t    sys_thread_t;

/* Critical section protection value */
typedef unsigned int    sys_prot_t;

#define SYS_MBOX_NULL   ((sys_mbox_t)NULL)
#define SYS_SEM_NULL    ((sys_sem_t)NULL)

#endif /* LWIP_ARCH_SYS_ARCH_H */
