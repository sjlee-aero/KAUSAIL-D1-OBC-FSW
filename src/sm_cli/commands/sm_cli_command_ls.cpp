//
// Created by zz on 11.6.24.
//

#include "sm_cli_commands.h"
#include "task_sm_cli.h"
#include <stdio.h>
#include "argtable3.h"
#include "storage.h"

namespace sm_cli {
    static const char *COMMAND_NAME = "ls";

    void sm_cli_ls_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {
        static const char *description = "Command for showing content of current or given path";
        struct arg_str *arg_path = arg_str0(nullptr, nullptr, "path", "path");
        struct arg_lit *arg_print_nonprintable = arg_lit0("f", nullptr, "Print non-printable characters");

        struct arg_end *end = arg_end(5);

        void *argtable[] = {arg_path,arg_print_nonprintable, end};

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
                } else {
                    const uint32_t out_buffer_size = 1000U;
                    char out_buffer[out_buffer_size];

                    if (storage::list_directory((arg_path->count > 0) ? arg_path->sval[0] : sm_cli_pwd, out_buffer,
                                       out_buffer_size, arg_print_nonprintable->count>0)) {
                        sm_cli_tx_cb("%s", out_buffer);
                    } else {
                        sm_cli_tx_cb("Failed to read directory content!");
                    }
                }
            }
        }
        /* deallocate each non-null entry in argtable[] */
        arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    }
}
