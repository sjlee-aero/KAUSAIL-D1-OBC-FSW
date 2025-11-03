//
// Created by zz on 11.6.24.
//

#include "sm_cli_commands.h"
#include "task_sm_cli.h"
#include <stdio.h>
#include "argtable3.h"
#include "peripheral/rtc/plib_rtc.h"
#include <iomanip>

namespace sm_cli {
    static const char *COMMAND_NAME = "dt";

    void
    sm_cli_dt_execute(bool only_print_help, bool verbose_help, int argc, char **argv,
                       void (*sm_cli_tx_cb)(const char *format, ...)) {

        static const char *description = "Command for manipulating date & time";
        struct arg_lit *arg_unix = arg_lit0("u", "unix", "Print current unix timestamp");
        struct arg_str *arg_new_date = arg_str0(nullptr, nullptr, "date",
                "Date to set in format yyyy-m-d");
        struct arg_str *arg_new_time = arg_str0(nullptr, nullptr, "time",
                                                    "Time to set in format H:M");

        struct arg_end *end = arg_end(5);

        void *argtable[] = {arg_unix, arg_new_date, arg_new_time, end};

        int nerrors=0;
        bool print_time = true;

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
                }else if (arg_unix->count > 0){
                    //just print unix timestamp
                    struct tm sys_time = {0};
                    RTC_TimeGet(&sys_time);
                    time_t unix_epoch = mktime(&sys_time);
                    sm_cli_tx_cb("Unix timestamp is 0x%lx%lx",  ((uint32_t)((unix_epoch >> 32) & 0xFFFFFFFF)),
                                 ((uint32_t)(unix_epoch & 0xFFFFFFFF)));

                } else if (arg_new_date->count > 0) {
                    struct tm set_time = {0};
                    std::istringstream ss(arg_new_date->sval[0]);
                    ss >> std::get_time(&set_time,"%Y-%m-%d");
                    if (ss.fail()){
                        sm_cli_tx_cb("Error parsing given date!");
                    }else{
                        if(arg_new_time->count > 0) {
                            std::istringstream sst(arg_new_time->sval[0]);
                            sst >> std::get_time(&set_time, "%H:%M");
                            if (sst.fail()) {
                                sm_cli_tx_cb("Error parsing given time!");
                                print_time = false;
                            }
                        }
                        if( RTC_TimeSet(&set_time) == false )
                        {
                            sm_cli_tx_cb("Error setting given time!");
                            print_time = false;
                        }
                    }
                }else { // print current datetime
                    print_time = true;
                }

                if(print_time){
                    struct tm sys_time = {0};
                    RTC_TimeGet(&sys_time);

                    std::stringstream ss;
                    ss << std::put_time(&sys_time, "%F %H:%M:%S");
                    sm_cli_tx_cb("UTC now: %s", ss.str().c_str());
                }
            }
        }

        /* deallocate each non-null entry in argtable[] */
        arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    }
}