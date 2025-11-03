#include "definitions.h"
#include <csp/csp.h>
#include <csp/arch/csp_system.h>

#include <dt/config.h>

#include "csp_router.h"
#include "globals.h"

void __attribute__((noreturn)) task_csp_rtr(void *arg)
{
    (void)arg;

    while(!(global::init_complete)){
        vTaskDelay(pdMS_TO_TICKS(100));
    };
    csp_log_protocol("CSP router thread starts");

    while (1) {
        csp_route_work(100);
    }
}
