/*
Cubesat Space Protocol - A small network-layer protocol designed for Cubesats
Copyright (C) 2012 GomSpace ApS (http://www.gomspace.com)
Copyright (C) 2012 AAUSAT3 Project (http://aausat3.space.aau.dk)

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

#ifndef CSP_DRIVERS_USART_FREERTOS_H
#define CSP_DRIVERS_USART_FREERTOS_H
/**
   @file

   USART driver.

   @note This interface implementation only support ONE open UART connection.
*/

#include <csp/interfaces/csp_if_kiss.h>
#include "csp/arch/csp_thread.h"
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
   OS file handle.
*/
#if (CSP_WINDOWS)
    typedef HANDLE csp_usart_fd_t;
#else
    typedef int csp_usart_fd_t;
#endif

/**
   Usart configuration.
   @see csp_usart_open()
*/
typedef struct csp_usart_conf {
    //! USART device.
    const char *iface_name;
    //! bits per second.
    uint32_t baudrate;
    //! Number of data bits.
    uint8_t databits;
    //! Number of stop bits.
    uint8_t stopbits;
    //! Parity setting.
    uint8_t paritysetting;
    //! Enable parity checking (Windows only).
    uint8_t checkparity;
} csp_usart_conf_t;

typedef struct {
    char name[CSP_IFLIST_NAME_MAX + 1];
    csp_iface_t iface;
    csp_kiss_interface_data_t ifdata;
    csp_usart_fd_t fd;
    csp_thread_handle_t rx_thread;
    int (*csp_kiss_tx_frame_cb)(); // function to call to send data
    void (*csp_kiss_handle_rx_cb)(); // function to call from rx_thread
} kiss_context_t;



/**
   Callback type definitions
*/
typedef void (*csp_rtos_kiss_driver_init_t)(csp_usart_conf_t* config, kiss_context_t *ctx);

typedef void (*csp_rtos_kiss_driver_handle_rx_t)(kiss_context_t* ctx);

typedef int (*csp_rtos_kiss_driver_tx_t)(void *driver_data, const uint8_t * data, size_t len);

/**
   Opens UART device and add KISS interface.

   This is a convience function for opening an UART device and adding it as an interface with a given name.

   @note On read failures, exit() will be called - terminating the process.

   @param[in] conf UART configuration.
   @param[in] csp_kiss_init_cb callback for init function, will be called at init phase.
   @param[in] csp_kiss_tx_frame_cb callback for sending frames, called when CSP wants to send a frame
   @param[in] csp_kiss_handle_rx_cb callback that is periodically called from dedicated task
   @param[in] conf configuration structure
   @param[in] stack_size size of the stack for RTOS task
   @param[in] task_priority priority of the RTOS task
   @param[out] return_iface the added interface.
   @return #CSP_ERR_NONE on success, otherwise an error code.
*/
int csp_rtos_usart_open_and_add_kiss_interface(csp_rtos_kiss_driver_init_t csp_kiss_init_cb,
                                               csp_rtos_kiss_driver_tx_t csp_kiss_tx_frame_cb,
                                               csp_rtos_kiss_driver_handle_rx_t csp_kiss_handle_rx_cb,
                                               const csp_usart_conf_t *conf, uint16_t stack_size,
                                               uint8_t task_priority, csp_iface_t ** return_iface);

#ifdef __cplusplus
}
#endif
#endif
