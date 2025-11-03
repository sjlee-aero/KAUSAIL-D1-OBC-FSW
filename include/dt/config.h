/**
 * DT main config (shared by BL and APP)
 *
 * This file should contain only common settings and defines.
 */

#ifndef _DT_CONFIG_H
#define _DT_CONFIG_H

#include <FreeRTOSConfig.h>

// General FreeRTOS defines

#if configMAX_PRIORITIES != 16
    #error We expect concrete number of priorities. Update \
        enum task_priorities and this check
#endif

enum task_priorities {
    PRIO_IDLE = 0U,
    PRIO_LOW = 3U,
    PRIO_BELOW_NORMAL = 6U,
    PRIO_NORMAL = 8U,
    PRIO_ABOVE_NORMAL = 10U,
    PRIO_HIGH = 12U,
    PRIO_MAX = configMAX_PRIORITIES - 1U
};

// THESE STACK SIZES ARE WORDS (not bytes)!
#define STACK_SIZE_MINIMAL      configMINIMAL_STACK_SIZE
#define STACK_SIZE_SMALL        1000U
#define STACK_SIZE_DEFAULT      4096U

// Default rtable
// This define is used in def_rtable.h
//#include "def_rtable.h" // copied into include path by CMake

// CSP-related & interface defines
#define CSP_SET_IFC_MAGIC                   (0x5E1EC1FC)
#define CSP_SET_HOSTNAME_MAGIC              (0x5E1EC01D)
#define BL_CSP_MAGIC_STAY                   (0x800757A1)  // "boot stay"

#define CSP_IFC_I2C                         (0)
#define CSP_IFC_CAN                         (1)
#define CAN_BIT_RATE                        (250000)
#define CSP_CAN_MTU                         (320)

// Insert 10ms delay before transmit, so peers have time
// to switch to Rx after sending previous response
#define CSP_I2C_THROTTLE_MS_SWITCHOVER      0

#ifndef CSP_DEBUG_APP
    #define CSP_DEBUG_APP 0
#endif

#endif //_DT_CONFIG_H
