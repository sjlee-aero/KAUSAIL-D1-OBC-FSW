//
// Created by zz on 17.6.24.
//
#include "commands/sm_cli_commands.h"
#include "task_sm_cli.h"
#include "argtable3.h"
#include "task_mgmt.h"

namespace sm_cli {
    static const char *COMMAND_NAME = "tasks";

    void
    sm_cli_tasks_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {
        static const char *description = "Prints FREERTOS tasks with information";
        struct arg_lit *arg_verbose = arg_lit0("v", NULL, "More verbose printout");

        struct arg_end *end = arg_end(5);

        void *argtable[] = {arg_verbose, end};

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
                    const uint32_t out_buffer_size = 1000U;
                    char out_buffer[out_buffer_size];
                    /* Display the error details contained in the arg_end struct.*/
                    arg_print_errors_to_buf(out_buffer, out_buffer_size, end, COMMAND_NAME);
                    sm_cli_tx_cb("%s", out_buffer);
                } else {
                    bool verbose = arg_verbose->count != 0;

                    task_mgmt::cmdHandler_rtos(sm_cli_tx_cb, verbose);
                }
            }
        }
        /* deallocate each non-null entry in argtable[] */
        arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    }
}