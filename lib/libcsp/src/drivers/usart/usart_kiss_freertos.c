/*
Cubesat Space Protocol - A small network-layer protocol designed for Cubesats
Copyright (C) 2024 Spacemanic

This library is free software; you can redistribute it and/or
modify it under the terms of the GNU Lesser General Public
License as published by the Free Software Foundation; either
version 2.1 of the License, or (at your option) any later version.

This library is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public
License along with this library; if not, write to the Free Software
Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
*/

#include <csp/interfaces/csp_if_kiss.h>
#include <inttypes.h>

#include <csp/csp.h>
#include <csp/drivers/usart_kiss_freertos.h>
#include <csp/arch/csp_malloc.h>


CSP_DEFINE_TASK(kiss_rx_task){
        kiss_context_t * ctx = param;

        if (ctx == NULL) {
            csp_log_error("KISS rx task - context is NULL!");
        }else {
            while ( true ) {
                csp_rtos_kiss_driver_handle_rx_t handle_rx = ctx->csp_kiss_handle_rx_cb;
                handle_rx(ctx);
                vTaskDelay(pdMS_TO_TICKS(1));
            }
        }
        /* We should never reach this point */
        csp_thread_exit();
}

//called when CSP lib wants to send frame
static int kiss_rtos_driver_tx(void *driver_data, const uint8_t * data, size_t len) {

    kiss_context_t *ctx = driver_data;

    csp_log_protocol("Tx KISS msg len:%dB ifc:%s", len, ctx->iface.name);

    csp_rtos_kiss_driver_tx_t tx_frame = ctx->csp_kiss_tx_frame_cb;

    if (tx_frame(driver_data, data, len) != CSP_ERR_NONE)
    {
        csp_log_warn("%s: write() failed", __FUNCTION__);
        return CSP_ERR_TX;
    }

    return CSP_ERR_NONE;
}
int csp_rtos_usart_open_and_add_kiss_interface(csp_rtos_kiss_driver_init_t csp_kiss_init_cb,
                                               csp_rtos_kiss_driver_tx_t csp_kiss_tx_frame_cb,
                                               csp_rtos_kiss_driver_handle_rx_t csp_kiss_handle_rx_cb,
                                               const csp_usart_conf_t *usart_conf,  const uint16_t stack_size,
                                               const uint8_t task_priority, csp_iface_t ** return_iface) {

    if (usart_conf == NULL || usart_conf->iface_name == NULL) {
        return CSP_ERR_INVAL;
    }

    csp_log_info("INIT %s: bitrate: %"PRIu32,
                 usart_conf->iface_name, usart_conf->baudrate);


    kiss_context_t * ctx = csp_calloc(1, sizeof(*ctx));
    if (ctx == NULL) {
        return CSP_ERR_NOMEM;
    }

    strlcpy(ctx->name, usart_conf->iface_name, sizeof(ctx->name) - 1);
    ctx->iface.name = ctx->name;
    ctx->iface.driver_data = ctx;
    ctx->iface.interface_data = &ctx->ifdata;
    ctx->ifdata.tx_func = kiss_rtos_driver_tx;
    ctx->csp_kiss_handle_rx_cb = csp_kiss_handle_rx_cb;
    ctx->csp_kiss_tx_frame_cb = csp_kiss_tx_frame_cb;


    int res = csp_kiss_add_interface(&ctx->iface);
    if (res == CSP_ERR_NONE) {
        csp_kiss_init_cb(usart_conf, ctx); //call hardware specific init
    }

    /* Create receive thread */
    if (csp_thread_create(kiss_rx_task, "KISS_RX_THREAD", stack_size, ctx, task_priority,
                          &ctx->rx_thread) != 0) {
        csp_log_error("%s[%s]: pthread_create() failed", __FUNCTION__, ctx->name);

        return CSP_ERR_NOMEM;
    }

    if (return_iface != NULL) {
        *return_iface = &ctx->iface;
    }

    return res;
}
