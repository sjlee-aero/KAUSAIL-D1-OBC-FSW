//
// Created by zz on 11.6.24.
//

#ifndef FW_DT_COMMANDS_H
#define FW_DT_COMMANDS_H

namespace sm_cli {
    void sm_cli_help_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void
    sm_cli_version_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void
    sm_cli_reboot_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void
    sm_cli_ping_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void
    sm_cli_test_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void sm_cli_cat_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void sm_cli_rm_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void
    sm_cli_ident_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void sm_cli_rt_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void
    sm_cli_diag_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void sm_cli_ls_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void sm_cli_cd_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void sm_cli_mkdir_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void sm_cli_cp_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void sm_cli_mv_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void sm_cli_mount_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void sm_cli_unmount_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void sm_cli_format_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void sm_cli_dt_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void sm_cli_tr_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void sm_cli_fw_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void sm_cli_sens_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

    void sm_cli_tasks_execute(bool only_print_help, bool verbose_help, int argc, char **argv, void (*sm_cli_tx_cb)(const char *format, ...));

}
#endif //FW_DT_COMMANDS_H
