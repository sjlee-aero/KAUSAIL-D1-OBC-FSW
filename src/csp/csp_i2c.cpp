
#include "definitions.h"
#include "csp_i2c.h"
#include <csp/csp_debug.h>
#include "csp/csp_buffer.h"

namespace csp_i2c{
/* Standard identifier id[28:18]*/
#define WRITE_ID(id) (id << 18)
#define READ_ID(id)  (id >> 18)
#define BUFFER_SIZE 512U

    volatile bool was_addressed = false;
    volatile bool rx_complete = false;
    volatile bool buffer_overflow = false;

    volatile uint8_t buffer_i2c[BUFFER_SIZE];
    volatile uint16_t ptr_buffer_i2c = 0;
    volatile uint8_t event_buff[10];
    volatile uint16_t event_counter = 0;

    volatile uint8_t tx_buffer[BUFFER_SIZE];
    volatile uint16_t tx_buffer_cnt; // data len to sent

    volatile bool master_tx_complete = false;


    bool init(i2c_context_t *ctx, uint16_t bitrate_kbps) {
        bool result = true;

        //initialize as slave
        TWIHS0_MM_Initialize2(false, bitrate_kbps, static_cast<uint16_t>(CSP_NODE_ADDR));

        TWIHS0_MM_CallbackRegister(&TWIHS_event_callback, reinterpret_cast<uintptr_t>(ctx));

        return result;
    }

    void TWIHS_event_callback(TWIHS_MM_TRANSFER_EVENT event, uintptr_t contextHandle) {

        auto i2c_context = reinterpret_cast<i2c_context_t*>(contextHandle);

        uint8_t rxByte;
        event_buff[event_counter] = static_cast<uint8_t>(event == 0U ? 99U : event);
        if (event_counter < 10U) {
            event_counter++;
        }

        switch (event) {
            case TWIHS_MM_TRANSFER_EVENT_ADDR_MATCH:
                if(!rx_complete) {
                    was_addressed = true;
                    rx_complete = false;
                    ptr_buffer_i2c = 0;
                    xTaskResumeFromISR(i2c_context->rx_thread);  // signal for RTOS task to continue
                }
                break;
            case TWIHS_MM_TRANSFER_EVENT_RX_READY:
                if(!rx_complete) {
                    rxByte = TWIHS0_MM_ReadByte();

                    buffer_i2c[ptr_buffer_i2c] = rxByte;
                    if (ptr_buffer_i2c < BUFFER_SIZE - 1U) {
                        ptr_buffer_i2c++;
                    } else {
                        buffer_overflow = true;
                    }
                }
                break;
            case TWIHS_MM_TRANSFER_EVENT_TX_READY:

                break;

            case TWIHS_MM_TRANSFER_EVENT_TRANSMISSION_COMPLETE:
                if(!rx_complete) {
                    TWIHS0_MM_NACKDataPhase(false);
                    rx_complete = true;
                    xTaskResumeFromISR(i2c_context->rx_thread);  // signal for RTOS task to continue
                }
                break;
            case TWIHS_MM_TRANSFER_EVENT_NONE: // called in master mode
                if(!master_tx_complete) {
                    master_tx_complete = true;
                    xTaskResumeFromISR(i2c_context->rx_thread);  // signal for RTOS task to continue
                }
                break;
            default:
                break;
        }

    }

    void handle_rx(i2c_context_t *ctx) {

        //we cannot print logs in ISR so handling here
        if (was_addressed) {
            csp_log_protocol("addressed!");
            was_addressed = false;
        }

        if (buffer_overflow) {
            csp_log_error("I2C buffer overflow");
            buffer_overflow = false;
        }

        if (rx_complete) { // we received EVENT transmission completed
            if(ptr_buffer_i2c > 0U){// and we have data
                csp_log_protocol("Processing received packet");
                uint16_t length = ptr_buffer_i2c;
                auto *i2c_frame = (csp_i2c_frame_t *) csp_buffer_get(length);

                i2c_frame->len = length;
                (void) memcpy((void *) i2c_frame->data, (void *) buffer_i2c, length);

                csp_i2c_rx(&ctx->iface, i2c_frame, nullptr);

            }else{
                csp_log_protocol("Empty data!");

            }
            ptr_buffer_i2c = 0U;
            rx_complete = false;
        }

        if (event_counter > 0U) {
            uint16_t ptr = 0U;
            while (event_counter - 1U >= ptr) {
                //csp_log_protocol("I2C event: %hu", event_buff[ptr]);
                ptr++;
            }
            event_counter = 0U;
        }
        vTaskSuspend(nullptr);  // suspend itself
    }


    bool tx_frame(void *driver_data, csp_i2c_frame_t *frame) {

        bool result = false;
        if (driver_data == nullptr) {
            return false;
        }
        auto * ctx = reinterpret_cast<i2c_context_t *>(driver_data);

        csp_log_protocol("I2C wants to send: %hu", frame->len);
        if (TWIHS0_MM_SwitchToMaster(ctx->address, ctx->bitrate_kbps)) {
            tx_buffer_cnt = (frame->len <= BUFFER_SIZE) ? frame->len : BUFFER_SIZE;
            memcpy((void *) tx_buffer, frame->data, tx_buffer_cnt);


            TWIHS0_MM_Write(frame->dest, const_cast<uint8_t *>(tx_buffer), tx_buffer_cnt);
            uint32_t timeout = 1000U;
            while (!master_tx_complete && timeout > 0U) {
                vTaskDelay(1U);
                timeout--;
            }
            if (timeout == 0U) {
                csp_log_error("timeout master_tx_complete!");
                result = false;
            }else{
                if (!TWIHS0_MM_SwitchToSlave(ctx->address, ctx->bitrate_kbps)) {
                    csp_log_error("I2C - Failed to switch back to slave mode!");
                    result = false;
                }else{
                    csp_buffer_free(frame); // free buffer only if we succeeded
                    result = true;
                }
            }
            master_tx_complete = false;
        }else{
            csp_log_error("I2C failed to switch to Master!");
        }
        return result;
    }
}