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
    static const char *COMMAND_NAME = "diag";
    static const char *FILENAME = "diag.info";

    void
    sm_cli_diag_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {
        static const char *description = "Command for printing diagnostic information";
        struct arg_lit *arg_dump = arg_lit0("d", "dump", "Dump info into file");
        struct arg_str *arg_filename = arg_str0("f", NULL, "filename", "File name for dumping info");

        struct arg_end *end = arg_end(5);

        void *argtable[] = {arg_dump, arg_filename, end};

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
                    const uint32_t diag_buffer_size = 300U;
                    char diag_data[diag_buffer_size];
                    //datetime
                    struct tm sys_time = {0};
                    RTC_TimeGet(&sys_time);
                    std::stringstream ss;
                    ss << std::put_time(&sys_time, "%F %H:%M:%S");

                    HeapStats_t heapStats;
                    vPortGetHeapStats(&heapStats);
                    (void)snprintf(diag_data, diag_buffer_size, "Uptime:\t\t\t %lu s\r\nCSP free buffers:\t %d\r\n"
                                                          "Free heap:\t\t %lu B\r\n"
                                                          "Minimum ever free heap:\t %d B\r\n"
                                                          "Num of successful allocations:\t %d\r\n"
                                                          "Num of successful frees:\t %d\r\n"
                                                          "Num of free blocks:\t\t %d\r\n"
                                                          "Size of smallest free block:\t %d B\r\n"
                                                          "Size of largest free block:\t %d B\r\n"
                                                          "Timestamp: %s\r\n",
                             csp_get_uptime_s(), csp_buffer_remaining(), (uint32_t)heapStats.xAvailableHeapSpaceInBytes,
                                       heapStats.xMinimumEverFreeBytesRemaining, heapStats.xNumberOfSuccessfulAllocations,
                                       heapStats.xNumberOfSuccessfulFrees, heapStats.xNumberOfFreeBlocks,
                                       heapStats.xSizeOfSmallestFreeBlockInBytes,
                                       heapStats.xSizeOfLargestFreeBlockInBytes, ss.str().c_str());

                    if (arg_dump->count > 0) {
                        auto *write_buffer = reinterpret_cast<uint8_t *>(&diag_data);
                        uint32_t write_size = strlen(diag_data);

                        bool result;
                        if (arg_filename->count == 0) {
                            char *path = get_absolute_path(FILENAME);
                            sm_cli_tx_cb("Dumping diagnostic info into file '%s'", path);
                            result = storage::file_write(path, write_buffer, write_size);
                            vPortFree(path);
                        } else {
                            char *path = get_absolute_path(arg_filename->sval[0]);
                            sm_cli_tx_cb("Dumping diagnostic info into file '%s'", arg_filename->sval[0]);
                            result = storage::file_write(path, write_buffer, write_size);
                            vPortFree(path);
                        }
                        if (result) {
                            sm_cli_tx_cb("Write OK!");
                        } else {
                            sm_cli_tx_cb("Write FAILED!");
                        }
                    } else {
                        // run without arguments - send to sm cli console
                        // we need to split it to chunks, because for CSP layer it is too big data at once
                        // (will exceed csp_data_max_size)
                        char *pch = strtok(diag_data, "\r\n");
                        while (pch != nullptr) {
                            sm_cli_tx_cb("%s", pch);
                            pch = strtok(nullptr, "\r\n");
                        }
                    }
                }
            }
        }

        /* deallocate each non-null entry in argtable[] */
        arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    }
}