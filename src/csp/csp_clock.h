#ifndef _CSP_CLOCK
#define _CSP_CLOCK

#include <csp/arch/csp_clock.h>

void csp_clock_get_time(csp_timestamp_t * time);
int csp_clock_set_time(const csp_timestamp_t * utc_time);

#endif
