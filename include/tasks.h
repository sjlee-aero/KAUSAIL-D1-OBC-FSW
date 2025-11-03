/**
 * Definition of app task parameters
 */

#ifndef _APP_TASKS_H
#define _APP_TASKS_H

#include "dt/config.h"

// STACK SIZES ARE WORDS (not bytes) so for DT it is x4 bytes!
#define TASK_COMMON_PRIO        PRIO_LOW
#define TASK_COMMON_STACK       STACK_SIZE_DEFAULT
#define TASK_CSP_SRV_PRIO       PRIO_ABOVE_NORMAL
#define TASK_CSP_SRV_STACK      STACK_SIZE_DEFAULT
#define TASK_CSP_RTR_PRIO       PRIO_HIGH
#define TASK_CSP_RTR_STACK      STACK_SIZE_DEFAULT
#define TASK_SM_CLI_PRIO        PRIO_LOW
#define TASK_SM_CLI_STACK       16384U // words needed for output buffer
#define TASK_INIT_PRIO          PRIO_HIGH
#define TASK_INIT_STACK         STACK_SIZE_DEFAULT
#define TASK_CAN_PRIO           PRIO_LOW // the CAN handle is actually served in ISR and the CAN task is just for prints
#define TASK_CAN_STACK          STACK_SIZE_SMALL
#define TASK_I2C_PRIO           PRIO_HIGH
#define TASK_I2C_STACK          STACK_SIZE_SMALL
#define TASK_KISS_RS485_PRIO    PRIO_HIGH
#define TASK_KISS_RS485_STACK   STACK_SIZE_SMALL
#define TASK_KISS_RS422_PRIO    PRIO_HIGH
#define TASK_KISS_RS422_STACK   STACK_SIZE_SMALL
#define TASK_TRANSFER_PRIO      PRIO_LOW
#define TASK_TRANSFER_STACK     STACK_SIZE_DEFAULT
#define TASK_LUA_PRIO           PRIO_LOW
#define TASK_LUA_STACK          STACK_SIZE_DEFAULT

#ifdef __cplusplus
extern "C" {
#endif
    namespace tasks {

        _Noreturn void task_common(void *param);

        _Noreturn void task_init(void *param);

        _Noreturn void task_transfer(void *param);
    }

#ifdef __cplusplus
}
#endif

#endif //_APP_TASKS_H
