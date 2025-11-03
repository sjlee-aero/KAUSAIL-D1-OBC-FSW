#pragma once

#include <csp/csp.h>

#ifdef __cplusplus
extern "C" {
#endif

int csp_cb_reboot();

int csp_cb_memfree();

void csp_debug_handler(csp_debug_level_t level, const char *format, va_list args);

#ifdef __cplusplus
}
#endif