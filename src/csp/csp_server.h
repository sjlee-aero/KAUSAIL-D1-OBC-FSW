#ifndef _DT_CSP_SERVER_H
#define _DT_CSP_SERVER_H


/** Payload BL commands CSP destination port */
#define BL_DST_PORT 8

/** SM_CLI destination port */
#define DT_SM_CLI_DST_PORT 7

/** DT_HK CSP destination port */
#define DT_HK_DST_PORT 24

/**  DT_STORAGE CSP destination port */
#define DT_STORAGE_DST_PORT 25

/**  DT_PROTOCUBITE destination port */
#define DT_PROTOCUBITE_DST_PORT 30

/**  GC ID for data transfer */
#define DT_PROTOCUBITE_GC_ADDR 21

enum storage_err_t {
    STORAGE_OK = 0,
    STORAGE_ERROR = 1,
    STORAGE_BAD_REQUEST = 2
};

#define STORAGE_ID_STORE_GENERAL 0

/**
 * Payload "HK_resp"
 *
 * Response from DT OBC - HK data
 */
struct DT_HK_resp {
    // Number of allowed boot attempts, set when issuing the BL GO command and decremented each time BL jumps to app.
    // When exhausted (0), BL disables comm watchdog and stays as if the stay flag was set.
    uint16_t goCounter;
    uint16_t bootCause;
    uint32_t bootCounter; // Lifetime boot counter, for statistics. Incremented each time BL jumps to app.
    float temp; // internal microcontroller temperature in °C
};


void task_csp_server(void *param);
void csp_iwdg_refresh();
bool process_CSP_command(csp_conn_t *conn, csp_packet_t *packet);
void CSP_CLI_send(const char *format, ...);

void svc_hk(csp_packet_t *packet, const csp_conn_t* conn);

#endif