/*
 * drv_MMC5883.c
 *
 *  Spacemanic
 */

#include "drv_MMC5983.h"
#include <inttypes.h>
#include "csp/arch/csp_thread.h"
#include "definitions.h"
#include "onboard_sensors.h"

namespace onboard_sens {
    ERRORS set_MMC5983_control_register(uint8_t reg, uint8_t cmd) {
        ERRORS result = ST_OK;
        if (reg <= 3U) {
            uint8_t commands[2];
            switch (static_cast<int>(reg)) {
                case 0:
                    commands[0] = reg_MMC5983_ctrl_0;
                    break;
                case 1:
                    commands[0] = reg_MMC5983_ctrl_1;
                    break;
                case 2:
                    commands[0] = reg_MMC5983_ctrl_2;
                    break;
                case 3:
                    commands[0] = reg_MMC5983_ctrl_3;
                    break;
                default:
                    commands[0] = reg_MMC5983_ctrl_0;
                    break;
            }
            commands[1] = cmd;
            onboard_sens::set_status_in_progress();
            if (!TWIHS1_Write(addr_MMC5983, commands, 2U)) {
                LOG_PRINT(LOG_LVL_ERROR, "MMC cr1 wr err L%d", __LINE__);
                result = ERR_ERROR;
            } else {
                bool timeout = false;;
                if (!onboard_sens::wait_till_status(timeout)) {
                    if (timeout) {
                        LOG_PRINT(LOG_LVL_ERROR, "MMC timeout comm");
                        result = ERR_TIMEOUT;
                    } else {
                        LOG_PRINT(LOG_LVL_ERROR, "MMC error comm");
                        result = ERR_ERROR;
                    }
                }
            }
        } else {
            result = ERR_ERROR;
        }

        return result;
    }

    ERRORS reset_MMC5983() {
        uint8_t cmd = (1 << 7);
        return set_MMC5983_control_register(1U, cmd);
    }

    ERRORS MMC5983_initiate_single_mag_and_temp_measurement() {
        uint8_t cmd = ((1 << 0) | (1 << 1));
        return set_MMC5983_control_register(0U, cmd);
    }

    ERRORS MMC5983_initiate_single_mag_measurement() {
        uint8_t cmd = (1 << 0);
        return set_MMC5983_control_register(0U, cmd);
    }

    ERRORS MMC5983_initiate_single_temp_measurement() {
        uint8_t cmd = (1 << 1);
        return set_MMC5983_control_register(0U, cmd);
    }

    uint8_t get_MMC5983_status() {
        uint8_t response = 'X'; // X is not supposed to be returned
        uint8_t cmd = reg_MMC5983_status;

        onboard_sens::set_status_in_progress();
        if (!TWIHS1_WriteRead(addr_MMC5983, &cmd, 1U, &response, 1U)) {
            LOG_PRINT(LOG_LVL_ERROR, "MMC stat R err L%d", __LINE__);
        } else {
            bool timeout = false;;
            if (!onboard_sens::wait_till_status(timeout)) {
                if (timeout) {
                    LOG_PRINT(LOG_LVL_ERROR, "MMC timeout comm");
                } else {
                    LOG_PRINT(LOG_LVL_ERROR, "MMC error comm");
                }
            }
        }

        return response; // return the status register value itself
    }

    ERRORS get_MMC5983_raw_XYZ_values(uint32_t *raw_X, uint32_t *raw_Y, uint32_t *raw_Z) {
        uint8_t response[7]; // one predefined array for command and reply from the bus
        uint8_t cmd = reg_MMC5983_X_L;

        uint8_t tmt = 11;
        while ((get_MMC5983_status() & 1) == 0 && --tmt) {
            csp_sleep_ms(10);
        }
        if (!tmt) {
            LOG_PRINT(LOG_LVL_ERROR, "MMC rd tmt!L%d", __LINE__);
            return ERR_TIMEOUT;
        }

        onboard_sens::set_status_in_progress();
        if (!TWIHS1_WriteRead(addr_MMC5983, &cmd, 1U, response, 7U)) {
            LOG_PRINT(LOG_LVL_ERROR, "MMC stat R err L%d", __LINE__);
            return ERR_ERROR;
        } else {
            bool timeout = false;;
            if (!onboard_sens::wait_till_status(timeout)) {
                if (timeout) {
                    LOG_PRINT(LOG_LVL_ERROR, "MMC timeout comm");
                } else {
                    LOG_PRINT(LOG_LVL_ERROR, "MMC error comm");
                }
                return ERR_ERROR;
            }
        }

        *raw_X =
                ((uint32_t) response[0] << 10) | ((uint32_t) response[1] << 2) | (((uint32_t) response[6] & 0xc0) >> 6);
        *raw_Y =
                ((uint32_t) response[2] << 10) | ((uint32_t) response[3] << 2) | (((uint32_t) response[6] & 0x30) >> 4);
        *raw_Z =
                ((uint32_t) response[4] << 10) | ((uint32_t) response[5] << 2) | (((uint32_t) response[6] & 0x0c) >> 2);
        return ST_OK;
    }

    ERRORS get_MMC5983_raw_offset_values(uint32_t *raw_X_off, uint32_t *raw_Y_off, uint32_t *raw_Z_off) {
        ERRORS e = ST_OK;
        uint32_t mag_X_1 = 0U;
        uint32_t mag_X_2 = 0U;
        uint32_t mag_Y_1 = 0U;
        uint32_t mag_Y_2 = 0U;
        uint32_t mag_Z_1 = 0U;
        uint32_t mag_Z_2 = 0U;

        // SET operation
        e = set_MMC5983_control_register(0U, 1U << 3);
        if (e != ST_OK) {
            return e;
        }
        csp_sleep_ms(10U);
        // measure
        e = MMC5983_initiate_single_mag_measurement();
        if (e != ST_OK) {
            return e;
        }
        e = get_MMC5983_raw_XYZ_values(&mag_X_1, &mag_Y_1, &mag_Z_1);
        if (e != ST_OK) {
            return e;
        }

        // SET turned off
        e = set_MMC5983_control_register(0U, 0U);
        if (e != ST_OK) {
            return e;
        }
        csp_sleep_ms(10);

        // RESET operation
        e = set_MMC5983_control_register(0U, 1 << 4);
        if (e != ST_OK) {
            return e;
        }
        csp_sleep_ms(10);
        // measurement
        e = MMC5983_initiate_single_mag_measurement();
        if (e != ST_OK) {
            return e;
        }
        e = get_MMC5983_raw_XYZ_values(&mag_X_2, &mag_Y_2, &mag_Z_2);
        if (e != ST_OK) {
            return e;
        }
        // RESET turned off
        e = set_MMC5983_control_register(0U, 0U);
        if (e != ST_OK) {
            return e;
        }

        *raw_X_off = (uint32_t) (((uint32_t) mag_X_1 + (uint32_t) mag_X_2) / 2U);
        *raw_Y_off = (uint32_t) (((uint32_t) mag_Y_1 + (uint32_t) mag_Y_2) / 2U);
        *raw_Z_off = (uint32_t) (((uint32_t) mag_Z_1 + (uint32_t) mag_Z_2) / 2U);
        return ST_OK;
    }

    ERRORS get_MMC5983_temp(int16_t *temp) {
        ERRORS result = ST_OK;
        uint8_t response[1] = {};
        uint8_t cmd = reg_MMC5983_temp;

        uint8_t tmt = 11U;
        while ((get_MMC5983_status() & (1 << 1)) == 0 && --tmt) {
            csp_sleep_ms(10U);
        }

        if (!tmt) {
            LOG_PRINT(LOG_LVL_ERROR, "MMC rd tmt!L%d", __LINE__);
            result = ERR_TIMEOUT;
        } else {
            onboard_sens::set_status_in_progress();
            if (!TWIHS1_WriteRead(addr_MMC5983, &cmd, 1U, response, 1U)) {
                LOG_PRINT(LOG_LVL_ERROR, "MMC stat R err L%d", __LINE__);
                result = ERR_ERROR;
            } else {
                bool timeout = false;;
                if (!onboard_sens::wait_till_status(timeout)) {
                    if (timeout) {
                        LOG_PRINT(LOG_LVL_ERROR, "MMC timeout comm");
                    } else {
                        LOG_PRINT(LOG_LVL_ERROR, "MMC error comm");
                    }
                    result = ERR_ERROR;
                } else {
                    *temp = (int16_t) (((uint32_t) response[0] * 10000U) / 125U) - 7500;
                }
            }
        }
        return result;
    }
}