//
// Created by zz on 17.6.24.
//
#include "commands/sm_cli_commands.h"
#include "task_sm_cli.h"
#include "argtable3.h"
#include "csp/csp_debug.h"
#include "storage.h"
#include "csp/csp_rtable.h"

namespace sm_cli {
    static const char *COMMAND_NAME = "rt";

#define ROUTE_LIST_DESC "Shows list of route entries"
#define ROUTE_SET_DESC "Set route for specified address (replacing existing)"

    static void cmd_route_list(bool only_print_help, bool verbose_help, void (*sm_cli_tx_cb)(const char *format, ...)) {
        if (only_print_help) {
            sm_cli_tx_cb("%s", ROUTE_LIST_DESC);
        } else {
            for (uint8_t i = 0; i < 32; i++) {
                const csp_route_t *route = csp_rtable_find_route(i);
                uint8_t via = route->via;
                if (via != CSP_NO_VIA_ADDRESS && via != i && strlen(route->iface->name) > 0) {
                    sm_cli_tx_cb("#%d\t %s %d", i, route->iface->name, route->via);
                } else {
                    sm_cli_tx_cb("#%d\t %s", i, route->iface->name);
                }
            }
        }
    }

    static void
    cmd_route_set(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {
        static const char *description = ROUTE_SET_DESC;
        struct arg_int *arg_addr = arg_int1(NULL, NULL, "addr", "Target node address");
        struct arg_str *arg_iface = arg_str1(NULL, NULL, "iface",
                                             "Interface name. Run 'ioctl' for list of all interfaces");
        struct arg_int *arg_via = arg_int0("v", "via", "via", "Via address, optional");

        struct arg_end *end = arg_end(5);

        void *argtable[] = {arg_addr, arg_iface, arg_via, end};

        int nerrors;

        /* verify the argtable[] entries were allocated sucessfully */
        if (arg_nullcheck(argtable) != 0) {
            /* NULL entries were detected, some allocations must have failed */
            sm_cli_tx_cb("insufficient memory\r\n");
        } else {

            if (only_print_help) {
                print_command_help("rt set", true, description, argtable, sm_cli_tx_cb);
            } else {
                /* Parse the command line as defined by argtable[] */
                nerrors = arg_parse(argc, argv, argtable);
                /* If the parser returned any errors then display them and exit */
                if (nerrors > 0) {
                    const uint32_t out_buffer_size = 1000U;
                    char out_buffer[out_buffer_size];
                    /* Display the error details contained in the arg_end struct.*/
                    arg_print_errors_to_buf(out_buffer, out_buffer_size, end, "rt set");
                    sm_cli_tx_cb("%s", out_buffer);
                } else {
                    if (arg_addr->count == 0) {
                        sm_cli_tx_cb("No address provided!");
                    } else {
                        if (arg_addr->ival[0] >= 0 && arg_addr->ival[0] < 32) {

                            csp_iface_t *iface = csp_iflist_get_by_name(arg_iface->sval[0]);
                            if (iface == nullptr) {
                                sm_cli_tx_cb("No such a interface was found!");
                            } else {
                                uint8_t via = CSP_NO_VIA_ADDRESS;
                                if (arg_via->count > 0) {
                                    if (arg_via->ival[0] >= 0 && arg_via->ival[0] < 32) {
                                        via = arg_via->ival[0];
                                    }
                                }
                                if (csp_route_set(arg_addr->ival[0], iface, via) == CSP_ERR_NONE) {
                                    if (via != CSP_NO_VIA_ADDRESS) {
                                        sm_cli_tx_cb(
                                                "Route to address %d to iface %s via address %d was successfully set",
                                                arg_addr->ival[0], iface->name, via);
                                    } else {
                                        sm_cli_tx_cb("Route to address %d to iface %s was successfully set",
                                                     arg_addr->ival[0], iface->name);
                                    }
                                } else {
                                    sm_cli_tx_cb("Failed to set a route!");
                                }
                            }
                        }
                    }
                }
            }
        }

        /* deallocate each non-null entry in argtable[] */
        arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    }

    void sm_cli_rt_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {
        static const char *description = "command for handling the route table";
        struct arg_str *arg_command = arg_str0(NULL, NULL, "cmd",
                                               "Specific command (options: list, set, load, save)");
        struct arg_str *arg_dummy1 = arg_str0(NULL, NULL, "", ""); // to allow pass args to set command
        struct arg_str *arg_dummy2 = arg_str0(NULL, NULL, "", ""); // to allow pass args to set command

        struct arg_end *end = arg_end(5);

        void *argtable[] = {arg_command,arg_dummy1,arg_dummy2, end};

        /* verify the argtable[] entries were allocated sucessfully */
        if (arg_nullcheck(argtable) != 0) {
            /* NULL entries were detected, some allocations must have failed */
            sm_cli_tx_cb("insufficient memory\r\n");
        } else if (only_print_help && arg_command->count==0) {
            print_command_help(COMMAND_NAME, verbose_help, description, argtable, sm_cli_tx_cb);
        } else {
            /* Parse the command line as defined by argtable[] */
            int nerrors = arg_parse(argc, argv, argtable);
            /* If the parser returned any errors then display them and exit */
            if (nerrors > 0) {
                /* Display the error details contained in the arg_end struct.*/
                const uint32_t out_buffer_size = 1000U;
                char out_buffer[out_buffer_size];
                arg_print_errors_to_buf(out_buffer, out_buffer_size, end, COMMAND_NAME);
                sm_cli_tx_cb("%s", out_buffer);
            }else if (arg_command->count == 0) { // distinguish commands
                sm_cli_tx_cb("rt list\t %s", ROUTE_LIST_DESC);
                sm_cli_tx_cb("rt set\t %s", ROUTE_SET_DESC);
            } else {
                if (strcmp(arg_command->sval[0], "list") == 0) {
                    cmd_route_list(only_print_help, verbose_help, sm_cli_tx_cb);
                } else if (strcmp(arg_command->sval[0], "set") == 0) {
                    cmd_route_set(only_print_help, verbose_help, argc - 1, &argv[1], sm_cli_tx_cb);
                } else {
                    sm_cli_tx_cb("Unknown command '%s' !", argv[1]);
                }
            }
        }

        /* deallocate each non-null entry in argtable[] */
        arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    }
}