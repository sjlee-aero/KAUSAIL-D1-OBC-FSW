//
// Created by zz on 17.6.24.
//
#include "commands/sm_cli_commands.h"
#include "definitions.h"
#include "task_sm_cli.h"
#include "argtable3.h"
#include "csp/csp.h"
#include <csp/arch/csp_time.h>
#include "globals.h"

namespace sm_cli {
    static const char *COMMAND_NAME = "ping";
#ifndef STR
#define STR_HELPER(x) #x
#define STR(x) STR_HELPER(x)
#endif

    void
    sm_cli_ping_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {

        static uint16_t CONSOLE_CSP_DEF_TIMEOUT_MS = 1000;
        char desc[200];
        snprintf(desc, 200, "timeout in ms (default %d)", CONSOLE_CSP_DEF_TIMEOUT_MS);
        static const char *description = "Command for testing connectivity";
        struct arg_int *arg_address = arg_int0(NULL, NULL, "address", "csp node address to ping");
        struct arg_int *arg_timeout = arg_int0("t", "timeout", "<ms>", desc);
        struct arg_int *arg_size = arg_int0("s", "size", "<bytes>", "payload size (default 1)");
        struct arg_int *arg_period = arg_int0("p", "period", "<ms>", "period between pings");
        struct arg_int *arg_count = arg_int0("n", "number of pings", "<bytes>", "max ping count (default is infinite)");
        struct arg_lit *opt_r = arg_lit0("r", NULL, "use RDP");
        struct arg_lit *opt_x = arg_lit0("x", NULL, "use XTEA");
        struct arg_lit *opt_h = arg_lit0("H", NULL, "use HMAC");
        struct arg_lit *opt_c = arg_lit0("c", NULL, "use CRC32");

        struct arg_end *end = arg_end(5);

        void *argtable[] = {arg_address, arg_timeout, arg_size, arg_period, arg_count, opt_r, opt_x, opt_h, opt_c, end};

        int nerrors;

        /* verify the argtable[] entries were allocated sucessfully */
        if (arg_nullcheck(argtable) != 0) {
            /* NULL entries were detected, some allocations must have failed */
            sm_cli_tx_cb("insufficient memory\n");
        } else {
            if (only_print_help) {
                print_command_help(COMMAND_NAME, verbose_help, description, argtable, sm_cli_tx_cb);
            } else {
                /* Parse the command line as defined by argtable[] */
                nerrors = arg_parse(argc, argv, argtable);
                /* If the parser returned any errors then display them and exit */
                if (nerrors > 0) {
                    const uint32_t out_buffer_size = 1000U;
                    char out_buffer[out_buffer_size];
                    /* Display the error details contained in the arg_end struct.*/
                    arg_print_errors_to_buf(out_buffer, out_buffer_size, end, COMMAND_NAME);
                    sm_cli_tx_cb("%s", out_buffer);
                } else if (arg_address->count > 0) {
                    uint16_t timeout = CONSOLE_CSP_DEF_TIMEOUT_MS;
                    if (arg_timeout->count > 0) {
                        timeout = arg_timeout->ival[0];
                    }
                    uint16_t size = 1U;
                    if (arg_size->count > 0) {
                        size = arg_size->ival[0];
                    }

                    uint32_t options = CSP_O_NONE;
                    if (opt_r->count > 0) { options |= CSP_O_RDP; }
                    if (opt_x->count > 0) { options |= CSP_O_XTEA; }
                    if (opt_h->count > 0) { options |= CSP_O_HMAC; }
                    if (opt_c->count > 0) { options |= CSP_O_CRC32; }

                    bool period_pinging = false;
                    bool endless_run = false;
                    uint32_t repeat_cnt = 1U;
                    uint32_t period = 0U;

                    if (arg_period->count > 0) {
                        period = arg_period->ival[0];
                        period_pinging = true;
                        endless_run = true;
                    }
                    if (arg_count->count > 0) {
                        repeat_cnt = arg_count->ival[0];
                        period_pinging = true;
                        endless_run = false;
                    }

                    sm_cli_tx_cb("Ping node %d, timeout %u ms, size %u B: ", arg_address->ival[0], timeout, size);

                    uint32_t total_start_time = csp_get_ms();
                    uint32_t ping_start_time, ping_duration, total_elapsed, ms_to_wait;

                    uint32_t ping_count = 0U;
                    uint32_t lost_count = 0U;

                    while (endless_run || repeat_cnt-- > 0) {

                        ping_start_time = csp_get_ms();

                        int ping_time = csp_ping(arg_address->ival[0], timeout, size, options);

                        if (ping_time < 0) {
                            sm_cli_tx_cb("Timeout");
                            lost_count++;
                        } else if (ping_time <= 1) {
                            sm_cli_tx_cb("Reply in <1 tick");
                        } else {
                            sm_cli_tx_cb("Reply in %u ms", (unsigned int) ping_time);
                        }

                        ping_duration = csp_get_ms() - ping_start_time;
                        if (period > 0U && period > ping_duration) {
                            ms_to_wait = period - ping_duration;
                            if (ms_to_wait < 1) {
                                ms_to_wait = 1;
                            }
                            vTaskDelay(pdMS_TO_TICKS(ms_to_wait));
                        } else {
                            // but always wait at least 1mS to keep other tasks running
                            vTaskDelay(pdMS_TO_TICKS(1));
                        }
                        ping_count++;

                        //TODO: check if it is not called through CSP remote console
                        if (period_pinging && UART0_ErrorGet() == USART_ERROR_NONE) { // check for user interrupt
                            char recv_char;
                            if (UART0_Read(reinterpret_cast<uint8_t *>(&recv_char), 1U) == 1U) {
                                if (recv_char == 3U || recv_char == 13U || recv_char == 32U) { // Ctrl+C, \r and space
                                    sm_cli_tx_cb("User interrupt");
                                    break;
                                }
                            }
                        }
                    }
                    total_elapsed = csp_get_ms() - total_start_time;


                    if (period_pinging) {
                        const uint32_t ok_count = ping_count - lost_count;
                        const uint64_t raw_bytes = size * ok_count;
                        const uint32_t bps = (raw_bytes * 1000U) / total_elapsed;

                        sm_cli_tx_cb("Periodic pinging ended.\r\n"
                                     "--- Results ---\r\n"
                                     "Pings sent: %d\r\n"
                                     "Timeouts: %d (loss %d%%)\r\n"
                                     "Data rate: %d B/s (one line)\r\n",
                                     (int) ping_count,
                                     (int) lost_count, (int) (100.0f * ((float) lost_count / (float) ping_count)),
                                     bps);
                    }
                } else {
                    sm_cli_tx_cb("Missing address to ping!");
                }
            }
        }

        /* deallocate each non-null entry in argtable[] */
        arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    }
}