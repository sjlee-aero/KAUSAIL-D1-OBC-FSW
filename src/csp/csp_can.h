//
// Created by zz on 20.3.24.
//

#ifndef FW_DT_CSP_CAN_H
#define FW_DT_CSP_CAN_H


#include "csp/drivers/can_freertos.h"


bool csp_can_init(can_context_t *ctx, int bitrate_kbps);
void csp_can_handle_rx(can_context_t *ctx);
bool csp_can_tx_frame(uint32_t id, uint8_t dlc, const uint8_t *data);


#endif //FW_DT_CSP_CAN_H
