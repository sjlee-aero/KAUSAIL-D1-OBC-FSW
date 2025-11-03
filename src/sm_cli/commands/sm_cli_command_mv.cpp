//
// Created by zz on 11.6.24.
//

#include "sm_cli_commands.h"
#include "task_sm_cli.h"
#include <stdio.h>
#include "argtable3.h"
#include "storage.h"

namespace sm_cli {
    static const char *COMMAND_NAME = "mv";

    void sm_cli_mv_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {
        static const char *description = "Command for moving files (executes cp & rm)";
        struct arg_str *arg_src_filename = arg_str1(nullptr, nullptr, "src_filename", "source filename");
        struct arg_str *arg_dest_filename = arg_str1(nullptr, nullptr, "dest_filename", "destination filename");

        struct arg_end *end = arg_end(5);

        void *argtable[] = {arg_src_filename, arg_dest_filename , end};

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

                    char *path_src = get_absolute_path(arg_src_filename->sval[0]);
                    char *path_dst = get_absolute_path(arg_dest_filename->sval[0]);
                    uint32_t file_size = 0U;
                    if(storage::copy_file(path_src, path_dst,
                                          sm_cli_tx_cb, &file_size)){

                        if (storage::file_remove(path_src)) {
                            sm_cli_tx_cb("File '%s' of size %lu was moved to '%s'.", path_src,
                                         file_size, path_dst);
                        } else {
                            sm_cli_tx_cb("Unable to remove file '%s'", path_src);
                        }
                    }
                    vPortFree(path_src);
                    vPortFree(path_dst);
                }
            }
        }
        /* deallocate each non-null entry in argtable[] */
        arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    }
}