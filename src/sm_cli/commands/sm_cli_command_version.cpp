//
// Created by zz on 11.6.24.
//

#include "sm_cli_commands.h"
#include "globals.h"

namespace sm_cli {
    static const char *COMMAND_NAME = "version";

    void
    sm_cli_version_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {

        if (only_print_help) {
            sm_cli_tx_cb("%s - print version info", COMMAND_NAME);
        } else {
            sm_cli_tx_cb("----------------------------------------------\r\n"
                         "|            Deepthought firmware            |\r\n"
                         "|            Spacemanic (c) 2025             |\r\n"
                         "|            GIT rev.%-14s|\r\n"
                         "----------------------------------------------\r\n", DT_GIT_REV);
            sm_cli_tx_cb(" HW_UID: %08X-%08X-%08X-%08X", global::chip_UID[0], global::chip_UID[1],
                        global::chip_UID[2], global::chip_UID[3]);
        }
    }
}