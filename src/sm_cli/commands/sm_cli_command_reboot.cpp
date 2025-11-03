//
// Created by zz on 11.6.24.
//

#include "sm_cli_commands.h"
#include <stdio.h>

namespace sm_cli {
    static const char *COMMAND_NAME = "reboot";

    void
    sm_cli_reboot_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {

        if (only_print_help) {
            sm_cli_tx_cb("%s - command to reboot the system", COMMAND_NAME);
        } else {
            NVIC_SystemReset();
        }
    }
}