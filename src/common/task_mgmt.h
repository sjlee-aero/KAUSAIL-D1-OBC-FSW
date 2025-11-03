//
// Created by zz on 22.10.24.
//

#ifndef FW_DT_RTASKS_H
#define FW_DT_RTASKS_H

namespace task_mgmt {
    void cmdHandler_rtos(void (*print_tx_cb)(const char *format, ...), bool verbose);
}
void timer0_callback(TC_TIMER_STATUS status, uintptr_t context);


#endif //FW_DT_RTASKS_H
