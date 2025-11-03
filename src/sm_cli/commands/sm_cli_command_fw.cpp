//
// Created by zz on 11.6.24.
//

#include "sm_cli_commands.h"
#include "task_sm_cli.h"
#include "argtable3.h"
#include "csp/arch/csp_time.h"
#include "csp/arch/csp_system.h"
#include "csp/csp_buffer.h"
#include "storage.h"
#include "peripheral/rtc/plib_rtc.h" // RTC_GetTime
#include <iomanip>

namespace sm_cli {
    static const char *COMMAND_NAME = "fw";

    void
    sm_cli_fw_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {
        static const char *description = "Command for writing to file";

        struct arg_str *arg_filename = arg_str1("f", NULL, "filename", "File for write");
        struct arg_str *arg_string = arg_str1("s", NULL, "string", "String to be written");
        struct arg_lit *arg_hex = arg_lit0("x", "hex", "hex format - upper letters only");
        struct arg_lit *arg_append = arg_lit0("a", NULL, "append to file");

        struct arg_end *end = arg_end(5);

        void *argtable[] = {arg_filename, arg_string, arg_hex, arg_append, end};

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
                }else {
                    char * string_to_write = nullptr;
                    uint32_t write_size;
                    bool parse_valid = false;
                    if (arg_hex->count > 0) {

                        size_t len = strlen(arg_string->sval[0]);

                        // len has to be even
                        if(len%2U != 0U){
                            sm_cli_tx_cb("Hex string is not valid!");
                        }else{
                            write_size = len/2U;
                            string_to_write = reinterpret_cast<char*>(pvPortMalloc(write_size));
                            for(size_t i=0U;i<len/2U;i++){
                                char hex_num[3];
                                hex_num[0] = arg_string->sval[0][i*2U];
                                hex_num[1] = arg_string->sval[0][i*2U+1U];
                                hex_num[2] = '\0';

                                int ans;
                                if(sscanf(hex_num, "%x", &ans)) {
                                    string_to_write[i] = static_cast<char>(ans);
                                }
                            }
                            parse_valid = true;
                        }
                    }else{
                        write_size = strlen(arg_string->sval[0]);
                        string_to_write = reinterpret_cast<char*>(pvPortMalloc(write_size));
                        (void)strncpy(string_to_write, arg_string->sval[0], write_size);

                        parse_valid = true;
                    }

                    if(parse_valid) {
                        auto *write_buffer = reinterpret_cast<uint8_t *>(string_to_write);

                        bool result;
                        char *path = get_absolute_path(arg_filename->sval[0]);
                        sm_cli_tx_cb("Writing to file '%s'", arg_filename->sval[0]);
                        int flags = -1;
                        if(arg_append->count>0){
                            flags = LFS_O_RDWR | LFS_O_APPEND;
                        }
                        result = storage::file_write(path, write_buffer, write_size, 0U, flags);
                        vPortFree(path);
                        vPortFree(string_to_write);

                        if (result) {
                            sm_cli_tx_cb("Write OK!");
                        } else {
                            sm_cli_tx_cb("Write FAILED!");
                        }
                    }

                }
            }
        }

        /* deallocate each non-null entry in argtable[] */
        arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    }
}