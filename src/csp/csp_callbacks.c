
#include <csp/csp.h>
#include "definitions.h"
#include <dt/config.h>

#include "csp_callbacks.h"

int csp_cb_reboot()
{
    NVIC_SystemReset();
    return CSP_ERR_NONE;
}

void csp_debug_handler(csp_debug_level_t level, const char *format, va_list args)
{
    (void)level;
#if CSP_DEBUG_APP
    //add prefix and linefeed at the end
    const char prefix[] = "[csp] ";
    char buffer[300];
    (void)strncpy(buffer, prefix, sizeof(buffer));
    (void)vsnprintf(buffer+(sizeof(char)*strlen(prefix)), sizeof(buffer)-2U, format, args);
    (void)strcat(buffer, "\r\n");
    SYS_CONSOLE_Message(SYS_DEBUG_ConsoleInstanceGet(), buffer);
#endif
}
