//
// Created by zz on 21.6.24.
//

#ifndef FW_DT_GLOBALS_H
#define FW_DT_GLOBALS_H

#define MODEL "Deepthought"
#define DEFAULT_RTABLE_IFACE "CAN"

#include "onboard_sensors.h"

namespace global {
    extern bool init_complete;

    //extern storage::mount_point_t mount_points[MAX_MOUNT_POINTS];

    extern onboard_sens::cMagmeter magmeter;
    extern onboard_sens::cIMU imu;

    extern bool uart_console_blocked_receiving;
    extern uint32_t last_uart_receive;
    extern bool uart_console_dont_send_cursor;
    extern bool lua_console_active;
    extern int16_t internal_temp;
    extern uint32_t chip_UID[4];
}

#endif //FW_DT_GLOBALS_H
