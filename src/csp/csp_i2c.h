//
// Created by zz on 20.3.24.
//

#ifndef FW_DT_CSP_I2C_H
#define FW_DT_CSP_I2C_H


#include "csp/drivers/i2c_freertos.h"
namespace csp_i2c {
    bool init(i2c_context_t *ctx, uint16_t bitrate_kbps);

    void handle_rx(i2c_context_t *ctx);

    bool tx_frame(void *driver_data, csp_i2c_frame_t *frame);

//static void print_message(uint8_t numberOfMessage, MCAN_RX_BUFFER *rxBuf, uint8_t rxBufLen);
    void TWIHS_event_callback(TWIHS_MM_TRANSFER_EVENT event, uintptr_t contextHandle);
}
#endif //FW_DT_CSP_I2C_H
