/**
 * SM CLI
 * Spacemanic command-line-interface
 *
 * 2024 (c) Spacemanic
 */
#include "device.h"
#include <FreeRTOS.h>

#include "argtable3.h"
#include "task_sm_cli.h"
#include "definitions.h"
#include "commands/sm_cli_commands.h"
#include "stdarg.h"
#include "globals.h"
#include "paths.h"

#include "sm_cli_c.h"

// called from C code
bool process_command_c(const char * const text, void (*sm_cli_tx_cb)(const char *format, ...)){
    return sm_cli::process_command(text, sm_cli_tx_cb);
}

namespace sm_cli {
#define BUFF_SIZE 100U
#define HISTORY_STACK_SIZE 5U
#define OUT_BUFFER_SIZE 10000U

    char sm_cli_pwd[MAX_PWD_LEN];

    struct command_definition_t {
        void
        (*execute_command)(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

        const char *name;
    };

    static const struct command_definition_t command_definitions[] = {
            {&sm_cli_version_execute,       "version"},
            {&sm_cli_reboot_execute,        "reboot"},
            {&sm_cli_ping_execute,          "ping"},
            {&sm_cli_test_execute,          "test"},
            {&sm_cli_ident_execute,         "ident"},
            {&sm_cli_diag_execute,          "diag"},
            {&sm_cli_cd_execute,            "cd"},
            {&sm_cli_cat_execute,           "cat"},
            {&sm_cli_rm_execute,            "rm"},
            {&sm_cli_ls_execute,            "ls"},
            {&sm_cli_mkdir_execute,         "mkdir"},
            {&sm_cli_cp_execute,            "cp"},
            {&sm_cli_mv_execute,            "mv"},
            {&sm_cli_mount_execute,         "mount"},
            {&sm_cli_unmount_execute,       "umount"},
            {&sm_cli_format_execute,        "format"},
            {&sm_cli_help_execute,          "help"},
            {&sm_cli_dt_execute,            "dt"},
            {&sm_cli_fw_execute,            "fw"},
            {&sm_cli_tasks_execute,         "tasks"},
            {&sm_cli_sens_execute,          "sens"},
            {&sm_cli_rt_execute,            "rt"},
    };

    void task_sm_cli(void *param) {
        (void) param;

        while (!global::init_complete) {
            vTaskDelay(pdMS_TO_TICKS(100));
        };

        // Processing commands from UART
        // Commands from CSP is processed from CSP server task calling

        char buffer[BUFF_SIZE];
        char history_buffer[HISTORY_STACK_SIZE][BUFF_SIZE];
        uint8_t history_insert_ptr = 0U;
        uint8_t history_actual_ptr = 0U;
        uint8_t history_last_ptr = 0U;

        char recv_char;
        uint16_t rcv_idx = 0U;
        bool character_received = false;
        uint8_t special_char_receiving = 0U;

        for (auto &a: history_buffer) { // empty all strings
            a[0] = '\0';
        }
        // print cursor
        print_cursor();
        (void)memset(buffer, 0, BUFF_SIZE);
        while (true) {
            character_received = false;
            /* Check if there is a received character */
            if (UART0_ErrorGet() == USART_ERROR_NONE) {
                if (UART0_Read((uint8_t *) &recv_char, 1U) == 1U) {
                    character_received = true;
                        if (recv_char ==
                            '\033') { // arrow keys - will be followed by '[A' for UP arrow or '[B' for down arrow
                            special_char_receiving++;
                        } else if (special_char_receiving == 1) {
                            if (recv_char == '[') {
                                special_char_receiving++;
                            } else {
                                special_char_receiving = 0U;
                            }
                        } else if (special_char_receiving == 2)
                        {
                            if (recv_char == U'A' || recv_char == U'B') { // UP or DOWN arrow
                                uint16_t temp_ptr = history_actual_ptr;

                                if (recv_char == U'A') { // UP arrow
                                    if (temp_ptr == 0U) {
                                        temp_ptr = HISTORY_STACK_SIZE - 1U;
                                    } else {
                                        temp_ptr--;
                                    }
                                } else { // DOWN arrow
                                    if (++temp_ptr >= HISTORY_STACK_SIZE) {
                                        temp_ptr = 0U;
                                    }
                                }
                                uint16_t len = strlen(history_buffer[temp_ptr]);
                                if (len > 0U) {
                                    history_actual_ptr = temp_ptr;

                                    LOG_PRINT_L(LOG_LVL_ALWAYS, "\033[B\33[2K\r>%s",
                                                      history_buffer[history_actual_ptr]);
                                    strcpy(buffer, history_buffer[history_actual_ptr]);
                                    rcv_idx = len;
                                }else{
                                    history_actual_ptr = temp_ptr;
                                    LOG_PRINT_L(LOG_LVL_ALWAYS, "\033[B\33[2K\r>");
                                    rcv_idx = 0U;
                                }

                            } else if (recv_char == U'D' || recv_char == U'C') { // LEFT or RIGHT arrow
                                if (recv_char == U'D') { // LEFT arrow, go back by 1
                                    if (rcv_idx > 0U) {
                                        rcv_idx--;
                                    }
                                } else { // RIGHT arrow, go forward by 1
                                    if (rcv_idx < BUFF_SIZE && buffer[rcv_idx] != U'\0') {
                                        rcv_idx++;
                                    }
                                }
                            } else {

                            }
                            special_char_receiving = 0U;
                        }else if (special_char_receiving > 2) {
                            special_char_receiving = 0U;
                        } else if (recv_char == '\177') { // backspace, go one char back
                            if (rcv_idx > 0) {
                                rcv_idx--;
                            }
                        } else if (recv_char == '\r') {
                            if (rcv_idx > 0) { // throw away empty commands
                                buffer[rcv_idx] = '\0';
                                LOG_PRINT(LOG_LVL_ALWAYS, "");

                                process_command(buffer, &sm_cli_tx_uart);

                                //do not add to history same command (as previous)
                                bool previous_same = false;
                                uint16_t previous_idx = history_insert_ptr;
                                if (previous_idx == 0U) {
                                    previous_idx = HISTORY_STACK_SIZE - 1U;
                                } else {
                                    previous_idx--;
                                }
                                if (strcmp(history_buffer[previous_idx], buffer) == 0) {
                                    previous_same = true;
                                }
                                if (!previous_same) {
                                    strncpy(history_buffer[history_insert_ptr], buffer, rcv_idx);
                                    history_buffer[history_insert_ptr][rcv_idx] = '\0';
                                    if (++history_insert_ptr >= HISTORY_STACK_SIZE) {
                                        history_insert_ptr = 0;
                                    }
                                    history_actual_ptr = history_insert_ptr;
                                    history_last_ptr = history_actual_ptr;
                                } else {
                                    history_actual_ptr = history_last_ptr;
                                }
                                rcv_idx = 0U;
                                buffer[0] = '\0';
                            } else if (rcv_idx == 0 and recv_char == '\r') {
                                // print cursor
                                print_cursor();
                                buffer[0] = '\0';
                            }
                        } else {
                            if (recv_char >= 0x20 &&
                                recv_char < 0x7F) { // store only basic characters, not special ones
                                buffer[rcv_idx] = recv_char;
                                if (++rcv_idx >= BUFF_SIZE) {
                                    LOG_PRINT(LOG_LVL_ERROR, "SM CLI buffer overflow");
                                }
                            }
                        }
                }
            }
            if (!character_received) { // wait only if we are not receiving anything
                vTaskDelay(pdMS_TO_TICKS(10));
            }
        }
    }

    void print_cursor(bool newline) {

        if (!global::uart_console_dont_send_cursor) { // when we are reacting on "download" command, don't print cursor
            if (newline) {
                LOG_PRINT_L(LOG_LVL_ALWAYS, "\r\n");
            }
            if (global::lua_console_active) {
                LOG_PRINT_L(LOG_LVL_ALWAYS, "Lua>");
            } else {
                if (strlen(sm_cli_pwd) > 0U) {
                    LOG_PRINT_L(LOG_LVL_ALWAYS, "%s", sm_cli_pwd);
                }
            }
        }else{
            global::uart_console_dont_send_cursor = false;
        }
    }
/*
 * This function mimics behaviour of int main(int argc, char **argv);
 * - argc is the count of arguments (including program name)
 * - argv is array of strings with arguments (including program name)
 * User has to free memory of argv, due to usage of mallocs and supply own argc int.
 * */
    bool parse_to_argv(const char * const input, uint16_t MAX_ARGC, char **argv, int *argc) {
        bool result = true;
        uint16_t idx = 0U;
        char input_[BUFF_SIZE];
        //make local copy, otherwise the string would be affected (replacing spaces for null chars)
        strncpy(input_, input, BUFF_SIZE);
        char *pch = strtok(input_, " \0");

        while (pch != NULL) {
            char *command = (char *) pvPortMalloc(sizeof(char) * (strlen(pch) + 1U)); // parameter length
            if (command != NULL && strcpy(command, pch) == NULL) {
                result = false;
                break; // in case that allocation wasn't successful
            }

            argv[idx] = command;
            idx++;
            if (idx >= MAX_ARGC) {
                break;
            }
            pch = strtok(NULL, " \0");
        }
        *argc = idx;
        return result;
    }




/*
 * Function for processing command from console
 * text must be null terminated
 * */
    bool process_command(const char * const text,  void (*sm_cli_tx_cb)(const char *format, ...)) {
        const uint16_t MAX_ARGC =30U;
        char *argv[MAX_ARGC]  ={nullptr};
        int argc = 0;
        bool result = true;

        bool parse_result = parse_to_argv(text, MAX_ARGC, argv, &argc);

        if (!parse_result || argc < 1) {
            sm_cli_tx_cb("Failed to parse input text!\r\n");
            result = false;
        } else {
            if (!determine_command(argc, argv, sm_cli_tx_cb)) {
                sm_cli_tx_cb("Unrecognized command '%s'! try command 'help'\r\nfor list of possible commands",
                               argv[0]);
                result = false;
            }
        }
        // print cursor
        print_cursor(false);

        // now write it directly to debug console - later it will distinguish output destination and could send it over CSP
        //LOG_PRINT(LOG_LVL_ALWAYS,"%s", out_buffer);

        //release all memory for argv
        for (int i = 0; i < argc; i++) {
            if (argv[i] != NULL) {
                vPortFree(argv[i]);
            }
        }
        return result;
    }

    void sm_cli_tx_uart(const char *format,        /* Pointer to the format string */
                        ...                    /* Optional arguments... */) {

        char out_buffer[OUT_BUFFER_SIZE]; // will contain text output

        va_list args;
        va_start (args, format);
        vsnprintf(out_buffer, OUT_BUFFER_SIZE, format, args);

        va_end(args);

        LOG_PRINT(LOG_LVL_ALWAYS, "%s", out_buffer);
        /*if(MTU>){
            send now;
        }*/

    }

    bool determine_command(int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {
        bool result = false;

        if (strcmp(argv[0], "help") == 0) {
            sm_cli_help_execute(false, false, argc, argv, sm_cli_tx_cb);
            result = true;
        } else {
            for (auto command_definition: command_definitions) {
                if (strcmp(argv[0], command_definition.name) == 0) {
                    command_definition.execute_command(false, false, argc, argv, sm_cli_tx_cb);
                    result = true;
                    break;
                }
            }
        }
        return result;
    }


    void sm_cli_help_execute(bool print_only_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...)) {
        static const char *COMMAND_NAME = "help";
        static const char *description = "Command for print help on screen";
        struct arg_str *arg_specific_cmd = arg_str0(nullptr, nullptr, "command", "Specific command to print help");
        struct arg_str *arg_dummy = arg_str0(nullptr, nullptr, "", ""); // to allow pass help for ex. help rt save
        struct arg_lit *arg_verbose = arg_lit0("v", nullptr, "More verbose output");

        struct arg_end *end = arg_end(5);

        void *argtable[] = {arg_specific_cmd, arg_dummy, arg_verbose, end};

        int nerrors;

        /* verify the argtable[] entries were allocated sucessfully */
        if (arg_nullcheck(argtable) != 0) {
            /* NULL entries were detected, some allocations must have failed */
            sm_cli_tx_cb("insufficient memory\r\n");
        }else if(print_only_help){
            print_command_help(COMMAND_NAME, verbose_help, description, argtable, sm_cli_tx_cb);
        } else {
            /* Parse the command line as defined by argtable[] */
            nerrors = arg_parse(argc, argv, argtable);
            /* If the parser returned any errors then display them and exit */
            if (nerrors > 0) {
                /* Display the error details contained in the arg_end struct.*/
                const uint32_t out_buffer_size = 1000U;
                char out_buffer[out_buffer_size];
                arg_print_errors_to_buf(out_buffer, out_buffer_size, end, COMMAND_NAME);
                sm_cli_tx_cb("%s", out_buffer);
            } else {
                bool print_verbose = arg_verbose->count > 0;

                if (arg_specific_cmd->count == 0) {
                    //print helps for all commands - input is just "help"
                    for (auto command_definition : command_definitions) {
                        command_definition.execute_command(true, print_verbose, argc, argv, sm_cli_tx_cb);
                        if(print_verbose) {// be slower when output is verbose, UART buffer is overloaded
                            vTaskDelay(pdMS_TO_TICKS(20));
                        }
                    }
                } else if (arg_specific_cmd->count > 0) {
                    //print only help for matched command - input is "help xxxx"
                    bool found = false;
                    for (auto command_definition : command_definitions) {
                        if (strcmp(arg_specific_cmd->sval[0], command_definition.name) == 0) {
                            command_definition.execute_command(true, true, argc - 1, &argv[1], sm_cli_tx_cb);
                            found = true;
                            break;
                        }
                    }
                    if (!found) {
                        sm_cli_tx_cb("Help for specified command '%s' was not found!\r\n", argv[1]);
                    }
                } else {
                    sm_cli_tx_cb("Not recongnized command!\r\n");
                }
            }
        }

        /* deallocate each non-null entry in argtable[] */
        arg_freetable(argtable, sizeof(argtable) / sizeof(argtable[0]));
    }

    void print_command_help(const char *cmd_name, bool verbose,
                            const char *description, void **argtable, void (*sm_cli_tx_cb)(const char *format, ...)) {

        const size_t out_buffer_size = 1000U;
        char out_buffer[out_buffer_size];
        uint32_t buff_caret = 0u;
        buff_caret = snprintf(out_buffer, out_buffer_size, "%s ", cmd_name);
        if(verbose) {
            arg_print_syntaxv_to_buf(&out_buffer[buff_caret], out_buffer_size - buff_caret, argtable, "");
        }
        //we expect that out_buffer was empty
        buff_caret = strlen(out_buffer); // /n doesn't count
        (void)snprintf(&out_buffer[buff_caret], out_buffer_size - buff_caret, verbose?" - %s\r\n":" - %s", description);

        buff_caret = strlen(out_buffer);
        if(verbose) {
            if (buff_caret < out_buffer_size) {
                arg_print_glossary_to_buf(&out_buffer[buff_caret], out_buffer_size - buff_caret, argtable,
                                          "\t%-25s %s\r\n");
                out_buffer[out_buffer_size -
                           1U] = '\0'; // null-terminate buffer in case that we've reached the buffer size
            }
        }
        sm_cli_tx_cb("%s", out_buffer);
    }

    char* get_absolute_path(const char* path){
        return paths::get_absolute_path(path, sm_cli_pwd);
    }
}