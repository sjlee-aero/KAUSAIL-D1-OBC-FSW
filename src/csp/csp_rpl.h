#ifndef CSP_RPL_H
#define CSP_RPL_H

#include <csp/csp.h>

void csp_rpl_id(csp_id_t id, uint8_t cmd_id, int8_t reply, size_t len);
int csp_rpl_buffer(csp_packet_t *packet, void *reply, size_t reply_size);
int csp_rpl(csp_packet_t* packet);

#endif // CSP_RPL_H
