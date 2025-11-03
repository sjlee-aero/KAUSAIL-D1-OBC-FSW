/* This file implements device specific hardware dependent code for handling KISS protocol with CSP
 *
 * Zbysek Zapadlik 21.05.2024
 * Spacemanic (c) 2024
 *
 */
#include "csp_kiss.h"
#include "definitions.h"
#include <csp/interfaces/csp_if_kiss.h>
#include <csp/csp_debug.h>

// UART1 - RS422 interface
// USART2 - RS485 interface

#define RX_DATA_BUFFER_SIZE 128U

//RS 485
volatile uint8_t usart2_rx_data_buf[1];

volatile uint16_t usart2_rx_ring_data_push_ptr;
volatile uint16_t usart2_rx_ring_data_pop_ptr;
volatile uint8_t usart2_rx_ring_data_buf[RX_DATA_BUFFER_SIZE];


// RS422
volatile uint8_t uart1_rx_data_buf[1];

volatile uint16_t uart1_rx_ring_data_push_ptr;
volatile uint16_t uart1_rx_ring_data_pop_ptr;
volatile uint8_t uart1_rx_ring_data_buf[RX_DATA_BUFFER_SIZE];


// this function is called in loop from special task
void csp_kiss_UART1_handle_rx(kiss_context_t* ctx){

    USART_ERROR error = UART1_ErrorGet(); // with this read, error is cleared

    // we have to buffer the push pointer - because interrrupt can change its value!
    // so calculations below are consistent
    uint16_t uart1_rx_ring_data_push_ptr_buffered = uart1_rx_ring_data_push_ptr;
    if (error == USART_ERROR_NONE) {
        if(uart1_rx_ring_data_pop_ptr != uart1_rx_ring_data_push_ptr_buffered){ // something to pop up

            // if push ptr is rolled over (at the beginning, meaning before pop ptr), take care of math
            bool push_rolled_over = uart1_rx_ring_data_push_ptr_buffered < uart1_rx_ring_data_pop_ptr;

            uint16_t size_to_pop;
            if(!push_rolled_over){
                //            uart1_rx_ring_data_push_ptr_buffered=10;       uart1_rx_ring_data_pop_ptr=5;     size_to_pop = 5;
                size_to_pop = uart1_rx_ring_data_push_ptr_buffered - uart1_rx_ring_data_pop_ptr;
            }else{
                // scenarios: uart1_rx_ring_data_push_ptr_buffered=0;        uart1_rx_ring_data_pop_ptr=BUF_SIZE; size_to_pop = 1
                //            uart1_rx_ring_data_push_ptr_buffered=BUF_SIZE;    uart1_rx_ring_data_pop_ptr=0;     size_to_pop = 131071 ( 2^17 -1)
                size_to_pop = RX_DATA_BUFFER_SIZE - uart1_rx_ring_data_pop_ptr + uart1_rx_ring_data_push_ptr_buffered;
            }

            // scenario: uart1_rx_ring_data_pop_ptr=125; size_to_pop=3;
            //           resulting: uart1_rx_ring_data_pop_ptr=0
            //
            //           uart1_rx_ring_data_pop_ptr=125; size_to_pop=4; (will send 3 bytes to csp and then 1 byte)
            //           resulting: uart1_rx_ring_data_pop_ptr=0
            if (uart1_rx_ring_data_pop_ptr + size_to_pop > RX_DATA_BUFFER_SIZE) {
                csp_kiss_rx(&ctx->iface, (uint8_t *)&uart1_rx_ring_data_buf[uart1_rx_ring_data_pop_ptr],
                            RX_DATA_BUFFER_SIZE - uart1_rx_ring_data_pop_ptr, NULL); // hand over data to csp
                size_to_pop -= RX_DATA_BUFFER_SIZE - uart1_rx_ring_data_pop_ptr;
                uart1_rx_ring_data_pop_ptr = 0u;
                if (size_to_pop > 0) { // ensure check, but will never happen
                    csp_kiss_rx(&ctx->iface, (uint8_t *)&uart1_rx_ring_data_buf[uart1_rx_ring_data_pop_ptr], size_to_pop,
                                NULL); // hand over data to csp
                }
                uart1_rx_ring_data_pop_ptr = size_to_pop;
            }else{
                csp_kiss_rx(&ctx->iface, (uint8_t *)&uart1_rx_ring_data_buf[uart1_rx_ring_data_pop_ptr] , size_to_pop, NULL); // hand over data to csp
                uart1_rx_ring_data_pop_ptr += size_to_pop;
                if (uart1_rx_ring_data_pop_ptr == RX_DATA_BUFFER_SIZE){
                    uart1_rx_ring_data_pop_ptr = 0u;
                }
            }
        }else{
            vTaskSuspend(nullptr);   // nothing to receive, go sleep
        }
    }else{
        if(error == USART_ERROR_OVERRUN){
            csp_log_error("KISS USART overrun error");
        }else if(error == USART_ERROR_PARITY){
            csp_log_error("KISS USART parity error");
        }else if(error == USART_ERROR_FRAMING){
            csp_log_error("KISS USART overrun error");
        }else{
            csp_log_error("KISS USART unknown error");
        }
    }
}
// this function is called in loop from special task
void csp_kiss_USART2_handle_rx(kiss_context_t* ctx){

    USART_ERROR error = USART2_ErrorGet(); // with this read, error is cleared

    // we have to buffer the push pointer - because interrrupt can change its value!
    // so calculations below are consistent
    uint16_t usart2_rx_ring_data_push_ptr_buffered = usart2_rx_ring_data_push_ptr;
    if (error == USART_ERROR_NONE) {
        //pop=push - nothing to pop
        //pop-1=push - 1byte to pop
        //pop=push-1 - whole buffer to pop (RX_DATA_BUFFER_SIZE)
        //push cannot be bigger than pop+1
        //you cannot pop if push=pop

        if(usart2_rx_ring_data_pop_ptr != usart2_rx_ring_data_push_ptr_buffered){ // something to pop up

            // if push ptr is rolled over (at the beginning, meaning before pop ptr), take care of math
            bool push_rolled_over = usart2_rx_ring_data_push_ptr_buffered < usart2_rx_ring_data_pop_ptr;

            uint16_t size_to_pop = 0U;
            if(!push_rolled_over){
                //            usart2_rx_ring_data_push_ptr_buffered=10;       usart2_rx_ring_data_pop_ptr=5;     size_to_pop = 5;
                //            usart2_rx_ring_data_push_ptr_buffered=BUF_SIZE-1;    usart2_rx_ring_data_pop_ptr=0;     size_to_pop = BUFF_SIZE-1
                size_to_pop = usart2_rx_ring_data_push_ptr_buffered - usart2_rx_ring_data_pop_ptr;
            }else{
                // scenarios: usart2_rx_ring_data_push_ptr_buffered=0;        usart2_rx_ring_data_pop_ptr=BUF_SIZE-1; size_to_pop = 1
                //
                size_to_pop = RX_DATA_BUFFER_SIZE - usart2_rx_ring_data_pop_ptr + usart2_rx_ring_data_push_ptr_buffered;
            }
            if (size_to_pop > RX_DATA_BUFFER_SIZE){
                size_to_pop = 0U;
                csp_log_error("KISS USART size calc error");
            }else {

                // scenario: usart2_rx_ring_data_pop_ptr=125; size_to_pop=3;
                //           resulting: usart2_rx_ring_data_pop_ptr=0
                //
                //           usart2_rx_ring_data_pop_ptr=125; size_to_pop=4; (will send 3 bytes to csp and then 1 byte)
                //           resulting: usart2_rx_ring_data_pop_ptr=1
                if (usart2_rx_ring_data_pop_ptr + size_to_pop >= RX_DATA_BUFFER_SIZE) {
                    csp_kiss_rx(&ctx->iface, (uint8_t *) &usart2_rx_ring_data_buf[usart2_rx_ring_data_pop_ptr],
                                RX_DATA_BUFFER_SIZE - usart2_rx_ring_data_pop_ptr, NULL); // hand over data to csp
                    size_to_pop -= RX_DATA_BUFFER_SIZE - usart2_rx_ring_data_pop_ptr;
                    usart2_rx_ring_data_pop_ptr = 0U;
                    if (size_to_pop > 0U) { // ensure check, but will never happen
                        csp_kiss_rx(&ctx->iface, (uint8_t *) &usart2_rx_ring_data_buf[usart2_rx_ring_data_pop_ptr],
                                    size_to_pop,
                                    nullptr); // hand over data to csp
                    } else {
                        size_to_pop = 0U;
                    }
                    usart2_rx_ring_data_pop_ptr = size_to_pop;
                    if (usart2_rx_ring_data_pop_ptr >= RX_DATA_BUFFER_SIZE) {
                        usart2_rx_ring_data_pop_ptr = 0U;
                    }
                } else {
                    csp_kiss_rx(&ctx->iface, (uint8_t *) &usart2_rx_ring_data_buf[usart2_rx_ring_data_pop_ptr],
                                size_to_pop, NULL); // hand over data to csp
                    usart2_rx_ring_data_pop_ptr += size_to_pop;
                    if (usart2_rx_ring_data_pop_ptr >= RX_DATA_BUFFER_SIZE) {
                        usart2_rx_ring_data_pop_ptr = 0U;
                    }
                }
            }
        }else{
            vTaskSuspend(nullptr);   // nothing to receive, go sleep
        }
    }else{
        if(error == USART_ERROR_OVERRUN){
            csp_log_error("KISS USART overrun error");
        }else if(error == USART_ERROR_PARITY){
            csp_log_error("KISS USART parity error");
        }else if(error == USART_ERROR_FRAMING){
            csp_log_error("KISS USART overrun error");
        }else{
            csp_log_error("KISS USART unknown error");
        }
    }
}

//called form ISR - from peripheral library
// we are changing here just usart2_rx_ring_data_push_ptr, so there is no collision with the reading mechanism
void csp_kiss_USART2_rx_callback(uintptr_t ctx){
    if (USART2_Read((void*)usart2_rx_data_buf, 1U)) {
        // check if the queue is not full, if it is, do not add more to queue
        // a.k.a. "push is just 1 position before pop" = full queue
        if((usart2_rx_ring_data_pop_ptr !=0 && usart2_rx_ring_data_push_ptr != usart2_rx_ring_data_pop_ptr-1U)||
                (usart2_rx_ring_data_pop_ptr ==0 && usart2_rx_ring_data_push_ptr != RX_DATA_BUFFER_SIZE-1U)
        ) {
            usart2_rx_ring_data_buf[usart2_rx_ring_data_push_ptr] = usart2_rx_data_buf[0];

            usart2_rx_ring_data_push_ptr += 1U;
            if (usart2_rx_ring_data_push_ptr >= RX_DATA_BUFFER_SIZE) {
                usart2_rx_ring_data_push_ptr = 0U;
            }
        }

        auto kiss_context = reinterpret_cast<kiss_context_t *>(ctx);
        xTaskResumeFromISR(kiss_context->rx_thread);  // signal for RTOS task to continue
    }
}
/**
 * Method called at the init phase and at the parameter change
 * **/

void csp_kiss_USART2_open(csp_usart_conf_t* conf, kiss_context_t *ctx) {
    /* The USART interface is already initialized by harmony SYS_Initialize()*/


    if(!USART2_ChangeBaudRate(conf->baudrate)) {
        csp_log_error("KISS USART - error setting baudrate!");
    }
    usart2_rx_ring_data_push_ptr = 0U;
    usart2_rx_ring_data_pop_ptr = 0U;
    USART2_ReadCallbackRegister(&csp_kiss_USART2_rx_callback, reinterpret_cast<uintptr_t>(ctx));
    if (!USART2_Read((void*)usart2_rx_data_buf, 1U)){
        csp_log_error("KISS USART - error starting read");
    }
}


/**
 *  Method called when csp lib wants to send data - this is hardware dependant
 * **/
int csp_kiss_USART2_tx_frame(void *driver_data, const uint8_t * data, size_t len){
    int result = CSP_ERR_NONE;
    if(!USART2_Write((void*)data, len)){
        result = CSP_ERR_BUSY;
    }
    while(USART2_WriteIsBusy()){};
    return result;
}

//called form ISR - from peripheral library
void csp_kiss_UART1_rx_callback(uintptr_t ctx){
    if (UART1_Read((void*)uart1_rx_data_buf, 1U)) {
        // check if the queue is not full, if it is, do not add more to queue
        // a.k.a. "push is just 1 position before pop" = full queue
        if((uart1_rx_ring_data_pop_ptr !=0 && uart1_rx_ring_data_push_ptr != uart1_rx_ring_data_pop_ptr-1U)||
                (uart1_rx_ring_data_pop_ptr ==0 && uart1_rx_ring_data_push_ptr != RX_DATA_BUFFER_SIZE-1U)
                ) {
            uart1_rx_ring_data_buf[uart1_rx_ring_data_push_ptr] = uart1_rx_data_buf[0];

            uart1_rx_ring_data_push_ptr += 1U;
            if (uart1_rx_ring_data_push_ptr >= RX_DATA_BUFFER_SIZE) {
                uart1_rx_ring_data_push_ptr = 0U;
            }
        }
        auto kiss_context = reinterpret_cast<kiss_context_t *>(ctx);
        xTaskResumeFromISR(kiss_context->rx_thread);  // signal for RTOS task to continue
    }
}
/**
 * Method called at the init phase and at the parameter change
 * **/

void csp_kiss_UART1_open(csp_usart_conf_t* conf, kiss_context_t *ctx) {
    /* The USART interface is already initialized by harmony SYS_Initialize()*/

    if(!UART1_ChangeBaudRate(conf->baudrate)) {
        csp_log_error("KISS USART - error setting baudrate!");
    }
    uart1_rx_ring_data_push_ptr = 0U;
    uart1_rx_ring_data_pop_ptr = 0U;
    UART1_ReadCallbackRegister(&csp_kiss_UART1_rx_callback, reinterpret_cast<uintptr_t>(ctx));
    if (!UART1_Read((void*)uart1_rx_data_buf, 1U)){
        csp_log_error("KISS USART - error starting read");
    }
}


/**
 *  Method called when csp lib wants to send data - this is hardware dependant
 * **/
int csp_kiss_UART1_tx_frame(void *driver_data, const uint8_t * data, size_t len){
    int result = CSP_ERR_NONE;
    if(!UART1_Write((void*)data, len)){
        result = CSP_ERR_BUSY;
    }
    while(UART1_WriteIsBusy()){};
    return result;
}