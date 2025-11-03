/*
 * drv_ICM42688.c
 *
 *  Created on: Jul 11, 2022
 *      Author: marce
 */

#include <inttypes.h>
#include "drv_ICM42688.h"
#include "ICM42688_register_map.h"
#include "csp/arch/csp_thread.h"

#include "definitions.h"
#include "onboard_sensors.h"

static volatile uint8_t usedEndian;

namespace onboard_sens{

        void inv_icm426xx_format_data(const uint8_t endian, const uint8_t *in, uint16_t *out) {
            if (endian == ICM426XX_INTF_CONFIG0_DATA_BIG_ENDIAN)
                *out = ((uint16_t) in[0] << 8) | (uint16_t) in[1];
            else
                *out = ((uint16_t) in[1] << 8) | (uint16_t) in[0];
        }

        ERRORS set_icm426xx_bank(uint8_t bank) {
            ERRORS result = ST_OK;
            uint8_t cmd[2];
            cmd[0] = MPUREG_REG_BANK_SEL;
            cmd[1] = bank;
            onboard_sens::set_status_in_progress();
            if (!TWIHS1_Write(addr_ICM42688, cmd, 2U)) {
                LOG_PRINT(LOG_LVL_ERROR, "ICM stat S err %d", __LINE__);
                result = ERR_ERROR;
            }else{
                bool timeout = false;;
                if (!onboard_sens::wait_till_status(timeout)) {
                    if (timeout) {
                        LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                        result = ERR_TIMEOUT;
                    } else {
                        LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                        result = ERR_ERROR;
                    }
                }
            }
            return result;
        }

        uint8_t get_icm426xx_status() {
            uint8_t response = 'X';
            uint8_t cmd = MPUREG_INT_STATUS;

            // move ICM pointer
            onboard_sens::set_status_in_progress();
            if (!TWIHS1_WriteRead(addr_ICM42688, &cmd, 1U, &response, 1U)) {
                LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                return response;
            }else{
                bool timeout = false;
                if (!onboard_sens::wait_till_status(timeout)) {
                    if (timeout) {
                        LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");

                    } else {
                        LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                    }
                }
            }
            return (uint8_t) response; // return response for later processing
        }

        ERRORS get_icm426xx_raw_temp(uint16_t *raw_temp, bool status_check=true) {
            uint8_t int_status;
            uint8_t temperature[2];
            ERRORS result = ST_OK;

            if(status_check) {
                /* Ensure data ready status bit is set */
                int_status = get_icm426xx_status();
            }
            if (!status_check || (int_status & BIT_INT_STATUS_DRDY)) {
                uint8_t cmd = MPUREG_TEMP_DATA0_UI; // move ICM ponter to temperature data
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_WriteRead(addr_ICM42688, &cmd, 1U, temperature, 2U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    return ERR_ERROR;
                }else{
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }else{
                        inv_icm426xx_format_data(ICM426XX_INTF_CONFIG0_DATA_BIG_ENDIAN, temperature, raw_temp);
                    }
                }
            }else{
                result = ERR_TIMEOUT;
            }

            return result;
        }

        ERRORS get_icm426xx_raw_gyr(int16_t *gyr_x, int16_t *gyr_y, int16_t *gyr_z, bool status_check=true) {
            uint8_t int_status;
            uint8_t gyro[6];
            ERRORS result = ST_OK;

            if(status_check) {
                /* Ensure data ready status bit is set */
                int_status = get_icm426xx_status();
            }
            if (!status_check || (int_status & BIT_INT_STATUS_DRDY)) {
                uint8_t cmd = MPUREG_GYRO_DATA_X0_UI; // move ICM ponter to accel data
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_WriteRead(addr_ICM42688, &cmd, 1U, gyro, 6U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    result = ERR_ERROR;
                }else{
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }else{
                        inv_icm426xx_format_data(ICM426XX_INTF_CONFIG0_DATA_BIG_ENDIAN, &gyro[0], (uint16_t *) gyr_x);
                        inv_icm426xx_format_data(ICM426XX_INTF_CONFIG0_DATA_BIG_ENDIAN, &gyro[2], (uint16_t *) gyr_y);
                        inv_icm426xx_format_data(ICM426XX_INTF_CONFIG0_DATA_BIG_ENDIAN, &gyro[4], (uint16_t *) gyr_z);
                    }
                }
            }else{
                result= ERR_TIMEOUT;
            }
            return result;
        }

        ERRORS get_icm426xx_raw_acc(int16_t *acc_x, int16_t *acc_y, int16_t *acc_z, bool status_check=true) {
            uint8_t int_status;
            uint8_t accel[6];
            ERRORS result = ST_OK;

            if(status_check) {
                /* Ensure data ready status bit is set */
                int_status = get_icm426xx_status();
            }
            if (!status_check || (int_status & BIT_INT_STATUS_DRDY)) {
                uint8_t cmd = MPUREG_ACCEL_DATA_X0_UI; // move ICM ponter to accel data
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_WriteRead(addr_ICM42688, &cmd, 1U, accel, 6U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    result= ERR_ERROR;
                }else{
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }else{
                        inv_icm426xx_format_data(ICM426XX_INTF_CONFIG0_DATA_BIG_ENDIAN, &accel[0], (uint16_t *) acc_x);
                        inv_icm426xx_format_data(ICM426XX_INTF_CONFIG0_DATA_BIG_ENDIAN, &accel[2], (uint16_t *) acc_y);
                        inv_icm426xx_format_data(ICM426XX_INTF_CONFIG0_DATA_BIG_ENDIAN, &accel[4], (uint16_t *) acc_z);
                    }
                }
            }else{
                result= ERR_TIMEOUT;
            }

            return result;
        }

        ERRORS get_icm426xx_raw_data(int16_t raw_acc[3], int16_t raw_gyr[3], uint16_t *raw_temp) {
            ERRORS result = ST_OK;

            /* Ensure data ready status bit is set */
            uint8_t int_status = get_icm426xx_status();
            if ((int_status & BIT_INT_STATUS_DRDY)!=0) {

                if(get_icm426xx_raw_temp(raw_temp, false) != ST_OK){
                    result = ERR_ERROR;
                }
                if(get_icm426xx_raw_acc(&raw_acc[0], &raw_acc[1], &raw_acc[2], false) != ST_OK){
                    result = ERR_ERROR;
                }
                if(get_icm426xx_raw_gyr(&raw_gyr[0], &raw_gyr[1], &raw_gyr[2], false) != ST_OK){
                    result = ERR_ERROR;
                }
            }
            return result;
        }

        ERRORS reset_icm426xx() {
            uint8_t data[2];
            uint8_t intf_cfg4_reg;
            uint8_t intf_cfg6_reg;
            ERRORS result = ST_OK;

            //// Preserve communication link cfg
            set_icm426xx_bank(1);
            data[0] = MPUREG_INTF_CONFIG4_B1;
            onboard_sens::set_status_in_progress();
            if (!TWIHS1_WriteRead(addr_ICM42688, data, 1U, data, 1U)) {
                LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                result= ERR_ERROR;
            }else{
                bool timeout = false;;
                if (!onboard_sens::wait_till_status(timeout)) {
                    if (timeout) {
                        LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                        result = ERR_TIMEOUT;
                    } else {
                        LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                        result = ERR_ERROR;
                    }
                }
            }

            if(result == ST_OK) {
                intf_cfg4_reg = data[0];
                data[0] = MPUREG_INTF_CONFIG6_B1;
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_WriteRead(addr_ICM42688, data, 1U, data, 1U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    return ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }
                }
            }
            if(result == ST_OK) {
                intf_cfg6_reg = data[0];
                set_icm426xx_bank(0);

                //// Perform RESET
                data[0] = MPUREG_DEVICE_CONFIG;
                data[1] = ICM426XX_DEVICE_CONFIG_RESET_EN;
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_Write(addr_ICM42688, data, 2U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    return ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }
                }
                csp_sleep_ms(10U); // let it reset
            }

            if(result == ST_OK) {
                //// Restore communication bus config
                set_icm426xx_bank(1);
                data[0] = MPUREG_INTF_CONFIG4_B1;
                data[1] = intf_cfg4_reg;
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_Write(addr_ICM42688, data, 2U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    return ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }
                }
            }

            if(result == ST_OK) {
                //// Check RESET DONE
                data[0] = MPUREG_INT_STATUS;
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_WriteRead(addr_ICM42688, data, 1U, data, 1U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    return ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }
                }
            }

            if (0 == (data[0] & BIT_INT_STATUS_RESET_DONE)) {
                result= ERR_ERROR; // RESET was not DONE
            }

            if(result == ST_OK) {
                //// Restore some more config
                set_icm426xx_bank(1);
                data[0] = MPUREG_INTF_CONFIG6_B1;
                data[1] = intf_cfg6_reg;
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_Write(addr_ICM42688, data, 2U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    result= ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }
                }
            }

            if(result == ST_OK) {
                //// Configure FSYNC on INT2=pin 9 (TODO but why?)
                data[0] = MPUREG_INTF_CONFIG5_B1;
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_WriteRead(addr_ICM42688, data, 1U, data, 1U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    return ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }
                }
            }

            if(result == ST_OK) {
                data[0] &= (uint8_t) ~BIT_INTF_CONFIG5_GPIO_PAD_SEL_MASK;
                data[0] |= (1 << BIT_INTF_CONFIG5_GPIO_PAD_SEL_POS);
                data[1] = data[0]; // new value
                data[0] = MPUREG_INTF_CONFIG5_B1;
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_Write(addr_ICM42688, data, 2U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    return ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }
                }
                set_icm426xx_bank(0);
            }

            if(result == ST_OK) {
                //// Read and set endianness for further processing
                data[0] = MPUREG_INTF_CONFIG0;
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_WriteRead(addr_ICM42688, data, 1U, data, 1U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    return ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }
                }

                usedEndian = data[0] & BIT_DATA_ENDIAN_MASK; // save the received endian information

            }
            return result;
        }

        ERRORS init_icm426xx(uint8_t gyr_dps, uint8_t gyr_odr, uint8_t acc_rng, uint8_t acc_odr) {
            uint8_t cmd[2];
            ERRORS result = ST_OK;

            // reset
            result= reset_icm426xx();
            csp_sleep_ms(11);

            if(result == ST_OK) {
                // check who_am_i
                cmd[0] = MPUREG_WHO_AM_I;
                set_icm426xx_bank(0);
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_WriteRead(addr_ICM42688, cmd, 1U, cmd, 1U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    return ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    } else {
                        if (cmd[0] != ICM_WHOAMI) {
                            result = ERR_ERROR;
                        }
                    }
                }
            }



            if(result == ST_OK) {
                // turn on in low noise mode
                cmd[0] = MPUREG_PWR_MGMT_0;
                cmd[1] = 0x0F;
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_Write(addr_ICM42688, cmd, 2U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    return ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }
                }
            }

            if(result == ST_OK) {
                // set accel scale
                set_icm426xx_bank(0);

                cmd[0] = MPUREG_ACCEL_CONFIG0;
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_WriteRead(addr_ICM42688, cmd, 1U, cmd, 1U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    return ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }
                }
            }

            uint8_t fssel = acc_rng;
            if(result == ST_OK) {
                cmd[1] = (cmd[0] & 0x1F) | (fssel << 5);
                cmd[0] = MPUREG_ACCEL_CONFIG0;
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_Write(addr_ICM42688, cmd, 2U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    return ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }
                }
            }
            uint8_t odr = ICM_odr12_5;
            if(result == ST_OK) {
                // set accel output data rate
                set_icm426xx_bank(0);
                cmd[0] = MPUREG_ACCEL_CONFIG0;
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_WriteRead(addr_ICM42688, cmd, 1U, cmd, 1U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    return ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }
                }
            }

            if(result == ST_OK) {
                cmd[1] = (cmd[0] & 0xF0) | odr;
                cmd[0] = MPUREG_ACCEL_CONFIG0;
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_Write(addr_ICM42688, cmd, 2U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    result = ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }
                }
            }


            if(result == ST_OK) {
                // set gyro scale
                set_icm426xx_bank(0);

                cmd[0] = MPUREG_GYRO_CONFIG0;
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_WriteRead(addr_ICM42688, cmd, 1U, cmd, 1U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    return ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }
                }
            }

            if(result == ST_OK) {
                fssel = ICM_Gyro_dps250;
                cmd[1] = (cmd[0] & 0x1F) | (fssel << 5);
                cmd[0] = MPUREG_GYRO_CONFIG0;
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_Write(addr_ICM42688, cmd, 2U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    return ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }
                }
            }

            if(result == ST_OK) {
                // set gyro output data rate
                odr = ICM_odr12_5;
                set_icm426xx_bank(0);
                cmd[0] = MPUREG_GYRO_CONFIG0;
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_WriteRead(addr_ICM42688, cmd, 1U, cmd, 1U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    return ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }
                }
            }

            if(result == ST_OK) {
                cmd[1] = (cmd[0] & 0xF0) | odr;
                cmd[0] = MPUREG_GYRO_CONFIG0;
                onboard_sens::set_status_in_progress();
                if (!TWIHS1_Write(addr_ICM42688, cmd, 2U)) {
                    LOG_PRINT(LOG_LVL_ERROR, "ICM e%s!", __LINE__);
                    return ERR_ERROR;
                } else {
                    bool timeout = false;;
                    if (!onboard_sens::wait_till_status(timeout)) {
                        if (timeout) {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM timeout comm");
                            result = ERR_TIMEOUT;
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "ICM error comm");
                            result = ERR_ERROR;
                        }
                    }
                }
            }

            return ST_OK;
        }

}