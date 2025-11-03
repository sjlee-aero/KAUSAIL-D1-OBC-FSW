//
// Created by zz on 21.5.24.
//

#ifndef FW_DT_CSP_KISS_H
#define FW_DT_CSP_KISS_H
#include <stdbool.h>
#include "csp/drivers/usart_kiss_freertos.h"

//RS422a
void csp_kiss_UART1_open(csp_usart_conf_t *cfg, kiss_context_t *ctx);

void csp_kiss_UART1_handle_rx(kiss_context_t *ctx);

int csp_kiss_UART1_tx_frame(void *driver_data, const uint8_t *data, size_t len);

//RS 485
void csp_kiss_USART2_open(csp_usart_conf_t *cfg, kiss_context_t *ctx);

void csp_kiss_USART2_handle_rx(kiss_context_t *ctx);

int csp_kiss_USART2_tx_frame(void *driver_data, const uint8_t *data, size_t len);


#endif //FW_DT_CSP_KISS_H

