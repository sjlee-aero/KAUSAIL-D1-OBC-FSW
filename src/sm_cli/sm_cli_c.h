//
// Created by zz on 11.10.24.
//

#ifndef FW_DT_SM_CLI_C_H
#define FW_DT_SM_CLI_C_H

#ifdef __cplusplus
extern "C" {
#endif

bool process_command_c(const char * const text, void (*sm_cli_tx_cb)(const char *format, ...));

#ifdef __cplusplus
}
#endif

#endif //FW_DT_SM_CLI_C_H
