/*
Cubesat Space Protocol - A small network-layer protocol designed for Cubesats
Copyright (C) 2024 Spacemanic s.r.o. (http://www.spacemanic.com)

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

#include <csp/drivers/can_freertos.h>
#include <stdlib.h>
#include <csp/csp.h>

static void (*csp_can_handle_rx_callback)(can_context_t *ctx)  = NULL;
static bool (*csp_can_tx_frame_callback)(uint32_t id, uint8_t dlc, const uint8_t * data )  = NULL;

static void can_free(can_context_t * ctx) {

	if (ctx) {
		if (ctx->socket >= 0) {
			//close(ctx->socket);
		}
		free(ctx);
	}
}


CSP_DEFINE_TASK(can_rx_task){
	while ( true ) {
		csp_can_handle_rx_callback(NULL);
	}
	/* We should never reach this point */
    csp_thread_exit();
}

//called when CSP lib wants to send frame
static int csp_can_tx_frame(void * driver_data, uint32_t id, const uint8_t * data, uint8_t dlc)
{
	if (dlc > 8) {
		return CSP_ERR_INVAL;
	}

    can_context_t * ctx = driver_data;
    csp_log_protocol("Transmitting Message - ID: 0x%04lx DLC: 0x%02x ", id, dlc);

    if (!csp_can_tx_frame_callback(id, dlc, data))
    {
        csp_log_warn("%s[%s]: write() failed", __FUNCTION__, ctx->name);
    }

	return CSP_ERR_NONE;
}


int csp_can_freertos_open_and_add_interface(bool (*csp_can_init_cb)(can_context_t *ctx, int bitrate_kbps),
                                            bool (*csp_can_tx_frame_cb)(uint32_t id, uint8_t dlc, const uint8_t * data),
                                            void (*csp_can_handle_rx_cb)(can_context_t *ctx), const char * device,
                                            const char * ifname, uint16_t bitrate_kbps, bool promisc,
                                            const uint16_t stack_size,const uint8_t task_priority,
                                            csp_iface_t ** return_iface)
{
	if (ifname == NULL) {
		ifname = CSP_IF_CAN_DEFAULT_NAME;
	}

	csp_log_info("INIT %s: device: [%s], bitrate: %d, promisc: %d",
			ifname, device, bitrate_kbps, promisc);

    csp_can_handle_rx_callback = csp_can_handle_rx_cb; // hand over callbacks
    csp_can_tx_frame_callback =  csp_can_tx_frame_cb;

	can_context_t * ctx = calloc(1, sizeof(*ctx));
	if (ctx == NULL) {
		return CSP_ERR_NOMEM;
	}
	ctx->socket = -1;

    strlcpy(ctx->name, ifname, sizeof(ctx->name) - 1);
	ctx->iface.name = ctx->name;
	ctx->iface.interface_data = &ctx->ifdata;
	ctx->iface.driver_data = ctx;
	ctx->ifdata.tx_func = csp_can_tx_frame;

    csp_can_init_cb(ctx, bitrate_kbps); //call hardware specific init

	/* Add interface to CSP */
    int res = csp_can_add_interface(&ctx->iface);
	if (res != CSP_ERR_NONE) {
		csp_log_error("%s[%s]: csp_can_add_interface() failed, error: %d", __FUNCTION__, ctx->name, res);
        can_free(ctx);
		return res;
	}
	/* Create receive thread */
	if (csp_thread_create(can_rx_task, "CAN_RX_THREAD", stack_size, NULL, task_priority,
                          &ctx->rx_thread) != 0) {
		csp_log_error("%s[%s]: pthread_create() failed", __FUNCTION__, ctx->name);
		//socketcan_free(ctx); // we already added it to CSP (no way to remove it)
		return CSP_ERR_NOMEM;
	}

	if (return_iface) {
		*return_iface = &ctx->iface;
	}

	return CSP_ERR_NONE;
}

