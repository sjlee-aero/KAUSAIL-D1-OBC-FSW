#pragma once

namespace sm_cli {
    _Noreturn void task_sm_cli(void *param);

    void **
    process_argtable(int argc, char **argv, char *out_buffer, void **specific_argtable, uint8_t specific_argtable_cnt);

    bool determine_command(int argc, char **argv, void (*sm_cli_tx_uart)(const char *format, ...));

    bool parse_to_argv(char *input, uint16_t MAX_ARGC, char **argv, int *argc);

    bool process_command(const char * const text, void (*sm_cli_tx_cb)(const char *format, ...));

    void sm_cli_tx_uart(const char *format,        /* Pointer to the format string */
                        ...                    /* Optional arguments... */);

    void print_command_help(const char *cmd_name, bool verbose, const char *description,
                            void **argtable, void (*sm_cli_tx_cb)(const char *format, ...));

    void print_cursor(bool newline=true);

    char* get_absolute_path(const char* path);

    char* get_dir_from_path(const char* path);

    #define MAX_PWD_LEN 100
    extern char sm_cli_pwd[MAX_PWD_LEN];

}