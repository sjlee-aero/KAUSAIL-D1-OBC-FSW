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

#ifndef LIB_CSP_INCLUDE_CSP_DRIVERS_CAN_FREERTOS_H_
#define LIB_CSP_INCLUDE_CSP_DRIVERS_CAN_FREERTOS_H_

/**
   @file

   CAN driver for FREERTOS.

*/

#include <csp/interfaces/csp_if_can.h>
#include <sys/types.h>
#include "csp/arch/csp_thread.h"


#ifdef __cplusplus
extern "C" {
#endif

// CAN interface data, state, etc.
typedef struct {
    char name[CSP_IFLIST_NAME_MAX + 1];
    csp_iface_t iface;
    csp_can_interface_data_t ifdata;
    csp_thread_handle_t rx_thread;
    int socket;
} can_context_t;

/**
   Open CAN socket and add CSP interface.
   @param[in] csp_can_init_cb callback to hardware specific init function
   @param[in] csp_can_handle_rx_cb callback to hardware specific rx function - called in loop. Code in the function can
   block
   @param[in] csp_can_tx_frame_cb callback to hardware specific rx function
   @param[in] device CAN device name
   @param[in] ifname CSP interface name, use #CSP_IF_CAN_DEFAULT_NAME for default name.
   @param[in] bitrate if different from 0, it will be attempted to change the bitrate on the CAN device
   @param[in] promisc if \a true, receive all CAN frames. If \a false a filter is set on the CAN device, using csp_get_address().
   @param[in] stack_size size of allocated stack for CAN task
   @param[in] task_priority priority of the CAN task

   @param[out] return_iface the added interface.
   @return The added interface, or NULL in case of failure.
*/
int csp_can_freertos_open_and_add_interface(bool (*csp_can_init_cb)(can_context_t *ctx, int bitrate_kbps),
                                            bool (*csp_can_tx_frame_cb)(uint32_t id, uint8_t dlc, const uint8_t * data ),
                                            void (*csp_can_handle_rx_cb)(can_context_t *ctx),  const char * device,
                                            const char * ifname, uint16_t bitrate, bool promisc,
                                            uint16_t stack_size, uint8_t task_priority,
                                            csp_iface_t ** return_iface);

/**
   Initialize socketcan and add CSP interface.

   @deprecated version 1.6, use csp_can_socketcan_open_and_add_interface()
   @param[in] device CAN device name
   @param[in] bitrate if different from 0, it will be attempted to change the bitrate on the CAN device
   @param[in] promisc if \a true, receive all CAN frames. If \a false a filter is set on the CAN device, using csp_get_address().
   @return The added interface, or NULL in case of failure.
*/
csp_iface_t * csp_can_freertos_init(const char * device, int bitrate, bool promisc);

/**
   Stop the Rx thread and free resources (testing).

   @note This will invalidate CSP, because an interface can't be removed. This is primarily for testing.

   @param[in] iface interface to stop.
   @return #CSP_ERR_NONE on success, otherwise an error code.
*/
int csp_can_freertos_stop(csp_iface_t * iface);



#ifdef __cplusplus
}
#endif
#endif
