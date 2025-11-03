#include "definitions.h"
#include "csp_can.h"
#include <csp/interfaces/csp_if_can.h>
#include <csp/csp_debug.h>

uint8_t Mcan0MessageRAM[MCAN0_MESSAGE_RAM_CONFIG_SIZE] __attribute__((aligned (32)))__attribute__(
        (section (".ram_nocache")));

/* Standard identifier id[28:18]*/
#define WRITE_ID(id) (id << 18)
#define READ_ID(id)  (id >> 18)

static uint8_t i = 0;

static uint8_t txBuffer[MCAN0_TX_FIFO_BUFFER_ELEMENT_SIZE];
static uint8_t rxBuffer[MCAN0_RX_FIFO0_SIZE];

static volatile uint16_t received_messages = 0U;
static volatile uint16_t failed_messages = 0U;
static volatile uint16_t CAN_status = 0U;


/* Print Rx Message */
// static void print_message(uint8_t numberOfMessage, MCAN_RX_BUFFER *rxBuf, uint8_t rxBufLen)
// {
//     uint8_t length = 0u;
//     uint8_t msgLength = 0u;
//     uint32_t id = 0u;
//
//     for (uint8_t count = 0u; count < numberOfMessage; count++)
//     {
//         /* Print message to Console */
//         csp_log_protocol(" Rx FIFO0 : New Message Received" );
//         id = rxBuf->xtd ? rxBuf->id : READ_ID(rxBuf->id);
//         msgLength = rxBuf->dlc;
//         length = msgLength;
//         csp_log_protocol("Message - ID : 0x%x Length : 0x%x ", (unsigned int)id, (unsigned int)msgLength);
//         csp_log_protocol("Message : ");
//         while(length > 0)
//         {
//             csp_log_protocol("0x%x ", rxBuf->data[msgLength - length]);
//             length--;
//         }
//         rxBuf += rxBufLen;
//     }
// }

mcan_xidfe_registers_t mcan0ExtFilter[] =
    {
        {
                .MCAN_XIDFE_0 = MCAN_XIDFE_0_EFID1(0x0UL) | MCAN_XIDFE_0_EFEC(1UL),
                .MCAN_XIDFE_1 = MCAN_XIDFE_1_EFID2(0x7fffffffUL) | MCAN_XIDFE_1_EFT(0UL),
        },
    };


void APP_MCAN_RxFifo0Callback(uint8_t numberOfMessage, uintptr_t context)
{

    auto can_context = reinterpret_cast<can_context_t*>(context);
    /* Check MCAN Status */
    CAN_status = MCAN0_ErrorGet();

    if (((CAN_status & MCAN_PSR_LEC_Msk) == MCAN_ERROR_NONE) ||
        ((CAN_status & MCAN_PSR_LEC_Msk) == MCAN_ERROR_LEC_NO_CHANGE)) {

        if (numberOfMessage > 0) {
            //csp_log_protocol("received %d messages", ready_numberOfMessages);
            if(numberOfMessage > MCAN0_RX_FIFO0_SIZE/MCAN0_RX_FIFO0_ELEMENT_SIZE){
                numberOfMessage = MCAN0_RX_FIFO0_SIZE/MCAN0_RX_FIFO0_ELEMENT_SIZE;
                //csp_log_protocol("limited to %d !", ready_numberOfMessages);
            }
            received_messages += numberOfMessage;
            uint16_t msg_idx = 0U;
            while(msg_idx<numberOfMessage) {
                memset(rxBuffer, 0x00, (1 * MCAN0_RX_FIFO0_ELEMENT_SIZE));
                if (MCAN0_MessageReceiveFifo(MCAN_RX_FIFO_0, 1, (MCAN_RX_BUFFER *) rxBuffer) == true) {
                    //cannot by called from ISR
                    //print_message(1, (MCAN_RX_BUFFER *) rxBuffer, MCAN0_RX_FIFO0_ELEMENT_SIZE);

                    auto *rxFrame = (MCAN_RX_BUFFER *) (rxBuffer);
                    /* Call RX callbacsp_can_rx_frameck */
                    CSP_BASE_TYPE task_woken = 0;
                    csp_can_rx(&can_context->iface, rxFrame->xtd ? rxFrame->id : READ_ID(rxFrame->id), rxFrame->data,
                               rxFrame->dlc, &task_woken);
                    msg_idx++;
                } else {
                    failed_messages++;
                    break;
                }
            }
        }
    }
    xTaskResumeFromISR(can_context->rx_thread);  // signal for RTOS task to continue
}

bool csp_can_init(can_context_t *ctx, int bitrate_kbps){
    bool result = true;
    if(!MCAN0_Initialize2(bitrate_kbps)){
        csp_log_error("%s: failed to init MCAN0", __FUNCTION__);
        result = false;
    }
    MCAN0_MessageRAMConfigSet(Mcan0MessageRAM);
    if (!MCAN0_ExtendedFilterElementSet(1u, mcan0ExtFilter)){
        csp_log_error("%s: failed", __FUNCTION__);
        result = false;
    }
    if(ctx != nullptr) {// init can be called without ctx, then the callback is not replaced
        MCAN0_RxFifoCallbackRegister(MCAN_RX_FIFO_0, APP_MCAN_RxFifo0Callback, reinterpret_cast<uintptr_t>(ctx));
    }
    return result;
}

void csp_can_handle_rx(can_context_t *ctx){
    // ctx is NULL, we don't use it, but we could
    if(failed_messages > 0){
        csp_log_error("Failed CAN messages: %d", failed_messages);
        csp_log_error("CAN error status: %d", CAN_status);
    }
    if(received_messages > 0){
        csp_log_protocol("Received CAN messages %d", received_messages);
    }
    failed_messages = 0;
    if(received_messages>0){
        received_messages = 0;
        vTaskDelay(1000); // go sleep to prevent print buffer overflow. spamming too much messages
    }
    vTaskSuspend(nullptr);  // suspend itself
}

bool csp_can_tx_frame(uint32_t id, uint8_t dlc, const uint8_t * data){
    memset(txBuffer, 0x00, MCAN0_TX_FIFO_BUFFER_ELEMENT_SIZE);
    auto *txBfr = (MCAN_TX_BUFFER *)txBuffer;
    txBfr->id = id;
    txBfr->dlc = dlc;
    txBfr->xtd = 1U; // using 29-bit extended ID

    for (i = 0u; i < dlc; i++){
        txBfr->data[i] = data[i];
    }
    return MCAN0_MessageTransmitFifo(1u, txBfr);
}