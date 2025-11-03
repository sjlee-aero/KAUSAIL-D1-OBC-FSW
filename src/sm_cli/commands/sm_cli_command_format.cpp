//
// Created by zz on 11.6.24.
//

#include "sm_cli_commands.h"
#include "task_sm_cli.h"
#include <stdio.h>
#include "argtable3.h"
#include "storage.h"
#include "globals.h"

namespace sm_cli {
    static const char *COMMAND_NAME = "format";

    void sm_cli_format_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {
        static const char *description = "Command for formatting memory devices";
        struct arg_str *arg_device_name = arg_str1(nullptr, nullptr, "mount_device", "memory device name - "
                                                                                 "to be formatted");
        struct arg_lit *arg_clear = arg_lit0("e", "erase", "erase whole memory - resets memory bytes to 0xFF");
        struct arg_end *end = arg_end(5);

        void *argtable[] = {arg_device_name, arg_clear, end};

        int nerrors;

        /* verify the argtable[] entries were allocated successfully */
        if (arg_nullcheck(argtable) != 0) {
            /* NULL entries were detected, some allocations must have failed */
            sm_cli_tx_cb("insufficient memory\r\n");
        } else {

            if (only_print_help) {
                print_command_help(COMMAND_NAME, verbose_help, description, argtable, sm_cli_tx_cb);
            } else {
                /* Parse the command line as defined by argtable[] */
                nerrors = arg_parse(argc, argv, argtable);
                /* If the parser returned any errors then display them and exit */
                if (nerrors > 0) {
                    const uint32_t out_buffer_size = 500U;
                    char out_buffer[out_buffer_size];
                    /* Display the error details contained in the arg_end struct.*/
                    arg_print_errors_to_buf(out_buffer, out_buffer_size, end, COMMAND_NAME);
                    sm_cli_tx_cb("%s", out_buffer);
                } else {
                    if (storage::format_device(arg_device_name->sval[0], arg_clear->count>0)) {
                        sm_cli_tx_cb("Device at '%s' was formatted!", arg_device_name->sval[0]);
                    } else {
                        sm_cli_tx_cb("Failed to format device at '%s'", arg_device_name->sval[0]);
                    }
                }
            }
        }
        /* deallocate each non-null entry in argtable[] */
        arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    }
}