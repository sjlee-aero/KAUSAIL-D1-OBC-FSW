#include <FreeRTOS.h>
#include <task.h>

#include <dt/config.h>
#include <dt/helpers.h>

#include "definitions.h"                // SYS function prototypes
#include "main.h"

// ----- csp library ------
#include "bl_ifc.h"
#include "csp/csp_callbacks.h"

#include "tasks.h"
#include "get_uid.h"
#include "globals.h"


void enter_bootloader(void)
{
    LOG_MESSAGE(LOG_LVL_INFO, "Rebooting to bootloader");

    bl_ifc_set_stay();
    (void)csp_cb_reboot();
}

int main()
{
    /* Initializes MCU, drivers and middleware */
    SYS_Initialize(nullptr);

    LOG_MESSAGE(LOG_LVL_ALWAYS, "Deep Thought (app), rev " stringify(DT_GIT_REV) ", " __DATE__ " " __TIME__);

    LOG_MESSAGE_L(LOG_LVL_ERROR, "Starting init task");
    BaseType_t task_ret = xTaskCreate(tasks::task_init, "init", TASK_INIT_STACK, nullptr, TASK_INIT_PRIO, nullptr);

    if (task_ret != pdPASS) {
        LOG_MESSAGE(LOG_LVL_ERROR, "... FAILED!");
    }
    else {
        LOG_MESSAGE(LOG_LVL_ERROR, "... OK");
    }
    // Read unique identifier
    ReadUniqueID(global::chip_UID);

    // Use the unique identifier as needed
    LOG_PRINT(LOG_LVL_ALWAYS, "Chip UID: %08X-%08X-%08X-%08X", global::chip_UID[0], global::chip_UID[1],
        global::chip_UID[2], global::chip_UID[3]);

    bl_ifc_load_config(); // load bootloader config data

    vTaskStartScheduler();

    return 0;
}
