#include "device.h"
#include <FreeRTOS.h>

#include "tasks.h"
#include "definitions.h"
#include "globals.h"

#include "tasks.h"
#include "driver/i2c/drv_i2c.h"
#include "onboard_sensors/onboard_sensors.h"
#include "globals.h"

namespace tasks {
    void task_common(void *p) {
        (void) p;

        while (!global::init_complete) {
            vTaskDelay(pdMS_TO_TICKS(100));
        }

        onboard_sens::init_sensors(&global::internal_temp); // provide where to store internal temperature

        int cnt = 0;
        while (true) {
            WDT_Clear();
            LED_GREEN_Toggle();
            //LOG_PRINT(LOG_LVL_INFO, "Internal temp = %d", global::internal_temp);

            onboard_sens::handleMMC(&global::magmeter);
            onboard_sens::handleICM(&global::imu);
            onboard_sens::handleInternalTemp();

            vTaskDelay(pdMS_TO_TICKS(1000));
            cnt++;
        }
    }
}