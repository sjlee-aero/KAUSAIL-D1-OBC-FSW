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

#ifndef LIB_CSP_INCLUDE_CSP_DRIVERS_I2C_FREERTOS_H_
#define LIB_CSP_INCLUDE_CSP_DRIVERS_I2C_FREERTOS_H_

/**
   @file

   I2C driver for FREERTOS.

*/

#include <csp/interfaces/csp_if_i2c.h>
#include <sys/types.h>
#include "csp/arch/csp_thread.h"

#ifdef __cplusplus
extern "C" {
#endif

// I2C interface data, state, etc.
typedef struct {
    char name[CSP_IFLIST_NAME_MAX + 1];
    csp_iface_t iface;
    csp_i2c_interface_data_t ifdata;
    csp_thread_handle_t rx_thread;
    int socket;
    uint16_t bitrate_kbps;
    uint16_t address;
    void *driver_handle; // pointer to driver handle
} i2c_context_t;

/**
   Init I2C driver and add CSP interface.
   @param[in] csp_i2c_init_cb callback to hardware specific init function
   @param[in] csp_i2c_tx_frame_cb callback to hardware specific rx function
   @param[in] csp_i2c_handle_rx_cb callback to hardware specific rx function - called in loop. Code in the function can
   block
   @param[in] device I2C device name
   @param[in] ifname CSP interface name, use #CSP_IF_I2C_DEFAULT_NAME for default name.
   @param[in] bitrate if different from 0, it will be attempted to change the bitrate on the I2C device
   @param[in] promisc if \a true, receive all I2C frames. If \a false a filter is set on the I2C device, using csp_get_address().
   @param[out] return_iface the added interface.
   @return The added interface, or NULL in case of failure.
*/
int csp_i2c_freertos_open_and_add_interface(bool (*csp_i2c_init_cb)(i2c_context_t * ctx, uint16_t bitrate_kbps),
                                            bool (*csp_i2c_tx_frame_cb)(void * driver_data, csp_i2c_frame_t * frame),
                                            void (*csp_i2c_handle_rx_cb)(i2c_context_t * ctx),  const char * device,
                                            const char * ifname, uint16_t address, uint16_t bitrate_kbps,
                                            uint16_t stack_size, uint8_t task_priority, csp_iface_t ** return_iface);

/**
   Initialize i2c and add CSP interface.

   @deprecated version 1.6, use csp_i2c_freertos_open_and_add_interface()
   @param[in] device I2C device name
   @param[in] bitrate if different from 0, it will be attempted to change the bitrate on the I2C device
   @param[in] promisc if \a true, receive all I2C frames. If \a false a filter is set on the I2C device, using csp_get_address().
   @return The added interface, or NULL in case of failure.
*/
csp_iface_t * csp_i2c_freertos_init(const char * device, int bitrate, bool promisc);

/**
   Stop the Rx thread and free resources (testing).

   @note This will invalidate CSP, because an interface can't be removed. This is primarily for testing.

   @param[in] iface interface to stop.
   @return #CSP_ERR_NONE on success, otherwise an error code.
*/
int csp_i2c_freertos_stop(csp_iface_t * iface);







#ifdef __cplusplus
}
#endif
#endif
