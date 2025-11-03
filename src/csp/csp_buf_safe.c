#include <csp/csp_buf_safe.h>

csp_packet_t* csp_buffer_get_safe(size_t len) {
  if(xPortIsInsideInterrupt()) {
    return(csp_buffer_get_isr(len));
  }
  return(csp_buffer_get(len));
}

void csp_buffer_free_safe(csp_packet_t* packet) {
  if(xPortIsInsideInterrupt()) {
    csp_buffer_free_isr(packet);
  }
  csp_buffer_free(packet);
}