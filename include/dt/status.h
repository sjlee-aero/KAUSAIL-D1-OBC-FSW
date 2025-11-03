/**
 * Status codes definition for CSP responses
 */

#ifndef _DT_STATUS_H
#define _DT_STATUS_H

// status codes
#define DT_ERR_NONE                        (0)
#define DT_ERR_UNKNOWN                     (-1)
#define DT_ERR_INVALID_MAGIC_NUMBER        (-2)
#define DT_ERR_HOSTNAME_TOO_LONG           (-3)
// -4 is ERR_BUSY in VAC
// -5 is ERR_DISARMED in VAC
// -6 is ERR_INVALID_ARG in VAC
// -7 is ERR_TIMEOUT in VAC
// -8 is ERR_NODE_UNUSED in VAC
#define DT_ERR_NOT_IMPLEMENTED             (-9)
#define DT_ERR_VALUE_OUT_OF_RANGE          (-10)
#define DT_ERR_PAYLOADS(x)                 ((int8_t)(-20 - (x)))
#define DT_ERR_BL(x)                       ((int8_t)(-40 + (x)))
#define DT_ERR_PERSIST(x)                  ((int8_t)(-60 + (x)))
#define DT_ERR_CSP(x)                      ((int8_t)(-80 - (x)))
#define DT_ERR_QF(x)                      ((int8_t)(-100 - (x)))

// ~~~ error code groups - maximum of 20 entries per group! ~~~

// Bootloader errors
#define BL_ERR_NONE                         (0)
#define BL_ERR_UNKNOWN                      (-1)
#define BL_ERR_INVALID_MAGIC_NUMBER         (-2)
#define BL_ERR_INVALID_APP_CRC              (-3)
#define BL_ERR_INVALID_APP_LEN              (-4)
#define BL_ERR_INVALID_APP_START            (-5)
#define BL_ERR_DATA_TOO_LONG                (-6)
#define BL_ERR_PERSIST                      (-7)
#define BL_ERR_BAD_ARG                      (-8)
#define BL_ERR_INTERNAL                     (-9)
#define BL_ERR_CELLS_DIRTY                  (-10)
#define BL_ERR_NOT_IMPLEMENTED              (-11)
#define BL_ERR_MISALIGNED_BYTES             (-12)

// QSPI Flash errors
#define QF_ERR_NONE      (0)
#define QF_ERR_UNKNOWN   (-1)
#define QF_ERR_INVALID (-2)
#define QF_ERR_IO        (-3)

#endif //_DT_STATUS_H
