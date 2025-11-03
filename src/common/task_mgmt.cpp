//
// Created by zz on 22.10.24.
//

#include "globals.h"
#include "interrupts.h"
#include "tasks.h"
#include "storage.h"

volatile uint32_t ulRunTimeCounterOverflows = 0U;
volatile uint16_t ulRunTimeCounterOverflowsDays = 0U;

uint32_t vGetTime_runTimeStats() {
    // timer TC0 counts at period 31,25 us
    // timer TC0 calls callback with 2048 ms period
    // we have to have at least 10x resolution of tick for FREERTOS to have usable results.
    // we have chosen 31,25 us for timer increment, so for 1 ms if RTOS tick it is 32x
    return static_cast<uint32_t>(TC0_CH0_TimerCounterGet() + ulRunTimeCounterOverflows);
}

void timer0_callback(TC_TIMER_STATUS status, uintptr_t context) {
    /* 16-bit overflow, so add 17th bit. */
    ulRunTimeCounterOverflows += 0x10000U;

    if(ulRunTimeCounterOverflows >= 2764800000U){ // reset after 24h
        ulRunTimeCounterOverflowsDays ++;
        // reset all stats for overflow prevention
        ulRunTimeCounterOverflows = 0UL;

        unsigned long ulTotalRunTime;
        volatile UBaseType_t uxArraySize;
        volatile UBaseType_t x;
        // Take a snapshot of the number of tasks in case it changes while this function is executing.
        uxArraySize = uxTaskGetNumberOfTasks();

        // Allocate a TaskStatus_t structure for each task.  An array could be allocated statically at compile time.
        auto pxTaskStatusArray = reinterpret_cast<TaskStatus_t *>(pvPortMalloc(uxArraySize * sizeof(TaskStatus_t)));

        if (pxTaskStatusArray != nullptr) {
            // Generate raw status information about each task.
            uxArraySize = uxTaskGetSystemState(pxTaskStatusArray, uxArraySize, &ulTotalRunTime);
            for (x = 0U; x <
                         uxArraySize; x++) { // For each populated position in the pxTaskStatusArray array, format the raw data as human readable ASCII data.
                // What percentage of the total run time has the task used? This will always be rounded down to the nearest integer. ulTotalRunTimeDiv100 has already been divided by 100.
                pxTaskStatusArray[x].ulRunTimeCounter = 0UL;
            }
        }
    }
}

void vConfigureTimerForRunTimeStats(void) {
    /* Configure a timer that is used as the time base for run time stats.  See
    http://www.freertos.org/rtos-run-time-stats.html */

    TC0_CH0_TimerInitialize();
    TC0_CH0_TimerCallbackRegister(&timer0_callback, 0U);
    TC0_CH0_TimerStart();
}




namespace task_mgmt {

    void cmdHandler_rtos(void (*print_tx_cb)(const char *format, ...), bool verbose) {
#if configUSE_TRACE_FACILITY == 0
        print_tx_cb("trace disabled");
        return ERR_NOT_YET_SUPPORTED;
#else
        volatile UBaseType_t uxArraySize, x;
        unsigned long ulTotalRunTime;
        float ulStatsAsPercentage;

        // Take a snapshot of the number of tasks in case it changes while this function is executing.
        uxArraySize = uxTaskGetNumberOfTasks();

        // Allocate a TaskStatus_t structure for each task.  An array could be allocated statically at compile time.
        auto pxTaskStatusArray = reinterpret_cast<TaskStatus_t *>(pvPortMalloc(uxArraySize * sizeof(TaskStatus_t)));

        if (pxTaskStatusArray != nullptr) {
            // Generate raw status information about each task.
            uxArraySize = uxTaskGetSystemState(pxTaskStatusArray, uxArraySize, &ulTotalRunTime);
            //ulTotalRunTime /= 100UL;  // For percentage calculations.

            print_tx_cb("Total run time: %d days %lu ms\r\n", ulRunTimeCounterOverflowsDays, ulTotalRunTime/32U);
            for (x = 0U; x <
                         uxArraySize; x++) { // For each populated position in the pxTaskStatusArray array, format the raw data as human readable ASCII data.
                // What percentage of the total run time has the task used? This will always be rounded down to the nearest integer. ulTotalRunTimeDiv100 has already been divided by 100.
                ulStatsAsPercentage = static_cast<float>(100U*(pxTaskStatusArray[x].ulRunTimeCounter)) / static_cast<float>(ulTotalRunTime);
                print_tx_cb("Name(%d,%d): %s", x + 1U, pxTaskStatusArray[x].xTaskNumber,
                            pxTaskStatusArray[x].pcTaskName);
                print_tx_cb("stBtm: 0x%08X, stHw: %u, st:%d, pr:%d, bpr:%d", pxTaskStatusArray[x].pxStackBase,
                            pxTaskStatusArray[x].usStackHighWaterMark, pxTaskStatusArray[x].eCurrentState,
                            pxTaskStatusArray[x].uxCurrentPriority, pxTaskStatusArray[x].uxBasePriority);
#if configGENERATE_RUN_TIME_STATS
                // time values are multiples of 31,25 us -> so dividing by 32 gets 1ms
                print_tx_cb( "t:%lu ms = %d.%d%%", pxTaskStatusArray[x].ulRunTimeCounter /32U, static_cast<uint32_t>(ulStatsAsPercentage),
                             (static_cast<uint32_t>(ulStatsAsPercentage*10.0) % 10U)); // float prints are not supported right now
#endif
            }
            vPortFree(pxTaskStatusArray); // The array is no longer needed, free the memory it consumes.
        } else {
            print_tx_cb("Malloc error");
        }
#endif
    }
}