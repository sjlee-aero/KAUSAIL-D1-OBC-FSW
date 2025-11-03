//
// Created by zz on 17.6.24.
//
#include "commands/sm_cli_commands.h"
#include "definitions.h"
#include "task_sm_cli.h"
#include "argtable3.h"
#include "csp/csp.h"
#include "csp/csp_cmp.h"
#include "csp/csp_ident.h"

namespace sm_cli {
    static const char *COMMAND_NAME = "ident";

    void
    sm_cli_ident_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {

        static const char *description = "Command for CSP node identification";
        struct arg_int *arg_address = arg_int0(NULL, NULL, "<address>",
                                               "csp node address to be identified, omit for itself");

        struct arg_end *end = arg_end(5);

        void *argtable[] = {arg_address, end};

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
                }

                uint16_t adr = CSP_NODE_ADDR;
                if (arg_address->count > 0) {
                    adr = arg_address->ival[0];
                }
                sm_cli_tx_cb("Ident node %d ", adr);

                bool result = true;
                struct csp_cmp_message msg;
                if (adr == CSP_NODE_ADDR) {
                    // do not use cmp if I am identifying myself, always CSP_ERR_NONE
                    do_cmp_ident(&msg); // do not use cmp if I am identifying myself, always CSP_ERR_NONE
                } else {
                    int ret = csp_cmp_ident(adr, 200, &msg);
                    if (ret != CSP_ERR_NONE) {
                        sm_cli_tx_cb("error: %d", ret);
                        result = false;
                    }
                }
                if (result) {
                    sm_cli_tx_cb(" Host: %s", msg.ident.hostname);
                    sm_cli_tx_cb(" Mod: %s", msg.ident.model);
                    sm_cli_tx_cb(" Rev: %s", msg.ident.revision);
                    sm_cli_tx_cb(" DT: %s %s", msg.ident.date, msg.ident.time);
                }
            }
        }

        /* deallocate each non-null entry in argtable[] */
        arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    }
}