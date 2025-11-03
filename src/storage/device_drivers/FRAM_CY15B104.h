#ifndef FW_DT_FRAM_CY15B104_H
#define FW_DT_FRAM_CY15B104_H

#include "lfs.h"

namespace FRAM_CY15B104 {
    typedef struct {
        uint8_t *txData; // buffer used to send data to device
        uint8_t *rxData; // buffer used to receive data from device
        uint8_t chip_select;
        OSAL_MUTEX_DECLARE(mutex);
    } FRAM_context_data_t;

    enum FRAM_errors { // we keep errors below -100, to prevent collision with default codes in lfs.h
        FRAM_OK = 0,    // No error
        FRAM_ERR_READ_TIMEOUT = -101,  //operation read timeout
        FRAM_ERR_WRITE_TIMEOUT = -102,  // operation write timeout
        FRAM_ERR_MEMORY_OVERFLOW = -103,  // memory overflow
        FRAM_ERR_MUTEX_CREATE = -110,  // mutex cannot be created
        FRAM_ERR_MUTEX_ACQUIRE = -111,  // mutex cannot acquire
    };

    bool test();

    int init(struct lfs_config *cfg_FRAM, uint8_t chip_select);

    void deinit(struct lfs_config *cfg_FRAM);

    void selectChip(const struct lfs_config *c, uint8_t number);

    int CS_selector();

    int read(const struct lfs_config *c, lfs_block_t block, lfs_off_t off, void *buffer, lfs_size_t size);

    int write(const struct lfs_config *c, lfs_block_t block,
                            lfs_off_t off, const void *buffer, lfs_size_t size);

    int erase(const struct lfs_config *c, lfs_block_t block);

    int sync(const struct lfs_config *c);

    int lock(const struct lfs_config *c);

    int unlock(const struct lfs_config *c);

    int clear_memory(struct lfs_config *cfg_FRAM);
}

#endif