//
// Created by zz on 3.4.24.
//

#ifndef FW_DT_FLASH_S25FL256_H
#define FW_DT_FLASH_S25FL256_H

#include <stdlib.h>
#include <string.h>
#include "definitions.h"
#include "lfs.h"

namespace FLASH_S25FL256 {
    typedef struct {
        uint8_t *txData; // buffer used to send data to device
        uint8_t *rxData; // buffer used to receive data from device
        uint8_t chip_select;
        OSAL_MUTEX_DECLARE(mutex);
    } FLASH_context_data_t;

    enum FlASH_errors { // we keep errors below -100, to prevent collision with default codes in lfs.h
        FLASH_OK = 0,    // No error
        FLASH_ERR_READ_TIMEOUT = -101,  //operation read timeout
        FLASH_ERR_WRITE_TIMEOUT = -102,  // operation write timeout
        FLASH_ERR_READING_JEDEC_ID = -103, // failed to read JEDEC ID at init
        FLASH_ERR_UKNOWN_JEDEC_ID = -104, // JEDEC ID at init was read, but it is not expected value
        FLASH_ERR_RESET_FAILED = -105, // failed to perform flash reset
        FLASH_ERR_ERASE_TIMEOUT = -106, // operation erase timeout
        FLASH_ERR_READ_OVF = -107,  //operation overflow
        FLASH_ERR_MUTEX_CREATE = -110,  // mutex cannot be created
        FLASH_ERR_MUTEX_ACQUIRE = -111,  // mutex cannot acquire
    };

    typedef enum {
        /* Reset enable command. */
        S25FL_CMD_FLASH_RESET_ENABLE = 0x66,

        /* Command to reset the flash. */
        S25FL_CMD_FLASH_RESET = 0x99,

        /* Command to Reset QUAD IO */
        S25FL_CMD_RESET_MBR = 0xFF,

        /* Command to read JEDEC-ID of the flash device. */
        S25FL_CMD_JEDEC_ID_READ = 0x9F,

        /* Command to Enable QUAD IO */
        SST26_CMD_ENABLE_QUAD_IO = 0x38,

        /* Command to perform Fast Read - 4 byte address*/
        S25FL_CMD_FAST_READ = 0x0C,

        /* Command to perform Fast Read in QUAD IO Mode + 4 byte address*/
        S25FL_CMD_FAST_READ_QUAD_IO = 0xEC,

        /* Write enable for volatile registers command. */
        S25FL_CMD_WRITE_ENABLE = 0x50,

        /* Write enable for non-volatile registers command. */
        S25FL_CMD_WRITE_ENABLE_NV = 0x06,

        /* Page Program command. - 4 byte address */
        S25FL_CMD_PAGE_PROGRAM = 0x12,

        /* Page Program command in QUAD IO Mode + 4 byte address */
        S25FL_CMD_PAGE_PROGRAM_QUAD = 0x34,

        /* Command to read the Flash status register 1. */
        S25FL_CMD_READ_STATUS_1_REG = 0x05,

        /* Command to read the Flash status register 2. */
        S25FL_CMD_READ_STATUS_2_REG = 0x07,

        /* Command to read the Flash configuration register 1. */
        S25FL_CMD_READ_CONF_1_REG = 0x35,

        /* Command to read the Flash configuration register 2. */
        S25FL_CMD_READ_CONF_2_REG = 0x15,

        /* Command to read the Flash configuration register 3. */
        S25FL_CMD_READ_CONF_3_REG = 0x33,

        /* Command to write the Flash status register. */
        S25FL_CMD_WRITE_STATUS_REG = 0x01,

        /* Command to perform sector erase - 4 byte address */
        S25FL_CMD_SECTOR_ERASE = 0x21,

        /* Command to perform read any register */
        S25FL_CMD_READ_ANY_REGISTER = 0x65,

        /* Command to perform Chip erase */
        S25FL_CMD_CHIP_ERASE = 0xC7,

        /* Command to unlock the flash device. */
        S25FL_CMD_UNPROTECT_GLOBAL = 0x98

    } FLASH_S25FL256_CMD;

    typedef enum {
        /* Buffer is being processed */
        APP_TRANSFER_BUSY,
        /* APP Buffer transfer is successfully completed*/
        APP_TRANSFER_COMPLETED,
        /* timeout expired */
        APP_TRANSFER_TIMEOUT,
        /* APP Buffer transfer had error*/
        APP_TRANSFER_ERROR_UNKNOWN,
        /* APP Transfer has not been asked yet */
        APP_TRANSFER_IDLE
    } APP_TRANSFER_STATUS;

    bool test_SPI(void);

    bool test_QSPI(void);

    int init(struct lfs_config *cfg_FRAM, uint8_t chip_select);

    void deinit(struct lfs_config *cfg_FRAM);

    void selectChip(const struct lfs_config *c, uint8_t number);

    int CS_selector();

    int clear_memory(struct lfs_config *cfg_FLASH);
    int
    read(const struct lfs_config *c, lfs_block_t block, lfs_off_t off, void *buffer, lfs_size_t size);

    int write(const struct lfs_config *c, lfs_block_t block,
                             lfs_off_t off, const void *buffer, lfs_size_t size);

    int erase(const struct lfs_config *c, lfs_block_t block);

    int sync(const struct lfs_config *c);

    int lock(const struct lfs_config *c);

    int unlock(const struct lfs_config *c);
}
#endif //FW_DT_FLASH_S25FL256_H
