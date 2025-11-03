#pragma once
#include <csp/csp.h>

csp_packet_t* csp_buffer_get_safe(size_t len);
void csp_buffer_free_safe(csp_packet_t* packet);
