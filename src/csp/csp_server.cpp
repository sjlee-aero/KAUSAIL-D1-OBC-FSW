
#include "definitions.h"
#include <csp/csp.h>

#include "sm_cli/task_sm_cli.h"

#include "csp_server.h"

#include "csp/csp_callbacks.h"
#include <csp/drivers/can_freertos.h>

#include "bl_config_struct.h"
#include "globals.h"
#include "tasks.h"

#include "bl_defs.h"
#include "bl_ifc.h"

void csp_iwdg_refresh() {
  #if !defined(DEBUG_GDB)
  WDT_Clear();
  #endif
}

void __attribute__((noreturn)) task_csp_server(void *arg) {
    (void) arg;

    while(!global::init_complete){
        vTaskDelay(pdMS_TO_TICKS(100));
    };
    csp_log_error("Entering %s", __func__);

    csp_conn_t *conn = NULL;
    csp_packet_t *packet = NULL;
    csp_socket_t *socket = csp_socket(0u);
    if (csp_bind(socket, CSP_ANY) != CSP_ERR_NONE){
        csp_log_error("Error binding csp socket!");
        while (true){};
    }
    if (csp_listen(socket, 10u) != CSP_ERR_NONE){
        csp_log_error("Error listening csp socket!");
        while (true){};
    }

    while (true)
    {
        csp_iwdg_refresh();
        conn = csp_accept(socket, 100u);

        // Only continue if a valid connection is present
        if (conn == NULL) {
            continue;
        }

        csp_log_protocol("CSP server connection accept");

        bool conn_should_close = true;
        // Read incoming data
        while ((packet = csp_read(conn, 0u)) != NULL) {
            int port = csp_conn_dport(conn);
            csp_log_protocol("%d",port);
            switch (port) {
                // BL stay
                case BL_DST_PORT:
                    if(packet->data[0] == BL_STAY_CMD_ID) {
                        bl_ifc_set_stay();
                        csp_cb_reboot();
                    } else {
                        LOG_PRINT(LOG_LVL_ERROR, "Unknown BL command ID: %d", packet->data[0]);
                    }
                    break;
            case DT_HK_DST_PORT: // housekeeping data
                {
                    svc_hk(packet, conn);
                } break;
            //SM Command line interface over CSP
            case DT_SM_CLI_DST_PORT:
                {
                    (void)process_CSP_command(conn, packet);
                } break;
            default:
                csp_service_handler(conn, packet);
            }
        }

        if (conn_should_close){
            csp_close(conn);
        }
    }
}

void svc_hk(csp_packet_t *packet, const csp_conn_t* conn) {
    if(!packet || !conn) {
        return;
    }
    //packet->data[0] // this is command ID, not taking into account currently
    const size_t response_len = sizeof(struct DT_HK_resp);

    auto reply_packet = static_cast<csp_packet_t *>(csp_buffer_get(response_len));
    if (reply_packet == nullptr) {
        csp_buffer_free(reply_packet);
    }else {
        //fill in data into response
        DT_HK_resp resp = {0};
        resp.bootCause = static_cast<uint16_t>(RSTC_ResetCauseGet());
        resp.bootCounter  = bl_config.boot_count;
        resp.goCounter = bl_config.go_count;
        resp.temp = global::internal_temp;
        memcpy(reply_packet->data, &resp, response_len);

        reply_packet->length = response_len;

        if (csp_sendto(packet->id.pri,
                       packet->id.src,
                       packet->id.sport,
                       packet->id.dport, 0,
                       reply_packet, 0) < 0) {

            csp_buffer_free(reply_packet);
        }
    }
    // free the original packet, we don't need it anymore
    csp_buffer_free(packet);
}

//these static variables are used for handing over data to CSP_CLI_send(), which gets called by
//executing sm_cli::process_command
static uint32_t csp_data_ptr = 0U;
static csp_conn_t *g_conn = nullptr;
static csp_packet_t *g_packet = nullptr;
/*
     * Function for processing command received by CSP server
     * text must be null terminated
     * */
bool process_CSP_command(csp_conn_t *conn, csp_packet_t *packet) {
    bool result = false;

    // enforce null termination
    packet->data[packet->length] = '\0'; // !this can be done only here, because data packet in this case is +1 size

    csp_data_ptr = 0U; // reset pointer to csp_data
    g_packet = packet;
    g_conn = conn;

    auto text = reinterpret_cast<char*>(g_packet->data);
    uint32_t len = strlen(text);
    if(len <= 0){
        //error
    }else {
        auto *text_copied = reinterpret_cast<char *>(pvPortMalloc(len+1));
        memcpy(text_copied, text, len+1);
        result = sm_cli::process_command(text_copied, &CSP_CLI_send);

        g_packet->length = csp_data_ptr;
        unsigned int flags = csp_conn_get_conn_idout_flags(g_conn);
        flags &= ~CSP_FFRAG;
        csp_conn_set_conn_idout_flags(g_conn, flags);

        int res = csp_send(g_conn, g_packet, 100U);
        if (res == 0) {
            csp_log_error("csp_server - csp_cli - cannot allocate buffer!");
            csp_buffer_free(g_packet);
        }
        // end packet
        vPortFree(text_copied);
    }
    return result;
}


/* This is called from sm_cli::process_command as callback
 * It contains response for CSP command */
void CSP_CLI_send(const char *format, ...){

    size_t csp_data_max_size = csp_buffer_data_size();
    auto str_data = reinterpret_cast<char*>(&g_packet->data[csp_data_ptr]);

    va_list args;
    va_start (args, format);
    uint32_t limit = csp_data_max_size - csp_data_ptr;
    uint32_t real_printed_size = vsnprintf(str_data, limit, format, args);
    va_end(args);
    //watch out! vsnprintf is not returning real copied value, but only what would have been written!
    if(real_printed_size > limit){
        real_printed_size = limit;
        csp_log_error("csp_server - csp_cli - buffer limited!");
    }
    limit = csp_data_max_size - csp_data_ptr - real_printed_size;
    real_printed_size+=snprintf(&str_data[real_printed_size], limit , "\r\n");

    //watch out! vsnprintf is not returning real copied value, but only what would have been written!
    if(real_printed_size > limit){
        real_printed_size = limit;
        csp_log_error("csp_server - csp_cli - buffer limited!");
    }

    csp_data_ptr += real_printed_size;

    // CSP packet size is defined by sp_conf.buffer_data_size  at init task
    // this is always larger or could be equal to the following cli csp packet size
    // this csp packet size is max size of one response packet from SM CLI
    uint64_t sm_cli_max_packet_size = 128U;

    while(csp_data_ptr > sm_cli_max_packet_size){ // shall we fragment?

        auto tmp_packet = reinterpret_cast<csp_packet_t*>(csp_buffer_get(csp_data_max_size));

        if(tmp_packet == nullptr){
            csp_log_error("csp_server - csp_cli - cannot allocate buffer!");
            break;
        }else {
            tmp_packet->id = g_packet->id;
            size_t extra_size = csp_data_ptr - sm_cli_max_packet_size;
            tmp_packet->length = extra_size;

            memcpy(tmp_packet->data, &g_packet->data[sm_cli_max_packet_size], extra_size);

            g_packet->length = sm_cli_max_packet_size; // hand over length

            unsigned int flags = csp_conn_get_conn_idout_flags(g_conn);
            csp_conn_set_conn_idout_flags(g_conn, flags | CSP_FFRAG);
            int res = csp_send(g_conn, g_packet, 100U);
            if (res == 0) {
                csp_log_error("csp_server - csp_cli - cannot allocate buffer!");
                csp_buffer_free(g_packet);
            }
            g_packet = tmp_packet;
            csp_data_ptr = extra_size;
        }
    }
}