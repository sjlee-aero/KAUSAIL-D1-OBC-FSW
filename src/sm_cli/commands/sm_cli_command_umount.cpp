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
    static const char *COMMAND_NAME = "umount";

    void sm_cli_unmount_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {
        static const char *description = "Command for un-mounting memory devices";
        struct arg_str *arg_mountpath = arg_str1(nullptr, nullptr, "mount_path", "memory device mount path");
        struct arg_end *end = arg_end(5);

        void *argtable[] = {arg_mountpath, end};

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
                } else{
                    sm_cli_tx_cb("Un-mounting device at '%s'", arg_mountpath->sval[0]);
                    if (storage::unmount_device(arg_mountpath->sval[0])) {
                        sm_cli_tx_cb("Success'");
                    } else {
                        sm_cli_tx_cb("Failed to un-mount device");
                    }
                }
            }
        }
        /* deallocate each non-null entry in argtable[] */
        arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    }
}