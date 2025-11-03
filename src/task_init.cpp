#include <FreeRTOS.h>
#include <task.h> // FREERTOS task
#include "tasks.h"
#include "definitions.h"
#include "storage.h"

// ----- csp library ------
#include "csp/csp_callbacks.h"

#include "tasks.h"
#include "task_sm_cli.h"

// I2C interface
#include "csp/csp_i2c.h"
#include <csp/drivers/i2c_freertos.h>
// CAN interface
#include "csp/csp_can.h"
#include <csp/drivers/can_freertos.h>
// KISS interface
#include "csp/csp_kiss.h"
#include <csp/drivers/usart_kiss_freertos.h>
// others
#include <csp/arch/csp_system.h>
#include "csp/csp_router.h"
#include "csp/csp_server.h"

//conf mgmt
#include "def_rtable.h"
#include "globals.h"
#include "task_mgmt.h"
//protocubite

namespace global{
    bool init_complete = false;
    bool uart_console_blocked_receiving = false;
    uint32_t last_uart_receive = 0U;
    bool uart_console_dont_send_cursor = false;
    bool lua_console_active = false;
    onboard_sens::cMagmeter magmeter = {};
    onboard_sens::cIMU imu = {};
    int16_t internal_temp = 0;
    uint32_t chip_UID[4];
}

namespace tasks {
    void init_common() {

        LOG_MESSAGE_L(LOG_LVL_ERROR, "Initializing task: common");
        BaseType_t task_ret = xTaskCreate(task_common, "common",
                                          TASK_COMMON_STACK, NULL,
                                          TASK_COMMON_PRIO, NULL);

        if (task_ret != pdPASS) {
            LOG_MESSAGE(LOG_LVL_ERROR, "... FAILED!");
        } else {
            LOG_MESSAGE(LOG_LVL_ERROR, "... OK");
        }
    }

    void init_sm_cli() {
        LOG_MESSAGE_L(LOG_LVL_ERROR, "Initializing task: SM CLI");
        BaseType_t task_ret = xTaskCreate(sm_cli::task_sm_cli, "sm_cli",
                                          TASK_SM_CLI_STACK, NULL,
                                          TASK_SM_CLI_PRIO, NULL);

        if (task_ret != pdPASS) {
            LOG_MESSAGE(LOG_LVL_ERROR, "... FAILED!");
        } else {
            LOG_MESSAGE(LOG_LVL_ERROR, "... OK");
        }
    }


    void init_router() {
        LOG_MESSAGE_L(LOG_LVL_ERROR, "Initializing task: router");
        BaseType_t task_ret = xTaskCreate(task_csp_rtr, "router",
                                          TASK_CSP_RTR_STACK, NULL,
                                          TASK_CSP_RTR_PRIO, NULL);

        if (task_ret != pdPASS) {
            LOG_MESSAGE(LOG_LVL_ERROR, "... FAILED!");
        } else {
            LOG_MESSAGE(LOG_LVL_ERROR, "... OK");
        }
    }

    bool init_csp() {
        bool result = true;
        uint8_t address = CSP_NODE_ADDR;

        // Load logging levels from boot configuration
        // for CSP lib
        csp_debug_set_level(CSP_ERROR, true);
        csp_debug_set_level(CSP_WARN, true);
        csp_debug_set_level(CSP_INFO, true);
        csp_debug_set_level(CSP_BUFFER, false);
        csp_debug_set_level(CSP_PACKET, false);
        csp_debug_set_level(CSP_PROTOCOL, false);
        csp_debug_set_level(CSP_LOCK, false);

        csp_debug_hook_set(csp_debug_handler); // all csp messages before this point will not be printed

        csp_log_info("Initialising CSP...node address:%d", CSP_NODE_ADDR);

        /* Init CSP with address and default settings */
        csp_conf_t csp_conf;
        csp_conf_get_defaults(&csp_conf);
        csp_conf.address = address;
        static char model[CSP_MODEL_LEN];
        snprintf(model, CSP_MODEL_LEN - 1, "%s", MODEL);
        model[CSP_MODEL_LEN - 1] = '\0'; // ensure terminated

        csp_conf.hostname = CSP_HOSTNAME_DEFAULT;
        csp_conf.model = model;
        csp_conf.revision = DT_GIT_REV;
        csp_conf.buffer_data_size = 400U;
        csp_conf.buffers = 32U;
        csp_conf.port_max_bind = 32U;
        csp_conf.conn_max = 16U;
        csp_conf.conn_queue_length = 16U;
        csp_conf.fifo_length = 32U;
        csp_conf.routing_allowed = true;

        csp_sys_set_reboot(csp_cb_reboot);

        int error = csp_init(&csp_conf);
        if (error != CSP_ERR_NONE) {
            csp_log_error("csp_init() FAILED, error: %d", error);
        }

        /* Start router task */
        if (csp_route_start_task(500U, 0U) != CSP_ERR_NONE) {
            csp_log_error("csp route start task error!");
        }

        //csp_iface_t *default_iface = NULL;
        // ---------------------- I2C interface ---------------------------------
        auto I2C_bitrate_kbps = (uint16_t) 100U;

        // init i2c interface, hand over callbacks for hardware specific rx, tx and init
        error = csp_i2c_freertos_open_and_add_interface(&csp_i2c::init, &csp_i2c::tx_frame, &csp_i2c::handle_rx, "I2C",
                                                        "I2C", CSP_NODE_ADDR, I2C_bitrate_kbps,
                                                        TASK_I2C_STACK, TASK_I2C_PRIO, NULL);
        if (error != CSP_ERR_NONE) {
            csp_log_error("FAILED to init I2C interface, error: %d", error);
            result = false;
        }
        // ---------------------- KISS interface ---------------------------------
        // DT - RS-485
        auto RS485_bitrate = (uint32_t) 38400U;

        const csp_usart_conf_t kiss_conf1 = {
                .iface_name = "RS485",
                .baudrate = RS485_bitrate,
                .databits = 8U,
                .stopbits = 1U,
                .paritysetting = 0U,
                .checkparity = 0U
        };

        // init kiss interface, hand over callbacks for hardware specific rx, tx and init
        error = csp_rtos_usart_open_and_add_kiss_interface(&csp_kiss_USART2_open, &csp_kiss_USART2_tx_frame,
                                                           &csp_kiss_USART2_handle_rx, &kiss_conf1,
                                                           TASK_KISS_RS485_STACK,
                                                           TASK_KISS_RS485_PRIO, NULL);
        if (error != CSP_ERR_NONE) {
            csp_log_error("FAILED to init KISS interface '%s', error: %d", kiss_conf1.iface_name, error);
            result = false;
        }
        // DT - RS-422-A
        auto RS422_bitrate = (uint32_t) 115200U;

        const csp_usart_conf_t kiss_conf2 = {
                .iface_name = "RS422",
                .baudrate = RS422_bitrate,
                .databits = 8u,
                .stopbits = 1u,
                .paritysetting = 0u,
                .checkparity = 0u
        };

        // init kiss interface, hand over callbacks for hardware specific rx, tx and init
        error = csp_rtos_usart_open_and_add_kiss_interface(&csp_kiss_UART1_open, &csp_kiss_UART1_tx_frame,
                                                           &csp_kiss_UART1_handle_rx, &kiss_conf2,
                                                           TASK_KISS_RS422_STACK,
                                                           TASK_KISS_RS422_PRIO, NULL);
        if (error != CSP_ERR_NONE) {
            csp_log_error("FAILED to KISS interface '%s', error: %d", kiss_conf2.iface_name, error);
            result = false;
        }
        // -----------------------------------------------------------------------

        auto CAN_bitrate_kbps = (uint16_t) 1000U;
        // init can open interface, hand over callbacks for hardware specific rx, tx and init
        error = csp_can_freertos_open_and_add_interface(&csp_can_init, &csp_can_tx_frame, &csp_can_handle_rx, "can_if",
                                                        CSP_IF_CAN_DEFAULT_NAME, CAN_bitrate_kbps, false,
                                                        TASK_CAN_STACK, TASK_CAN_PRIO, NULL);
        if (error != CSP_ERR_NONE) {
            csp_log_error("FAILED to add CAN interface [%s], error: %d", "can_if", error);
            result = false;
        }

        // load conf rtable from defined file (rtable.conf)
        char rtable[600];
        strncpy(rtable, CSP_RTABLE_DEFAULT, 600);
        error = csp_rtable_load(rtable);
        if (error < 1) {
            csp_log_error("csp_rtable_load(%s) FAILED, error: %d", rtable, error);
            result = false;
        }


#if (CSP_DEBUG)
        csp_log_protocol("Connection table:");
        csp_conn_print_table();

        csp_log_protocol("Interfaces:");
        csp_route_print_interfaces();

        csp_log_protocol("Route table:");
        //csp_rtable_print();
#endif
        return result;
    }

    void init_server() {
        LOG_MESSAGE_L(LOG_LVL_INFO, "Initializing task: csp_server");
        BaseType_t task_ret = xTaskCreate(task_csp_server, "server",
                                          TASK_CSP_SRV_STACK, nullptr,
                                          TASK_CSP_SRV_PRIO, nullptr);

        if (task_ret != pdPASS) {
            LOG_MESSAGE(LOG_LVL_ERROR, "... FAILED!");
        } else {
            LOG_MESSAGE(LOG_LVL_INFO, "... OK");
        }
    }


    void init_magmeter() {
#ifdef DEBUG
        // mag_set_logging(1);
#endif
        BaseType_t task_ret = 0L; /* xTaskCreate(thread_mag, "mag",
                                      TASK_MAG_STACK, NULL,
                                      TASK_MAG_PRIO, NULL); HARMONY_MIGRATION TODO */

        if (task_ret != pdPASS) {
            LOG_MESSAGE(LOG_LVL_ERROR, "Cannot create magmeter task");
        } else {
            LOG_MESSAGE(LOG_LVL_INFO, "task mag inited");
        }
    }

    void print_reset_cause()
    {
        auto reset_cause = RSTC_ResetCauseGet();
        LOG_PRINT_L(LOG_LVL_INFO, "Last reset cause was: ");
        switch (reset_cause)
        {
            case RSTC_GENERAL_RESET:
                LOG_PRINT(LOG_LVL_INFO, "general");
            break;
            case RSTC_BACKUP_RESET:
            LOG_PRINT(LOG_LVL_INFO, "backup");
            break;
            case RSTC_WATCHDOG_RESET:
            LOG_PRINT(LOG_LVL_INFO, "WDT");
            break;
            case RSTC_SOFTWARE_RESET:
            LOG_PRINT(LOG_LVL_INFO, "software");
            break;
            case RSTC_USER_RESET:
            LOG_PRINT(LOG_LVL_INFO, "user");
            break;
        default:
            LOG_PRINT(LOG_LVL_INFO, "unknown");
        }
    }

    void task_init(void *param) {
        (void) param;
        const char *mount_path = "FRAM0";
//        storage::format_device(mount_path);
        if (storage::mount_device(mount_path)) {
            LOG_PRINT(LOG_LVL_ALWAYS, "Mounted %s!", mount_path);
        } else {
            LOG_PRINT(LOG_LVL_ERROR, "FAILED to mount %s!", mount_path);
        }
        /*const char *mount_path2 = "FLASH0";
        if (storage::mount_device(mount_path2)) {
            LOG_PRINT(LOG_LVL_INFO, "Mounted %s!", mount_path2);
        } else {
            LOG_PRINT(LOG_LVL_INFO, "FAILED to mount %s!", mount_path2);
        }*/

        // for system, till this point it is set to LOG_LVL_ERROR
        LOG_LevelSet(LOG_LVL_ERROR);

        print_reset_cause();

        set_logging_to_file(false);
        set_lfs_logging(false);

        WDT_Clear();
        // log_init();
        if (!init_csp()) {
            LOG_MESSAGE(LOG_LVL_INFO, "!----- CSP INIT FAILED -----!");
        }
        init_router();
        WDT_Clear();
        init_server();
        init_common();
        WDT_Clear();
        init_sm_cli();
        WDT_Clear();
        WDT_Clear();

        global::init_complete = true;

        vTaskDelete(nullptr);
        __unreachable(); // should never reach, because task is deleted in command before
    }
}
