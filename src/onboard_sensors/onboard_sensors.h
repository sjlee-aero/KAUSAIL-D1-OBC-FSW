//
// Created by zz on 28.11.24.
//

#ifndef FW_DT_ONBOARD_SENSORS_H
#define FW_DT_ONBOARD_SENSORS_H

namespace onboard_sens {
    typedef enum {
        TRANSFER_STATUS_IN_PROGRESS,
        TRANSFER_STATUS_SUCCESS,
        TRANSFER_STATUS_ERROR,
        TRANSFER_STATUS_IDLE,

    } TWIHS1_TRANSFER_STATUS;

    typedef enum ERRORS {
        ST_OK,                     // state ok, no error
        ST_IN_PROGRESS,            // in progress - called function need more time (next call) to finish their process
        ST_OK_AND_SAVE,            // ok and save data after command completion
        ST_I2C_ARLO,               // arbitration lost during an I2C transaction
        ST_LAST=10,                // reserve for states (not errors), if return value is more than ST_LAST it is error already

        // 11:
        ERR_ERROR,                 // just error, general error
        ERR_NOT_INITED,            // neinicializovane
        ERR_OUT_OF_MEMORY,         // allocation of memory failed
        ERR_BUSY,                  // device is busy
        ERR_TIMEOUT,               // general timeout reached
        ERR_NOT_YET_SUPPORTED,     // the function is not supported
        ERR_WRONG_INPUT,           // invalid input e.g. bad parameter or so
        ERR_I2C_NACK_ADDR,         // slave neposlal ACK ani na adresu (pravdepodobne nie je na zbernici)
        ERR_I2C_NACK,              // slave poslal NACK
        ERR_I2C_SCL_LO_TMT,        // slave prilis dlho stretchoval SCL
        // 21:
        ERR_I2C_BUSY_TMT,          // nevieme sa dostat k slovu ani napriek restartu periferie
        ERR_I2C_DATA_IS_GND,       // sw i2c data line was grounded when it wasn't supposed to be
        ERR_MEM_ADR_OUT_OF_RANGE,  // physical memory address is out of range
        ERR_MEM_CHK_MISMATCH,      // memory check mismatch
        // 31:

    } ERRORS;

    //extern volatile TWIHS1_TRANSFER_STATUS THIHS1_transferStatus;


    class cMagmeter {
    public:
        bool initialized = false;
        ERRORS state = ERR_NOT_INITED;
        uint32_t raw_mag_X_off = 0U;
        uint32_t raw_mag_Y_off = 0U;
        uint32_t raw_mag_Z_off = 0U;
        uint32_t raw_X = 0U;
        uint32_t raw_Y = 0U;
        uint32_t raw_Z = 0U;

        uint32_t out_X = 0U;
        uint32_t out_Y = 0U;
        uint32_t out_Z = 0U;

        int16_t temperature_001C = 0;

        int *mount_matrix; // 9 length
    };

    class cIMU {
    public:
        bool initialized = false;
        ERRORS state = ERR_NOT_INITED;
        int16_t acc_x;
        int16_t acc_y;
        int16_t acc_z;

        int16_t gyr_x;
        int16_t gyr_y;
        int16_t gyr_z;

        int16_t temperature_001C;

        int *mount_matrix; // 9 length
    };

    void init_sensors(int16_t *internal_temp);
    void set_status_in_progress();
    bool wait_till_status(bool &timeout);
    void handleMMC(cMagmeter *mgmtr);
    void handleICM(cIMU *imu);
    void handleInternalTemp();

}



#endif //FW_DT_ONBOARD_SENSORS_H
