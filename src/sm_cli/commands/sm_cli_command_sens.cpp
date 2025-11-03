//
// Created by zz on 17.6.24.
//
#include "commands/sm_cli_commands.h"
#include "definitions.h"
#include "task_sm_cli.h"
#include "argtable3.h"
#include "csp/csp.h"
#include <csp/arch/csp_time.h>
#include "globals.h"
#include "csp/csp_cmp.h"
#include "csp/csp_ident.h"

namespace sm_cli {
    static const char *COMMAND_NAME = "sens";

    void
    sm_cli_sens_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {

        static const char *description = "Command for printing onboard sensors data";

        struct arg_end *end = arg_end(5);

        void *argtable[] = {end};

        int nerrors;

        /* verify the argtable[] entries were allocated sucessfully */
        if (arg_nullcheck(argtable) != 0) {
            /* NULL entries were detected, some allocations must have failed */
            sm_cli_tx_cb("insufficient memory\n");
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
                }

                // magnetometer MMC
                sm_cli_tx_cb("Magnetometer");

                if (global::magmeter.initialized) {
                    sm_cli_tx_cb("temperature: %.2f °C", static_cast<float>(global::magmeter.temperature_001C)/100.0F);
                    sm_cli_tx_cb("X: %ld",  global::magmeter.out_X);
                    sm_cli_tx_cb("Y: %ld",  global::magmeter.out_Y);
                    sm_cli_tx_cb("Z: %ld",  global::magmeter.out_Z);

                }else{
                    sm_cli_tx_cb(" Not initialized. State: %d", global::magmeter.state);
                }

                // Inertial measuring unit ICM
                sm_cli_tx_cb("IMU");

                if (global::magmeter.initialized) {
                    sm_cli_tx_cb("temperature: %.2f °C", static_cast<float>(global::imu.temperature_001C)/100.0F);
                    sm_cli_tx_cb("acc X: %ld",  global::imu.acc_x);
                    sm_cli_tx_cb("acc Y: %ld",  global::imu.acc_y);
                    sm_cli_tx_cb("acc Z: %ld",  global::imu.acc_z);

                    sm_cli_tx_cb("gyr X: %ld",  global::imu.gyr_x);
                    sm_cli_tx_cb("gyr Y: %ld",  global::imu.gyr_y);
                    sm_cli_tx_cb("gyr Z: %ld",  global::imu.gyr_z);


                }else{
                    sm_cli_tx_cb(" Not initialized. State: %d", global::imu.state);
                }
            }
        }

        /* deallocate each non-null entry in argtable[] */
        arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    }
}