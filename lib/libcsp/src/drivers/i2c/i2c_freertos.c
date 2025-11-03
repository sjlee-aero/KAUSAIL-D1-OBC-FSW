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

#include <csp/drivers/i2c_freertos.h>
#include <stdlib.h>
#include <csp/csp.h>

static void (*csp_i2c_handle_rx_callback)(i2c_context_t *ctx)  = NULL;
static bool (*csp_i2c_tx_frame_callback)(void * driver_data, csp_i2c_frame_t * frame)  = NULL;

static void i2c_free(i2c_context_t * ctx) {

	if (ctx != NULL) {
		if (ctx->socket >= 0) {
			//close(ctx->socket);
		}
		free(ctx);
	}
}


CSP_DEFINE_TASK(i2c_rx_task){
    i2c_context_t * ctx = param;
	if (ctx == NULL) {
		csp_log_error("I2C rx task - context is NULL!");
	}else {
		while ( true ) {
			csp_i2c_handle_rx_callback(ctx);
		}
	}
	/* We should never reach this point */
    csp_thread_exit();
}

//called when CSP lib wants to send frame
static int csp_i2c_tx_frame(void * driver_data, csp_i2c_frame_t * frame)
{
	if (frame == NULL) {
		return CSP_ERR_INVAL;
	}

    i2c_context_t * ctx = driver_data;
    csp_log_protocol("Transmitting Message - destination: %d num_of_bytes: %d", frame->dest, frame->len);

    if (csp_i2c_tx_frame_callback(ctx, frame))
    {
        csp_log_protocol("Success \r\n");
    }
    else
    {
        csp_log_warn("%s[%s]: write() failed", __FUNCTION__, ctx->name);
    }

	return CSP_ERR_NONE;
}


int csp_i2c_freertos_open_and_add_interface(bool (*csp_i2c_init_cb)(i2c_context_t * ctx, uint16_t bitrate_kbps),
                                            bool (*csp_i2c_tx_frame_cb)(void * driver_data, csp_i2c_frame_t * frame),
                                            void (*csp_i2c_handle_rx_cb)(i2c_context_t * ctx), const char * device,
                                            const char * ifname, uint16_t address, uint16_t bitrate_kbps,
                                            const uint16_t stack_size, const uint8_t task_priority,
                                            csp_iface_t ** return_iface)
{
	if (ifname == NULL) {
		ifname = CSP_IF_I2C_DEFAULT_NAME;
	}

	csp_log_info("INIT %s: device: [%s], bitrate: %d",
			ifname, device, bitrate_kbps);

    csp_i2c_handle_rx_callback = csp_i2c_handle_rx_cb; // hand over callbacks
    csp_i2c_tx_frame_callback =  csp_i2c_tx_frame_cb;

	i2c_context_t * ctx = calloc(1, sizeof(*ctx));
	if (ctx == NULL) {
		return CSP_ERR_NOMEM;
	}
	ctx->socket = -1;

	strncpy(ctx->name, ifname, sizeof(ctx->name) - 1);
	ctx->iface.name = ctx->name;
	ctx->iface.interface_data = &ctx->ifdata;
	ctx->iface.driver_data = ctx;
	ctx->ifdata.tx_func = csp_i2c_tx_frame;
	ctx->bitrate_kbps = bitrate_kbps;
	ctx->address = address;

    csp_i2c_init_cb(ctx, bitrate_kbps); //call hardware specific init

	/* Add interface to CSP */
    int res = csp_i2c_add_interface(&ctx->iface);
	if (res != CSP_ERR_NONE) {
		csp_log_error("%s[%s]: csp_i2c_add_interface() failed, error: %d", __FUNCTION__, ctx->name, res);
        i2c_free(ctx);
		return res;
	}
	/* Create receive thread */
	if (csp_thread_create(i2c_rx_task, "I2C_RX_THREAD", stack_size, ctx, task_priority,
                          &ctx->rx_thread) != 0) {
		csp_log_error("%s[%s]: pthread_create() failed", __FUNCTION__, ctx->name);
		//socketi2c_free(ctx); // we already added it to CSP (no way to remove it)
		return CSP_ERR_NOMEM;
	}

	if (return_iface) {
		*return_iface = &ctx->iface;
	}

	return CSP_ERR_NONE;
}

int csp_i2c_freertos_stop(csp_iface_t *iface)
{
	i2c_context_t * ctx = iface->driver_data;
	(void)ctx;
    csp_thread_exit();
	/*int error = pthread_cancel(ctx->rx_thread);
	if (error != 0) {
		csp_log_error("%s[%s]: pthread_cancel() failed, error: %s", __FUNCTION__, ctx->name, strerror(errno));
		return CSP_ERR_DRIVER;
	}
	error = pthread_join(ctx->rx_thread, NULL);
	if (error != 0) {
		csp_log_error("%s[%s]: pthread_join() failed, error: %s", __FUNCTION__, ctx->name, strerror(errno));
		return CSP_ERR_DRIVER;
	}
        socketi2c_free(ctx);*/
	return CSP_ERR_NONE;
}
