//
// Created by zz on 11.6.24.
//

#include "sm_cli_commands.h"
#include "task_sm_cli.h"
#include <stdio.h>
#include "argtable3.h"
#include "tests.h"

namespace sm_cli {
    static const char *COMMAND_NAME = "test";

    struct test_definition_t {
        bool (*execute_command)();

        const char *name;
        const char *desc;
    };

    static const struct test_definition_t test_definitions[] = {
            {&tests::development_tests, "development_tests", "Set of tests, that causes DATA LOSS. For development and code testing purposes."},
            {&tests::operational_tests, "operational_tests", "Set of tests, that checks system state and operational health."},
            {&tests::storage_read_write_test,   "storage_rw",   "\tWill use littleFS to create and verify test files on both FRAM and FLASH."},
            {&tests::storage_full_capacity_test,   "storage_full",   "\tWill fill FLASH and FRAM with files to max. capacity."},
            {&tests::storage_do_destructive_tests,   "storage_destructive",   "Will write and read structure and compare them, not using littleFS. Both on FLASH and FRAM"},
            {&tests::storage_read_write_offset_test,   "storage_rw_off",   "\tTest like storage_rw but testing different offsets."},
    };

    void
    sm_cli_test_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {
        static const char *description = "Command for running tests";
        struct arg_str *arg_command = arg_str0(nullptr, nullptr, "command",
                                               "Show available tests (list) or run specific test (run)");
        struct arg_str *arg_test_name = arg_str0(nullptr, nullptr, "test_name",
                                                 "Only for 'run' command - name of the test to run");


        struct arg_end *end = arg_end(5);

        void *argtable[] = {arg_command, arg_test_name, end};

        int nerrors;

        /* verify the argtable[] entries were allocated sucessfully */
        if (arg_nullcheck(argtable) != 0) {
            /* nullptr entries were detected, some allocations must have failed */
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
                } else if (arg_command->count > 0) {
                    if (strcmp(arg_command->sval[0], "run") == 0) {
                        if (arg_test_name->count > 0) {
                            bool found = false, result = false;
                            for (auto test_definition: test_definitions) {
                                if (strcmp(arg_test_name->sval[0], test_definition.name) == 0) {
                                    sm_cli_tx_cb("------------- EXECUTING TEST '%s' -------------",
                                                 arg_test_name->sval[0]);

                                    result = test_definition.execute_command();
                                    sm_cli_tx_cb("------------- RESULT: %s", result ? "OK" : "FAILED!");
                                    found = true;
                                    break;
                                }
                            }
                            if (!found) {
                                sm_cli_tx_cb("Test name '%s'  not found!", arg_test_name->sval[0]);
                            }

                        } else {
                            sm_cli_tx_cb("No test_name given!", arg_test_name->sval[0]);
                        }
                    } else if (strcmp(arg_command->sval[0], "list") == 0) {
                        for (auto test_definition: test_definitions) {
                            sm_cli_tx_cb("%s\t%s", test_definition.name, test_definition.desc);
                        }
                    } else {
                        sm_cli_tx_cb("Unknown command '%s'!", arg_command->sval[0]);
                    }
                } else {
                    print_command_help(COMMAND_NAME, verbose_help, description, argtable, sm_cli_tx_cb);
                }
            }
        }

        /* deallocate each non-nullptr entry in argtable[] */
        arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    }
}