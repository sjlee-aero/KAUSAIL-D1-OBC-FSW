//
// Created by zz on 3.4.24.
//
#include "FLASH_S25FL256.h"
#include "definitions.h"
#include "commons.h"

namespace FLASH_S25FL256 {
    static qspi_command_xfer_t qspi_command_xfer = {0U};
    static qspi_register_xfer_t qspi_register_xfer = {0U};
    static qspi_memory_xfer_t qspi_memory_xfer = {0U};


// we can shift the start of the memory space that will program use, but it must be a multiple of BLOCK_SIZE and
#define MEM_START_ADDRESS          (0x0U)       // do not forget to adjust also BLOCK COUNT

//littleFS configuration
    // In our case littlefs's BLOCK = flash's SECTOR (4kB)
    // sectors are "erase units" - the size depends on ordering number of specific IC
    // with S25FL256LAGNFB010 we have 8192 x 4KB sectors (32MB memory)
#define BLOCK_SIZE                (4096U)      // 4KB Must be a multiple of the read and program sizes.
#define BLOCK_COUNT               (8192U)      // block count. BLOCK_COUNT * BLOCK_SIZE = TOTAL_MEMORY_SIZE
#define READ_PROG_SIZE              256        // how many bits used for reading/writing from/to device
#define CACHE_SIZE                  256U       // MUST be multiple of READ_PROG_SIZE and a factor of the block size
#define S25FL_STATUS_2_QUAD_ENABLE_BIT   (1 << 9)

#define TIMEOUT_WAIT_US 100                   // how many us to wait for transfer finish (x10us)

#define TEST_BUFFER_SIZE          1024U       // 1KiB (has to be smaller than SECTOR_SIZE)
#define TEST_PAGE_SIZE            256U        // page size is how many bytes are read or written by command
#define TEST_BLOCK_INDEX            0U        // which sector we want to test

/* Read Buffer */
    volatile uint8_t readBuffer[TEST_BUFFER_SIZE];   // initialized as global variable - stored on .data section
/* Write Buffer*/
    volatile uint8_t writeBuffer[TEST_BUFFER_SIZE];

// *****************************************************************************
// *****************************************************************************
// Section: Application Local Functions
// *****************************************************************************
// *****************************************************************************

    void FLASH_clear_CS_pin(uint8_t chip_select) {
        if (chip_select == 0) {
            FLASH_CS0_Clear();
        } else if (chip_select == 1) {
            FLASH_CS1_Clear();
        } else if (chip_select == 2) {
            FLASH_CS2_Clear();
        } else if (chip_select == 3) {
            FLASH_CS3_Clear();
        }
        storage::delay(1U);
    }

    void FLASH_set_CS_pins() {
        FLASH_CS0_Set();
        FLASH_CS1_Set();
        FLASH_CS2_Set();
        FLASH_CS3_Set();
    }

    void FLASH_intermediate_CS_toggle(uint8_t chip_select) {
        FLASH_set_CS_pins();
        storage::delay(1U);
        FLASH_clear_CS_pin(chip_select);
    }

    void FLASH_start_CS(uint8_t chip_select) {
        FLASH_clear_CS_pin(chip_select);
        storage::delay(1U);
    }

    void FLASH_end_CS() {
        FLASH_set_CS_pins();
    }

    static APP_TRANSFER_STATUS APP_ResetFlash(uint8_t chip_select) {
        FLASH_start_CS(chip_select);
        memset((void *) &qspi_command_xfer, 0, sizeof(qspi_command_xfer_t));

        qspi_command_xfer.instruction = S25FL_CMD_RESET_MBR;
        qspi_command_xfer.width = SINGLE_BIT_SPI;

        if (QSPI_CommandWrite(&qspi_command_xfer, 0U) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        FLASH_intermediate_CS_toggle(chip_select);

        qspi_command_xfer.instruction = S25FL_CMD_FLASH_RESET;
        qspi_command_xfer.width = SINGLE_BIT_SPI;

        if (QSPI_CommandWrite(&qspi_command_xfer, 0U) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }

        FLASH_end_CS();
        return APP_TRANSFER_COMPLETED;
    }

/* Sends Write Enable command to flash */
    static APP_TRANSFER_STATUS APP_WriteEnable(uint8_t chip_select) {
        FLASH_start_CS(chip_select);
        memset((void *) &qspi_command_xfer, 0, sizeof(qspi_command_xfer_t));

        qspi_command_xfer.instruction = S25FL_CMD_WRITE_ENABLE;
        qspi_command_xfer.width = SINGLE_BIT_SPI;

        if (QSPI_CommandWrite(&qspi_command_xfer, 0) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        FLASH_end_CS();

        return APP_TRANSFER_COMPLETED;
    }

    static APP_TRANSFER_STATUS APP_WriteEnable_NV(uint8_t chip_select) {
        FLASH_start_CS(chip_select);
        memset((void *) &qspi_command_xfer, 0, sizeof(qspi_command_xfer_t));

        qspi_command_xfer.instruction = S25FL_CMD_WRITE_ENABLE_NV;
        qspi_command_xfer.width = SINGLE_BIT_SPI;

        if (QSPI_CommandWrite(&qspi_command_xfer, 0U) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        FLASH_end_CS();

        return APP_TRANSFER_COMPLETED;
    }

    static APP_TRANSFER_STATUS APP_WriteEnable_NV_QUAD_IO(uint8_t chip_select) {
        FLASH_start_CS(chip_select);
        memset((void *) &qspi_command_xfer, 0, sizeof(qspi_command_xfer_t));

        qspi_command_xfer.instruction = S25FL_CMD_WRITE_ENABLE_NV;
        qspi_command_xfer.width = QUAD_IO;

        if (QSPI_CommandWrite(&qspi_command_xfer, 0U) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        FLASH_end_CS();

        return APP_TRANSFER_COMPLETED;
    }

/* This function reads and stores the flash id. */
    static APP_TRANSFER_STATUS APP_ReadJedecId(uint8_t chip_select, uint32_t *jedec_id) {
        FLASH_start_CS(chip_select);
        memset((void *) &qspi_register_xfer, 0U, sizeof(qspi_register_xfer_t));

        qspi_register_xfer.instruction = S25FL_CMD_JEDEC_ID_READ;
        qspi_register_xfer.width = SINGLE_BIT_SPI;

        if (!QSPI_RegisterRead(&qspi_register_xfer, jedec_id, 3U)) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }

        FLASH_end_CS();
        return APP_TRANSFER_COMPLETED;
    }

/* Function to write to configuration register of the flash. */
    static APP_TRANSFER_STATUS APP_WriteStatus(uint8_t chip_select, uint32_t *status) {
        if (APP_TRANSFER_COMPLETED != APP_WriteEnable(chip_select)) {
            return APP_TRANSFER_ERROR_UNKNOWN;
        }

        FLASH_start_CS(chip_select);
        memset((void *) &qspi_register_xfer, 0U, sizeof(qspi_register_xfer_t));

        qspi_register_xfer.instruction = S25FL_CMD_WRITE_STATUS_REG;
        qspi_register_xfer.width = SINGLE_BIT_SPI;

        if (QSPI_RegisterWrite(&qspi_register_xfer, (uint32_t *) status, 3U) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        FLASH_end_CS();
        return APP_TRANSFER_COMPLETED;

    }

/* Function to write to configuration register of the flash. */
    static APP_TRANSFER_STATUS APP_WriteStatus_NV(uint8_t chip_select, uint32_t *status) {
        if (APP_TRANSFER_COMPLETED != APP_WriteEnable_NV(chip_select)) {
            return APP_TRANSFER_ERROR_UNKNOWN;
        }

        FLASH_start_CS(chip_select);
        memset((void *) &qspi_register_xfer, 0U, sizeof(qspi_register_xfer_t));

        qspi_register_xfer.instruction = S25FL_CMD_WRITE_STATUS_REG;
        qspi_register_xfer.width = SINGLE_BIT_SPI;

        if (QSPI_RegisterWrite(&qspi_register_xfer, (uint32_t *) status, 3U) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        FLASH_end_CS();
        return APP_TRANSFER_COMPLETED;

    }

/* Function to read the status register of the flash. */
    static APP_TRANSFER_STATUS APP_ReadStatus1(uint8_t chip_select, uint32_t *rx_data, uint32_t rx_data_length) {
        FLASH_start_CS(chip_select);
        memset((void *) &qspi_register_xfer, 0U, sizeof(qspi_register_xfer_t));

        qspi_register_xfer.instruction = S25FL_CMD_READ_STATUS_1_REG;
        qspi_register_xfer.width = SINGLE_BIT_SPI;

        if (QSPI_RegisterRead(&qspi_register_xfer, rx_data, rx_data_length) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        FLASH_end_CS();
        return APP_TRANSFER_COMPLETED;
    }

/* Function to read the status register of the flash. */
    static APP_TRANSFER_STATUS APP_ReadStatus2(uint8_t chip_select, uint32_t *rx_data, uint32_t rx_data_length) {
        FLASH_start_CS(chip_select);
        memset((void *) &qspi_register_xfer, 0U, sizeof(qspi_register_xfer_t));

        qspi_register_xfer.instruction = S25FL_CMD_READ_STATUS_2_REG;
        qspi_register_xfer.width = SINGLE_BIT_SPI;

        if (QSPI_RegisterRead(&qspi_register_xfer, rx_data, rx_data_length) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        FLASH_end_CS();
        return APP_TRANSFER_COMPLETED;
    }

/* Function to read the configuration 1 register of the flash. */
    static APP_TRANSFER_STATUS APP_ReadConf1(uint8_t chip_select, uint32_t *rx_data, uint32_t rx_data_length) {
        FLASH_start_CS(chip_select);
        memset((void *) &qspi_register_xfer, 0U, sizeof(qspi_register_xfer_t));

        qspi_register_xfer.instruction = S25FL_CMD_READ_CONF_1_REG;
        qspi_register_xfer.width = SINGLE_BIT_SPI;

        if (QSPI_RegisterRead(&qspi_register_xfer, rx_data, rx_data_length) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        FLASH_end_CS();
        return APP_TRANSFER_COMPLETED;
    }

/* Function to read the configuration 2 register of the flash. */
    static APP_TRANSFER_STATUS APP_ReadConf2(uint8_t chip_select, uint32_t *rx_data, uint32_t rx_data_length) {
        FLASH_start_CS(chip_select);
        memset((void *) &qspi_register_xfer, 0U, sizeof(qspi_register_xfer_t));

        qspi_register_xfer.instruction = S25FL_CMD_READ_CONF_2_REG;
        qspi_register_xfer.width = SINGLE_BIT_SPI;

        if (QSPI_RegisterRead(&qspi_register_xfer, rx_data, rx_data_length) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        FLASH_end_CS();
        return APP_TRANSFER_COMPLETED;
    }

/* Function to read the configuration 3 register of the flash. */
    static APP_TRANSFER_STATUS APP_ReadConf3(uint8_t chip_select, uint32_t *rx_data, uint32_t rx_data_length) {
        FLASH_start_CS(chip_select);
        memset((void *) &qspi_register_xfer, 0U, sizeof(qspi_register_xfer_t));

        qspi_register_xfer.instruction = S25FL_CMD_READ_CONF_3_REG;
        qspi_register_xfer.width = SINGLE_BIT_SPI;

        if (QSPI_RegisterRead(&qspi_register_xfer, rx_data, rx_data_length) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        FLASH_end_CS();
        return APP_TRANSFER_COMPLETED;
    }

/* Function to read the status register of the flash. */
    static APP_TRANSFER_STATUS APP_ReadAllStatus(uint8_t chip_select, uint32_t *reg_status_all) {
        uint8_t reg_1 = 0U;
        uint8_t reg_2 = 0U;
        uint8_t reg_3 = 0U;
        uint8_t reg_4 = 0U;

        if (APP_ReadStatus1(chip_select, (uint32_t *) &reg_1, 1U) != APP_TRANSFER_COMPLETED) {
            return APP_TRANSFER_ERROR_UNKNOWN;
        }

        /*if (APP_ReadStatus2((uint32_t *)&reg_2, 1U) != APP_TRANSFER_COMPLETED)
        {
            return APP_TRANSFER_ERROR_UNKNOWN;
        }*/

        if (APP_ReadConf1(chip_select, (uint32_t *) &reg_2, 1U) != APP_TRANSFER_COMPLETED) {
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        if (APP_ReadConf2(chip_select, (uint32_t *) &reg_3, 1U) != APP_TRANSFER_COMPLETED) {
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        if (APP_ReadConf3(chip_select, (uint32_t *) &reg_4, 1U) != APP_TRANSFER_COMPLETED) {
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        *reg_status_all = ((uint32_t) (reg_1)) | ((uint32_t) (reg_2) << 8) | (((uint32_t) reg_3) << 16U) |
                          (((uint32_t) reg_4) << 24U);

        return APP_TRANSFER_COMPLETED;
    }

/* Checks for any pending transfers Erase/Write */
    static APP_TRANSFER_STATUS APP_TransferStatusCheck(uint8_t chip_select) {
        uint8_t reg_status = 0U;

        if (APP_ReadStatus1(chip_select, (uint32_t *) &reg_status, 1U) != APP_TRANSFER_COMPLETED) {
            return APP_TRANSFER_ERROR_UNKNOWN;
        }

        if ((reg_status & (1U << 0U)) != 0U) {
            return APP_TRANSFER_BUSY;
        } else {
            return APP_TRANSFER_COMPLETED;
        }
    }


/* Enables the QUAD IO on the flash */
    static APP_TRANSFER_STATUS APP_EnableQuadIO(void) {
        memset((void *) &qspi_command_xfer, 0, sizeof(qspi_command_xfer_t));

        qspi_command_xfer.instruction = SST26_CMD_ENABLE_QUAD_IO;
        qspi_command_xfer.width = SINGLE_BIT_SPI;

        if (QSPI_CommandWrite(&qspi_command_xfer, 0U) == false) {
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        //we need to wait at least 1.5us before issuing next command (time tQEN in datasheet)
        storage::delay(2U);

        return APP_TRANSFER_COMPLETED;
    }

/* Enables the QUAD IO on the flash */
    static APP_TRANSFER_STATUS APP_EnableQuadIO_by_conf(uint8_t chip_select) {
        uint32_t reg_status_all = 0U;
        FLASH_start_CS(chip_select);

        if (APP_ReadAllStatus(chip_select, (uint32_t *) &reg_status_all) != APP_TRANSFER_COMPLETED) {
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        //LOG_PRINT(LOG_LVL_INFO, "Status registers before:%d!", reg_status_all);
        reg_status_all |= S25FL_STATUS_2_QUAD_ENABLE_BIT;

        if (APP_WriteStatus(chip_select, &reg_status_all) != APP_TRANSFER_COMPLETED) {
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        //we need to wait at least 1.5us before issuing next command (time tQEN in datasheet)
        storage::delay(2U);
        uint32_t timeout = 0U;
        while (APP_TransferStatusCheck(chip_select) != APP_TRANSFER_COMPLETED && timeout < TIMEOUT_WAIT_US) {
            timeout++;
            storage::delay(5U);
        }
        if (timeout == TIMEOUT_WAIT_US) {
            return APP_TRANSFER_TIMEOUT;
        }

        FLASH_end_CS();
        return APP_TRANSFER_COMPLETED;
    }

/* Reads n Bytes of data from the flash memory */
    static APP_TRANSFER_STATUS
    APP_MemoryRead(uint8_t chip_select, uint32_t *rx_data, uint32_t rx_data_length, uint32_t address) {
        FLASH_start_CS(chip_select);
        memset((void *) &qspi_memory_xfer, 0, sizeof(qspi_memory_xfer_t));

        qspi_memory_xfer.instruction = S25FL_CMD_FAST_READ;
        qspi_memory_xfer.width = SINGLE_BIT_SPI;
        qspi_memory_xfer.dummy_cycles = 8U;
        qspi_memory_xfer.addr_len = (QSPI_ADDRESS_LENGTH) QSPI_IFR_ADDRL_32_BIT;

        if (QSPI_MemoryRead(&qspi_memory_xfer, rx_data, rx_data_length, address) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        FLASH_end_CS();
        return APP_TRANSFER_COMPLETED;
    }

/* Reads n Bytes of data from the flash memory */
    static APP_TRANSFER_STATUS
    APP_MemoryReadQuadIO(uint8_t chip_select, uint32_t *rx_data, uint32_t rx_data_length, uint32_t address) {
        FLASH_start_CS(chip_select);
        memset((void *) &qspi_memory_xfer, 0, sizeof(qspi_memory_xfer_t));

        qspi_memory_xfer.instruction = S25FL_CMD_FAST_READ_QUAD_IO;
        qspi_memory_xfer.width = QUAD_IO;
        qspi_memory_xfer.dummy_cycles = 8U; // depends on CR3V[0:3] (CR3NV[0:3] if default is used)
        qspi_memory_xfer.option_en = true;
        qspi_memory_xfer.option_len = OPTL_8_BIT;
        qspi_memory_xfer.option = 0x0U;
        qspi_memory_xfer.addr_len = (QSPI_ADDRESS_LENGTH) QSPI_IFR_ADDRL_32_BIT;

        if (QSPI_MemoryRead(&qspi_memory_xfer, rx_data, rx_data_length, address) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        FLASH_end_CS();

        return APP_TRANSFER_COMPLETED;
    }

    static APP_TRANSFER_STATUS APP_readAnyRegister(uint8_t chip_select, uint32_t *rx_data, uint32_t address) {
        uint8_t reg_1 = 0U;
        FLASH_start_CS(chip_select);
        memset((void *) &qspi_memory_xfer, 0, sizeof(qspi_memory_xfer));

        qspi_memory_xfer.instruction = S25FL_CMD_READ_ANY_REGISTER;
        qspi_memory_xfer.width = SINGLE_BIT_SPI;
        qspi_memory_xfer.dummy_cycles = 8U; // depends on CR3V[0:3] (CR3NV[0:3] if default is used)

        if (QSPI_MemoryRead(&qspi_memory_xfer, (uint32_t *) &reg_1, 1U, address) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        FLASH_end_CS();
        *rx_data = (uint32_t) reg_1;
        return APP_TRANSFER_COMPLETED;
    }


/* Writes n Bytes of data to the flash memory */
    static APP_TRANSFER_STATUS
    APP_MemoryWrite(uint8_t chip_select, uint32_t *tx_data, uint32_t tx_data_length, uint32_t address) {
        if (APP_TRANSFER_COMPLETED != APP_WriteEnable_NV(chip_select)) {
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        FLASH_start_CS(chip_select);
        memset((void *) &qspi_memory_xfer, 0, sizeof(qspi_memory_xfer_t));

        qspi_memory_xfer.instruction = S25FL_CMD_PAGE_PROGRAM;
        qspi_memory_xfer.width = SINGLE_BIT_SPI;
        qspi_memory_xfer.addr_len = (QSPI_ADDRESS_LENGTH) QSPI_IFR_ADDRL_32_BIT;

        if (QSPI_MemoryWrite(&qspi_memory_xfer, tx_data, tx_data_length, address) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }

        FLASH_end_CS();
        return APP_TRANSFER_COMPLETED;
    }

/* Writes n Bytes of data to the flash memory */
    static APP_TRANSFER_STATUS
    APP_MemoryWriteQuadIO(uint8_t chip_select, uint32_t *tx_data, uint32_t tx_data_length, uint32_t address) {

        FLASH_start_CS(chip_select);

        int8_t res = APP_EnableQuadIO();
        if (res != APP_TRANSFER_COMPLETED) {
            if (res == APP_TRANSFER_TIMEOUT) {
                LOG_PRINT(LOG_LVL_INFO, "Timeout while enabling Quad IO");
            } else {
                LOG_PRINT(LOG_LVL_INFO, "Failed enabling Quad IO");
            }
            return APP_TRANSFER_ERROR_UNKNOWN;
        }

        if (APP_TRANSFER_COMPLETED != APP_WriteEnable_NV_QUAD_IO(chip_select)) {
            return APP_TRANSFER_ERROR_UNKNOWN;
        }

        FLASH_start_CS(chip_select);

        /*int8_t res = APP_EnableQuadIO_by_conf(chip_select);
        if (res != APP_TRANSFER_COMPLETED) {
            if (res == APP_TRANSFER_TIMEOUT) {
                LOG_PRINT(LOG_LVL_INFO, "Timeout while enabling Quad IO");
            } else {
                LOG_PRINT(LOG_LVL_INFO, "Failed enabling Quad IO");
            }
            return APP_TRANSFER_ERROR_UNKNOWN;
        }*/

        /*uint32_t reg_status_all = 0U;
        if (APP_ReadAllStatus(chip_select, (uint32_t *) &reg_status_all) != APP_TRANSFER_COMPLETED) {
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        LOG_PRINT(LOG_LVL_INFO, "Status before QUAD:%d!", reg_status_all);

        storage::delay(1U);
        if (APP_TRANSFER_COMPLETED != APP_WriteEnable_NV_QUAD_IO(chip_select)) {
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        storage::delay(1U);
        if (APP_ReadAllStatus(chip_select, (uint32_t *) &reg_status_all) != APP_TRANSFER_COMPLETED) {
            return APP_TRANSFER_ERROR_UNKNOWN;
        }
        LOG_PRINT(LOG_LVL_INFO, "Status before QUAD2:%d!", reg_status_all);*/
        storage::delay(10U);

        memset((void *) &qspi_memory_xfer, 0, sizeof(qspi_memory_xfer_t));

        qspi_memory_xfer.instruction = S25FL_CMD_PAGE_PROGRAM_QUAD;
        qspi_memory_xfer.width = QUAD_IO;
        qspi_memory_xfer.addr_len = (QSPI_ADDRESS_LENGTH) QSPI_IFR_ADDRL_32_BIT;

        if (QSPI_MemoryWrite(&qspi_memory_xfer, tx_data, tx_data_length, address) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }

        FLASH_end_CS();
        return APP_TRANSFER_COMPLETED;
    }

/* Sends Erase command to flash */
    static APP_TRANSFER_STATUS APP_Erase(uint8_t chip_select, uint8_t instruction, uint32_t address) {
        if (APP_WriteEnable_NV(chip_select) != APP_TRANSFER_COMPLETED) {
            return APP_TRANSFER_ERROR_UNKNOWN;
        }

        FLASH_start_CS(chip_select);
        qspi_command_xfer.instruction = instruction;
        qspi_command_xfer.width = SINGLE_BIT_SPI;
        qspi_command_xfer.addr_en = 1U; // when command contains no data, IAR is used
        qspi_command_xfer.addr_len = (QSPI_ADDRESS_LENGTH) QSPI_IFR_ADDRL_32_BIT;

        if (QSPI_CommandWrite(&qspi_command_xfer, address) == false) {
            FLASH_end_CS();
            return APP_TRANSFER_ERROR_UNKNOWN;
        }

        FLASH_end_CS();
        return APP_TRANSFER_COMPLETED;
    }

    static APP_TRANSFER_STATUS APP_SectorErase(uint8_t chip_select, uint32_t address) {
        return (APP_Erase(chip_select, S25FL_CMD_SECTOR_ERASE, address));
    }

/*
 *  Tests basic write-read operations for FLASH
 */
    bool test_SPI() {
        /* Jedec-ID*/
        uint32_t jedec_id = 0U;
        uint32_t write_index = 0U;
        uint32_t read_index = 0U;
        uint8_t chip_select = 1U;
        LOG_PRINT_L(LOG_LVL_INFO, "Starting FLASH%u SPI test...", chip_select);

        FLASH_set_CS_pins();
        FLASH_start_CS(chip_select);

        for (uint16_t i = 0U; i < TEST_BUFFER_SIZE; i++) {
            writeBuffer[i] = i;
        }

        if (APP_ResetFlash(chip_select) != APP_TRANSFER_COMPLETED) {
            LOG_PRINT(LOG_LVL_INFO, "Failed resetting flash! ");
            return false;
        }

        if (APP_ReadJedecId(chip_select, &jedec_id) != APP_TRANSFER_COMPLETED) // should read 1662977 -> 0x196001
        {
            LOG_PRINT(LOG_LVL_INFO, "Failed reading Jedec ID! ");
            return false;
        }
        LOG_PRINT(LOG_LVL_INFO, "Jedec ID is %u", jedec_id);

        uint32_t reg_status_all = 0U;
        if (APP_ReadAllStatus(chip_select, (uint32_t *) &reg_status_all) != APP_TRANSFER_COMPLETED) {
            return false;
        }
        LOG_PRINT(LOG_LVL_INFO, "Status registers:%d!", reg_status_all);

        // erase one sector
        uint32_t timeout = 0U;
        const uint32_t timeout_max = 1000UL;
        if (APP_SectorErase(chip_select, (MEM_START_ADDRESS + TEST_BLOCK_INDEX * BLOCK_SIZE)) !=
            APP_TRANSFER_COMPLETED) {
            LOG_PRINT(LOG_LVL_INFO, "Failed doing sector erase! ");
            return false;
        }
        while (APP_TransferStatusCheck(chip_select) != APP_TRANSFER_COMPLETED && timeout < timeout_max) {
            timeout++;
            //storage::delay(10U); for us
            vTaskDelay(pdMS_TO_TICKS(10)); // for ms
        }

        if (timeout == timeout_max) {
            LOG_PRINT(LOG_LVL_INFO, "Timeout while erasing FLASH!");
            return false;
        }
        // write data page by page
        timeout = 0U;
        while (write_index < TEST_BUFFER_SIZE && timeout < timeout_max) {
            if (APP_MemoryWrite(chip_select, (uint32_t *) &writeBuffer[write_index], TEST_PAGE_SIZE,
                                (MEM_START_ADDRESS + TEST_BLOCK_INDEX * BLOCK_SIZE + write_index)) !=
                APP_TRANSFER_COMPLETED) {
                LOG_PRINT(LOG_LVL_INFO, "Failed writing flash! ");
                return false;
            }
            while (APP_TransferStatusCheck(chip_select) != APP_TRANSFER_COMPLETED && timeout < timeout_max) {
                timeout++;
                storage::delay(1U);
            }
            if (timeout != timeout_max) { // if success, increase sector
                write_index += TEST_PAGE_SIZE;
            }
        }
        if (timeout == timeout_max) {
            LOG_PRINT(LOG_LVL_INFO, "Timeout while writing FLASH!");
            return false;
        }
        //read data page by page
        read_index = 0U;
        while (read_index < TEST_BUFFER_SIZE) {
            if (APP_MemoryRead(chip_select, (uint32_t *) &readBuffer[read_index], TEST_PAGE_SIZE,
                               MEM_START_ADDRESS + TEST_BLOCK_INDEX * BLOCK_SIZE + read_index) !=
                APP_TRANSFER_COMPLETED) {
                LOG_PRINT(LOG_LVL_INFO, "Timeout while reading FLASH!");
                return false;
            }
            read_index += TEST_PAGE_SIZE;
        }
        if (!memcmp((void *) writeBuffer, (void *) readBuffer, TEST_BUFFER_SIZE)) {
            LOG_PRINT(LOG_LVL_INFO, "FLASH S25FL256 write/read test succeeded!!");
        } else {
            LOG_PRINT(LOG_LVL_INFO, "Read-back data doesn't match with the written ones!");
            for (int i = 0; i < 20; i++) {
                LOG_PRINT(LOG_LVL_INFO, "[%d] %d", i, readBuffer[i]);
            }
            return false;
        }
        return true;
    }

/*
 * Test basic read write operations with FLASH using QSPI (4 pins for communication)
 * and 4 byte long address (up to 32GB)
 */
    bool test_QSPI() {
        /* Jedec-ID*/
        uint32_t jedec_id = 0U;
        uint32_t write_index = 0U;
        uint32_t read_index = 0U;
        uint8_t chip_select = 3U;
        LOG_PRINT_L(LOG_LVL_INFO, "Starting FLASH%u QSPI test...", chip_select);

        FLASH_set_CS_pins();
        FLASH_start_CS(chip_select);

        for (uint16_t i = 0U; i < TEST_BUFFER_SIZE; i++) {
            writeBuffer[i] = TEST_BUFFER_SIZE-i;
        }

        if (APP_ResetFlash(chip_select) != APP_TRANSFER_COMPLETED) {
            LOG_PRINT(LOG_LVL_INFO, "Failed resetting flash! ");
            return false;
        }

        if (APP_ReadJedecId(chip_select, &jedec_id) != APP_TRANSFER_COMPLETED) // should read 1662977 -> 0x196001
        {
            LOG_PRINT(LOG_LVL_INFO, "Failed reading Jedec ID! ");
            return false;
        }
        LOG_PRINT(LOG_LVL_INFO, "Jedec ID is %u", jedec_id);

        // erase one sector
        uint32_t timeout = 0U;
        const uint32_t timeout_max = 1000UL;
            if (APP_SectorErase(chip_select, (MEM_START_ADDRESS + TEST_BLOCK_INDEX * BLOCK_SIZE)) != APP_TRANSFER_COMPLETED) {
            LOG_PRINT(LOG_LVL_INFO, "Failed doing sector erase! ");
            return false;
        }
        while(APP_TransferStatusCheck(chip_select) != APP_TRANSFER_COMPLETED && timeout < timeout_max) {
            timeout++;
            vTaskDelay(pdMS_TO_TICKS(10));
        }

        if (timeout==timeout_max){
            LOG_PRINT(LOG_LVL_INFO, "Timeout while erasing FLASH!");
            return false;
        }

        // write data page by page
        timeout = 0U;
        while (write_index < TEST_BUFFER_SIZE && timeout < timeout_max) {
            if (APP_MemoryWrite(chip_select, (uint32_t *) &writeBuffer[write_index], TEST_PAGE_SIZE,
                                      (MEM_START_ADDRESS + TEST_BLOCK_INDEX * BLOCK_SIZE + write_index)) !=
                APP_TRANSFER_COMPLETED) {
                LOG_PRINT(LOG_LVL_INFO, "Failed writing flash! ");
                return false;
            }
            while (APP_TransferStatusCheck(chip_select) != APP_TRANSFER_COMPLETED && timeout < timeout_max) {
                timeout++;
                storage::delay(10U);
            }
            if (timeout != timeout_max) { // if success, increase sector
                write_index += TEST_PAGE_SIZE;
            }
        }
        if (timeout == timeout_max) {
            LOG_PRINT(LOG_LVL_INFO, "Timeout while writing FLASH!");
            return false;
        }

        uint32_t reg_status_all = 0UL;
        if (APP_ReadAllStatus(chip_select, (uint32_t *) &reg_status_all) != APP_TRANSFER_COMPLETED) {
            return false;
        }
        LOG_PRINT(LOG_LVL_INFO, "Status registers:%d!", reg_status_all);


        if (APP_EnableQuadIO_by_conf(chip_select) != APP_TRANSFER_COMPLETED)
        {
            LOG_PRINT(LOG_LVL_INFO, "Failed to enable QuadIO");
            return false;
        }

        //read data page by page
        read_index = 0U;
        while (read_index < TEST_BUFFER_SIZE) {
            if (APP_MemoryReadQuadIO(chip_select, (uint32_t *) &readBuffer[read_index], TEST_PAGE_SIZE,
                                     (MEM_START_ADDRESS + TEST_BLOCK_INDEX * BLOCK_SIZE + read_index)) !=
                APP_TRANSFER_COMPLETED) {
                LOG_PRINT(LOG_LVL_INFO, "Timeout while reading FLASH!");
                return false;
            }
            read_index += TEST_PAGE_SIZE;
        }
        if (!memcmp((const void *) writeBuffer, (const void *) readBuffer, TEST_BUFFER_SIZE)) {
            LOG_PRINT(LOG_LVL_INFO, "FLASH S25FL256 write/read test succeeded!!");
        } else {
            LOG_PRINT(LOG_LVL_INFO, "Read-back data doesn't match with the written ones!");
            for (int i = 0; i < 20; i++) {
                LOG_PRINT(LOG_LVL_INFO, "[%d] %d", i, readBuffer[i]);
            }
            return false;
        }
        return true;
    }

    int clear_memory(struct lfs_config *cfg_FLASH){
        int result = FLASH_OK;
        for(uint32_t i=0U;i<cfg_FLASH->block_count;i++) {
            result = erase(cfg_FLASH, i);
            if (result!=FLASH_OK){
                break;
            }
        }
        return result;
    }

    int init(struct lfs_config *cfg_FLASH, uint8_t chip_select) {
        FLASH_set_CS_pins();

        FLASH_context_data_t *ctx = (FLASH_context_data_t *) pvPortMalloc(sizeof(FLASH_context_data_t));
        ctx->chip_select = chip_select;
        ctx->txData = nullptr;
        ctx->rxData = nullptr;
        ctx->mutex = nullptr;

        // configuration of the filesystem is provided by this struct
        cfg_FLASH->read = &read;
        cfg_FLASH->prog = &write;
        cfg_FLASH->erase = &erase;
        cfg_FLASH->sync = &sync;
        cfg_FLASH->lock = &lock;
        cfg_FLASH->unlock = &unlock;
        cfg_FLASH->read_size = READ_PROG_SIZE;
        cfg_FLASH->prog_size = READ_PROG_SIZE;
        cfg_FLASH->block_size = BLOCK_SIZE;
        cfg_FLASH->block_count = BLOCK_COUNT;
        cfg_FLASH->cache_size = CACHE_SIZE;
        cfg_FLASH->lookahead_size = 16U;
        cfg_FLASH->block_cycles = 500U;
        cfg_FLASH->context = (void *) ctx;

        if (APP_ResetFlash(ctx->chip_select) != APP_TRANSFER_COMPLETED) {
            LOG_PRINT(LOG_LVL_INFO, "Failed resetting flash! ");
            return FLASH_ERR_RESET_FAILED;
        }

        uint32_t jedec_id = 0U;
        if (APP_ReadJedecId(ctx->chip_select, &jedec_id) != APP_TRANSFER_COMPLETED) // should read 1662977 -> 0x196001
        {
            LOG_PRINT(LOG_LVL_INFO, "Failed reading Jedec ID! ");
            return FLASH_ERR_READING_JEDEC_ID;
        }
        LOG_PRINT(LOG_LVL_DEBUG, "Jedec ID is %u", jedec_id);

        if (OSAL_MUTEX_Create(&(ctx->mutex)) == OSAL_RESULT_FAIL)
        {
            /*  If the mutex was not created because the memory required to
                hold the mutex could not be allocated then NULL is returned. */
            return FLASH_ERR_MUTEX_CREATE;
        }

        //validate proper Jedec ID
        if (jedec_id == 0xFFFFFFU) { // no communication at all
            return FLASH_ERR_READING_JEDEC_ID;
        } else if (jedec_id != 1662977U) {
            return FLASH_ERR_UKNOWN_JEDEC_ID;
        } else {
            return FLASH_OK;
        }
    }

    void deinit(struct lfs_config *cfg_FLASH) {
        FLASH_context_data_t *ctx = (FLASH_context_data_t *) cfg_FLASH->context;
        if(ctx != nullptr) {
            vPortFree(ctx);
        }
    }

// Read a region in a block. Negative error codes are propagated
// to the user.
    int
    read(const struct lfs_config *c, lfs_block_t block, lfs_off_t off, void *buffer, lfs_size_t size) {
        uint32_t addr = block * c->block_size + off;

        //LOG_PRINT(LOG_LVL_DEBUG, "read() block:%d, offset:%d, buffer%lu, size:%d", block, off, buffer, size);

        FLASH_context_data_t *ctx = (FLASH_context_data_t *) c->context;

        //read data page by page - using 4QSPI

        if (APP_EnableQuadIO_by_conf(ctx->chip_select) != APP_TRANSFER_COMPLETED)
        {
            LOG_PRINT(LOG_LVL_INFO, "Failed to enable QuadIO");
            return FLASH_ERR_READ_TIMEOUT;
        }

        if (APP_MemoryReadQuadIO(ctx->chip_select, (uint32_t *) buffer, size,
                                 MEM_START_ADDRESS + addr) != APP_TRANSFER_COMPLETED) {
            LOG_PRINT(LOG_LVL_INFO, "Timeout while reading FLASH!");
            return FLASH_ERR_READ_TIMEOUT;
        }

        return FLASH_OK;
    }

// Program a region in a block. The block must have previously
// been erased. Negative error codes are propagated to the user.
// May return LFS_ERR_CORRUPT if the block should be considered bad.
    int write(const struct lfs_config *c, lfs_block_t block,
                             lfs_off_t off, const void *buffer, lfs_size_t size) {

        //LOG_PRINT(LOG_LVL_DEBUG, "write() block:%d, offset:%d, buffer%lu, size:%d", block, off, buffer, size);
        uint32_t addr = block * c->block_size + off;
        auto ctx = (FLASH_context_data_t *) c->context;
        // write data page by page
        uint32_t timeout = 0U;
        uint32_t timeout_max = 100U;

        if (APP_MemoryWrite(ctx->chip_select, (uint32_t *) buffer, size,
                            MEM_START_ADDRESS + addr) != APP_TRANSFER_COMPLETED) {
            LOG_PRINT(LOG_LVL_INFO, "Failed writing flash! ");
            return FLASH_ERR_WRITE_TIMEOUT;
        }
        while (APP_TransferStatusCheck(ctx->chip_select) != APP_TRANSFER_COMPLETED
               && timeout < timeout_max) {
            timeout++;
            storage::delay(3U);
        }
        

        if (timeout == timeout_max) {
            LOG_PRINT(LOG_LVL_INFO, "Timeout while writing FLASH!");
            return FLASH_ERR_WRITE_TIMEOUT;
        }

        return FLASH_OK;
    }

// Erase a block. A block must be erased before being programmed.
// The state of an erased block is undefined. Negative error codes
// are propagated to the user.
// May return LFS_ERR_CORRUPT if the block should be considered bad.
    int erase(const struct lfs_config *c, lfs_block_t block) {

        uint32_t addr = block * c->block_size;
        auto ctx = (FLASH_context_data_t *) c->context;

        // erase one sector
        uint32_t timeout = 0U;
        const uint32_t timeout_max = 1000UL;
        if (APP_SectorErase(ctx->chip_select, (MEM_START_ADDRESS + addr)) != APP_TRANSFER_COMPLETED) {
            LOG_PRINT(LOG_LVL_INFO, "Failed doing sector erase! ");
            return FLASH_ERR_ERASE_TIMEOUT;
        }
        while (APP_TransferStatusCheck(ctx->chip_select) != APP_TRANSFER_COMPLETED && timeout < timeout_max) {
            timeout++;
            vTaskDelay(pdMS_TO_TICKS(10)); // wait 10 ms, it is time expensive
        }
        
        if (timeout == timeout_max) {
            LOG_PRINT(LOG_LVL_INFO, "Timeout while erasing FLASH!");
            return FLASH_ERR_ERASE_TIMEOUT;
        }
        return FLASH_OK;
    }

// Sync the state of the underlying block device. Negative error codes
// are propagated to the user.
    int sync(const struct lfs_config *c) {
        return 0;
    }

    int lock(const struct lfs_config *c){
        auto *ctx = (FLASH_context_data_t *) c->context;

        if (OSAL_MUTEX_Lock(&(ctx->mutex) , OSAL_WAIT_FOREVER ) == OSAL_RESULT_FAIL)
        {
            return FLASH_ERR_MUTEX_ACQUIRE;
        }
        return 0;
    }

    int unlock(const struct lfs_config *c){
        auto *ctx = (FLASH_context_data_t *) c->context;
        (void) OSAL_MUTEX_Unlock( &(ctx->mutex) );
        return 0;
    }
}