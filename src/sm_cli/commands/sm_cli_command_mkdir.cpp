//
// Created by zz on 11.6.24.
//
#include "task_sm_cli.h"
#include <stdio.h>
#include "argtable3.h"
#include "storage.h"

namespace sm_cli {

    static const char *COMMAND_NAME = "mkdir";

    void sm_cli_mkdir_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {
        static const char *description = "Command for creating of directories";
        struct arg_str *arg_dir_name = arg_str1(nullptr, nullptr, "dir_name", "Name of the directory to create");

        struct arg_end *end = arg_end(5);

        void *argtable[] = {arg_dir_name, end};

        int nerrors;

        /* verify the argtable[] entries were allocated sucessfully */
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
                } else if (arg_dir_name->count > 0) {
                    char *path = get_absolute_path(arg_dir_name->sval[0]);
                    if (storage::create_directory(path)) {
                        sm_cli_tx_cb("directory '%s' created", path);
                    } else {
                        sm_cli_tx_cb("Failed to create directory at '%s'", path);
                    }
                    vPortFree(path);
                }
            }
        }
        /* deallocate each non-null entry in argtable[] */
        arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    }
}