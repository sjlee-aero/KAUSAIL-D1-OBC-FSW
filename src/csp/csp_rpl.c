#include "definitions.h"
#include <csp/csp_rpl.h>
#include <csp/csp_buf_safe.h>
#include <stdio.h>

void csp_rpl_id(csp_id_t id, uint8_t cmd_id, int8_t reply, size_t len) {
  // get the buffer
  csp_packet_t* packet = csp_buffer_get_safe(len);
  if(packet == NULL) {
    csp_log_error("Failed to get CSP reply buffer!");
    return;
  }

  // init data to zeroes
  memset(packet->data, 0x00, len);

  // set data and length
  packet->data[0] = cmd_id;
  packet->data[1] = reply;
  packet->length = len;

  // set ID
  packet->id.ext = id.ext;

  // send it - if this goes wrong, csp_rpl will free the packet
  csp_rpl(packet);
}

int csp_rpl(csp_packet_t* packet) {
  if(packet == NULL) {
      csp_log_error("Invalid CSP reply buffer!");
    return(CSP_ERR_NOMEM);
  }

  // send it with swapped destinations and sources
  int ret = csp_sendto(packet->id.pri, packet->id.src, packet->id.sport, packet->id.dport, 0, packet, 0);
  if(ret != CSP_ERR_NONE) {
      csp_log_error("Failed to send CSP reply!");
    csp_buffer_free_safe(packet);
  }
  return(ret);
}

int csp_rpl_buffer(csp_packet_t *packet, void *reply, size_t reply_size) {
  csp_packet_t *reply_packet = csp_buffer_get_safe(reply_size);
  if(reply_packet == NULL) {
      csp_log_error("csp_buffer_get NULL!");
      return(CSP_ERR_NOMEM);
  }
  reply_packet->length = reply_size;
  reply_packet->id.ext = packet->id.ext;
  memcpy(reply_packet->data, reply, reply_size);

  // free the original packet, we don't need it anymore
  csp_buffer_free_safe(packet);

  // if this goes wrong, csp_rpl will free the reply packet
  return(csp_rpl(reply_packet));
}
