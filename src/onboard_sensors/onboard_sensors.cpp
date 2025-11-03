//
// Created by zz on 28.11.24.
//
#include "definitions.h"
#include "onboard_sensors.h"
#include "MMC5983/drv_MMC5983.h"
#include "ICM42688/drv_ICM42688.h"
#include "peripheral/afec/plib_afec0.h"

namespace onboard_sens {
    volatile TWIHS1_TRANSFER_STATUS THIHS1_transferStatus = TRANSFER_STATUS_IDLE;
    static int16_t *internal_temp = nullptr;
    static int mmc_default_array[9] ={ 0, -1, 0, -1, 0, 0, 0, 0, -1 };
    static int imu_default_array[9] = { 1, 0, 0, 0, -1, 0, 0, 0, 1 };

    void TWIHS1Callback(uintptr_t context) {
        auto *transferStatus = (TWIHS1_TRANSFER_STATUS *) context;

        if (TWIHS1_ErrorGet() == TWIHS_ERROR_NONE) {
            if (transferStatus) {
                *transferStatus = TRANSFER_STATUS_SUCCESS;
            }
        } else {
            if (transferStatus) {
                *transferStatus = TRANSFER_STATUS_ERROR;
            }
        }
    }

    void set_status_in_progress() {
        THIHS1_transferStatus = TRANSFER_STATUS_IN_PROGRESS;
    }

    bool wait_till_status(bool &timeout) {
        timeout = false;
        uint32_t cnt_timeout = 100U;
        while (THIHS1_transferStatus == TRANSFER_STATUS_IN_PROGRESS) {
            vTaskDelay(pdMS_TO_TICKS(1U)); // wait in 1ms steps
            cnt_timeout--;
            if (cnt_timeout == 0U) {
                timeout = true;
                break;
            }
        }
        bool result =  !timeout && THIHS1_transferStatus == TRANSFER_STATUS_SUCCESS;
        THIHS1_transferStatus = TRANSFER_STATUS_IDLE;
        return result;
    }


    #define AFEC_VREF               (330000) //mV multiplied by x100 for integer logic to avoid floats
    #define TEMP_SLOPE              (233) // mV/°C multiplied by x100 for integer logic to avoid floats
    #define TEMP_OFFSET             (317-25) // 317 was 25°C
    void AFEC0_callback(uint32_t status, uintptr_t ctx)
    {
        auto raw_temp_val = static_cast<int32_t>(AFEC0_ChannelResultGet(AFEC_CH11));
        if (internal_temp!=nullptr)
        {
            *internal_temp = static_cast<int16_t>((raw_temp_val * AFEC_VREF / 4095U)/TEMP_SLOPE) - TEMP_OFFSET;
        }
    }
    void init_sensors(int16_t *internal_temp_ref) {
        //TWIHS1_Initialize // is already called in initialization.c
        internal_temp = internal_temp_ref;
        TWIHS1_CallbackRegister(&TWIHS1Callback, reinterpret_cast<uintptr_t>(&THIHS1_transferStatus));

        AFEC0_CallbackRegister(&AFEC0_callback, NULL);

        AFEC0_ChannelsEnable(AFEC_CH11_MASK);
        AFEC0_ChannelsInterruptEnable(AFEC_INTERRUPT_EOC_11_MASK);

        /* Start ADC conversion */
        AFEC0_ConversionStart();
    }


    void apply_mounting_matrix_i32(const int matrix[9], int32_t raw[3]) {
        unsigned i=0U;
        int16_t data_q30[3]={};

        for (i = 0U; i < 3U; i++) {
            data_q30[i] = (matrix[3 * i + 0] * raw[0]);
            data_q30[i] += (matrix[3 * i + 1] * raw[1]);
            data_q30[i] += (matrix[3 * i + 2] * raw[2]);
        }
        raw[0] = data_q30[0];
        raw[1] = data_q30[1];
        raw[2] = data_q30[2];
    }

    void apply_mounting_matrix_i16(const int matrix[9], int16_t raw[3]) {
        unsigned i=0U;
        int16_t data_q30[3]={};

        for (i = 0U; i < 3U; i++) {
            data_q30[i] = (matrix[3 * i + 0] * raw[0]);
            data_q30[i] += (matrix[3 * i + 1] * raw[1]);
            data_q30[i] += (matrix[3 * i + 2] * raw[2]);
        }
        raw[0] = (int16_t) (data_q30[0]);
        raw[1] = (int16_t) (data_q30[1]);
        raw[2] = (int16_t) (data_q30[2]);
    }


    void handleMMC(cMagmeter *mgmtr) {
        ERRORS result = ST_OK;
        if (!mgmtr->initialized) {
            LOG_PRINT(LOG_LVL_DEBUG, "init MMC");
            //get offsets after boot
            ERRORS res = get_MMC5983_raw_offset_values(&mgmtr->raw_mag_X_off, &mgmtr->raw_mag_Y_off,
                &mgmtr->raw_mag_Z_off);
            if (res != ST_OK) {
                result = res;
            }else {
                mgmtr->initialized = true;
            }
            //LOG_PRINT(LOG_LVL_INFO, "OFFSET: %9lu %9lu %9lu", __LINE__, mgmtr->raw_mag_X_off,
            //    mgmtr->raw_mag_Y_off, mgmtr->raw_mag_Z_off);


            mgmtr->mount_matrix = mmc_default_array;
        }

        if (result == ST_OK) {
            int32_t mag_raw[3] = {};

            ERRORS res_i = MMC5983_initiate_single_mag_measurement();
            if (res_i == ST_OK) {
                vTaskDelay(pdMS_TO_TICKS(10U)); // wait a bit for the measurement to complete
                ERRORS res_s = get_MMC5983_raw_XYZ_values(&mgmtr->raw_X, &mgmtr->raw_Y, &mgmtr->raw_Z);

                if (res_s==ST_OK) {
                    mag_raw[0] = (int32_t) mgmtr->raw_X - (int32_t) mgmtr->raw_mag_X_off; // apply inherently known offset
                    mag_raw[1] = (int32_t) mgmtr->raw_Y - (int32_t) mgmtr->raw_mag_Y_off;
                    mag_raw[2] = (int32_t) mgmtr->raw_Z - (int32_t) mgmtr->raw_mag_Z_off;

                    if(mgmtr->mount_matrix != nullptr) {
                        apply_mounting_matrix_i32(mgmtr->mount_matrix, mag_raw); // apply internal mounting matrix
                        mgmtr->out_X = mag_raw[0]; // now according to mounting put into outputs
                        mgmtr->out_Y = mag_raw[1];
                        mgmtr->out_Z = mag_raw[2];
                    }

                    res_s = MMC5983_initiate_single_temp_measurement();
                    if (res_s == ST_OK) {
                        res_s = get_MMC5983_temp(&mgmtr->temperature_001C);
                        if (res_s != ST_OK) {
                            result = res_s;
                        }
                    }else {
                        result = res_s;
                    }
                }else{
                    result = res_s;
                }
            }else {
                result = res_i;
            }
        }
        mgmtr->state=result;
    }
    void handleInternalTemp()
    {
        /* Start ADC conversion on channel 11 - which is internal temperature sensor */
        // Note this sensor has accuracy +-10°C
        AFEC0_ConversionStart();
    }

    void handleICM(cIMU * imu) {
        ERRORS result = ST_OK;

        if (!imu->initialized) {
            uint8_t gyr_dps = ICM_Gyro_dps250;       // ADS sensors mag/gyr/acc
            uint8_t gyr_odr = ICM_odr2k;
            uint8_t acc_rng = ICM_Accel_gpm2;
            uint8_t acc_odr = ICM_odr2k;

            if (init_icm426xx(gyr_dps, gyr_odr, acc_rng, acc_odr) != ST_OK) {
                result = ERR_ERROR;
            }else {
                imu->initialized = true;

                imu->mount_matrix = imu_default_array;
            }
        }

        if (result == ST_OK) {
            uint16_t temp_raw = 0;
            int16_t acc_raw[3];
            int16_t gyr_raw[3];
            if (get_icm426xx_raw_data(acc_raw, gyr_raw, &temp_raw) != ST_OK) {
                imu->initialized = true;
                result = ERR_ERROR;
            }else {

                // temperature calculation
                int32_t tempTemp = 0;
                tempTemp = (int32_t) (((int16_t) temp_raw) * 100); // calculate to 0.01*C
                tempTemp = (tempTemp * 100 / 13248) + 2500;
                imu->temperature_001C = (int16_t) tempTemp;

                // acc mounting
                if(imu->mount_matrix!=nullptr) {
                    apply_mounting_matrix_i16(imu->mount_matrix, acc_raw);
                    imu->acc_x = acc_raw[0];
                    imu->acc_y = acc_raw[1];
                    imu->acc_z = acc_raw[2];
                // gyr mounting
                    apply_mounting_matrix_i16(imu->mount_matrix, gyr_raw);
                    imu->gyr_x = gyr_raw[0];
                    imu->gyr_y = gyr_raw[1];
                    imu->gyr_z = gyr_raw[2];
                }
            }
        }
        imu->state = result;
    }
}
