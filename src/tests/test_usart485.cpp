//
// Created by zz on 28.5.24.
//
#include <stdint.h>
#include "device.h"
#include <FreeRTOS.h>
#include "tests.h"
#include "tests.h"
#include "definitions.h"

namespace tests {
#define RX_BUFFER_SIZE 256
    static uint8_t data[RX_BUFFER_SIZE];
    char messageStart[] = "Hello from Deepthought... it is working flawlessly!!!";

    bool test_usart_485(void) {
        bool result = false;

        USART2_Write(&messageStart, sizeof(messageStart));

        while (true) {
            WDT_Clear();
            vTaskDelay(pdMS_TO_TICKS(1000));

            if (!USART2_Write(&messageStart, sizeof(messageStart))) {
                LOG_PRINT(LOG_LVL_INFO, "USART Write failed");
                result = false;
            } else {
                /* start read - expecting defined count of bytes */
                if (!USART2_Read(data, 10u)) {
                    LOG_PRINT(LOG_LVL_INFO, "USART Read failed");
                    result = false;
                } else {
                    uint32_t timeout_cnt = 0u;
                    const uint32_t timeout = 100u;
                    while (timeout_cnt < timeout && USART2_ReadIsBusy()) {
                        vTaskDelay(pdMS_TO_TICKS(100));
                        timeout_cnt++;
                    }
                    if (timeout_cnt != timeout) {
                        //timeout expired
                        if (USART2_ErrorGet() != USART_ERROR_NONE) {
                            LOG_PRINT(LOG_LVL_INFO, "Error USART");
                        } else if (USART2_ReadCountGet() > 0u) {
                            uint16_t cnt = USART2_ReadCountGet();
                            LOG_PRINT_L(LOG_LVL_INFO, "Received from RS-485");
                            for (int i = 0; i < cnt; i++) {
                                LOG_PRINT_L(LOG_LVL_INFO, " %d", data[i]);
                            }
                            LOG_PRINT(LOG_LVL_INFO, ".");
                            result = true;
                        } else {
                            LOG_PRINT_L(LOG_LVL_ERROR, "Not received response");
                        }
                    } else {
                        LOG_PRINT_L(LOG_LVL_ERROR, "timeout expired");
                    }
                }
            }
            return result;
        }
    }
}