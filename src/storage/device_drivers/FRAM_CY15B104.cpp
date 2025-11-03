
#include "FRAM_CY15B104.h"

#include <iterator>

#include "definitions.h"                // SYS function prototypes
#include <string.h>
#include <stdint.h>
#include "commons.h"

namespace FRAM_CY15B104 {
    /* FRAM Commands */
#define FRAM_CMD_WREN                     0x06
#define FRAM_CMD_WRITE                    0x02
#define FRAM_CMD_RDSR                     0x05
#define FRAM_CMD_READ                     0x03

#define FRAM_ADDRESS                      0x000000

    //littleFS configuration
    // In our case littlefs's BLOCK_SIZE is chosen arbitrary (in fact same as in case of flash)
    // with CY15B104 we have 512 kB of memory size
#define BLOCK_SIZE                (4096U)    // 4KB Must be a multiple of the read and program sizes.
#define BLOCK_COUNT               (128U)     // BLOCK_COUNT * BLOCK_SIZE = TOTAL_MEMORY_SIZE
#define READ_PROG_SIZE              512      // how many bits used for reading/writing from/to device
#define CACHE_SIZE                  512      // MUST be multiple of READ_PROG_SIZE and a factor of the block size

#define FRAM_TEST_DATA                         "WRITING AND READING DATA FROM FRAM!"
#define FRAM_TEST_DATA_LEN                     sizeof(FRAM_TEST_DATA)

    /* Global variables */
    static volatile bool isTransferDone = false;

    // Will wait for transfer done, but with timeout
    int wait_for_transfer_done(int err) {
        uint16_t timeout_cnt = 0U;
        while (!isTransferDone) {
            storage::delay(100U);
            if (++timeout_cnt > 100U) {
                LOG_PRINT(LOG_LVL_ERROR, "Timeout! %d", __LINE__);
                return err;
            }
        }
        
        isTransferDone = false;
        return 0;
    }

    /* This function will be called by SPI PLIB when transfer is completed */
    void SPIEventHandler(uintptr_t context) {
        /* De-assert the chip select */
        FRAM_CS0_Set();
        FRAM_CS1_Set();
        FRAM_CS2_Set();

        isTransferDone = true;
    }

    void clear_CS_pin(int chip_select) {
        if (chip_select == 0) {
            FRAM_CS0_Clear();
        }else if (chip_select == 1) {
            FRAM_CS1_Clear();
        }else if (chip_select == 2) {
            FRAM_CS2_Clear();
        }else{
        }
    }

    /**
     * Testing procedure - write and reads back test string data to and from FRAM
     * */
    bool test() {
        bool result = true;
        // FRAM CMD (1) + FRAM ADDR (3) + FRAM_TEST_DATA_LEN
        static uint8_t test_txData[(4U + FRAM_TEST_DATA_LEN)];
        static uint8_t test_rxData[(4U + FRAM_TEST_DATA_LEN)];

        LOG_MESSAGE_L(LOG_LVL_INFO, "Starting FRAM0 test...");
        uint32_t framAddr = FRAM_ADDRESS;

        /* Register callback with the SPI PLIB */
        SPI1_CallbackRegister(SPIEventHandler, (uintptr_t) 0);


        // Enable Writes to FRAM
        test_txData[0] = FRAM_CMD_WREN;
        clear_CS_pin(0);
        SPI1_Write(test_txData, 1);
        while (!isTransferDone) {};

        isTransferDone = false;
        //Copy the write command and the memory address to write to
        test_txData[0] = FRAM_CMD_WRITE;
        test_txData[1] = (uint8_t) (framAddr >> 16);
        test_txData[2] = (uint8_t) (framAddr >> 8);
        test_txData[3] = (uint8_t) (framAddr);
        //Copy the data to be written to FRAM
        memcpy(&test_txData[4], FRAM_TEST_DATA, FRAM_TEST_DATA_LEN);
        clear_CS_pin(0);
        SPI1_Write(test_txData, (4 + FRAM_TEST_DATA_LEN));


        while (!isTransferDone) {};
        isTransferDone = false;
        /* Read the status of the internal write operation  */
        test_txData[0] = FRAM_CMD_RDSR;
        clear_CS_pin(0);
        SPI1_WriteRead(test_txData, 1, test_rxData, 2);

        while (!isTransferDone) {};
        isTransferDone = false;
        while (true) {
            if (!(test_rxData[1] & 0x01)) {
                /* It means write has been completed */
                break;
            } else {
                // Keep reading the status of the internal write operation
                test_txData[0] = FRAM_CMD_RDSR;
                clear_CS_pin(0);
                SPI1_WriteRead(test_txData, 1, test_rxData, 2);
            }
        }

        // Copy the read command and the memory address to read from
        test_txData[0] = FRAM_CMD_READ;
        test_txData[1] = (uint8_t) (framAddr >> 16);
        test_txData[2] = (uint8_t) (framAddr >> 8);
        test_txData[3] = (uint8_t) (framAddr);

        clear_CS_pin(0);
        SPI1_WriteRead(test_txData, 4, test_rxData, (4 + FRAM_TEST_DATA_LEN));

        while (!isTransferDone) {};
        isTransferDone = false;
        if (memcmp(&test_txData[4], &test_rxData[4], FRAM_TEST_DATA_LEN) != 0) {
            LOG_MESSAGE(LOG_LVL_INFO, "FRAM WRITE/READ TEST FAILED!");
            result = false;
        } else {
            LOG_MESSAGE(LOG_LVL_INFO, "FRAM WRITE/READ TEST SUCCESS");
        }

        return result;
    }

    int init(struct lfs_config *cfg_FRAM, uint8_t chip_select) {
        /* Register callback with the SPI PLIB */
        SPI1_CallbackRegister(SPIEventHandler, (uintptr_t) 0);
        FRAM_CS0_Set();
        FRAM_CS1_Set();
        FRAM_CS2_Set();

        uint8_t *txData = (uint8_t *) pvPortMalloc(
                sizeof(uint8_t) * 4U + READ_PROG_SIZE);// has to be read_prog_size + 4 (command bytes)
        uint8_t *rxData = (uint8_t *) pvPortMalloc(
                sizeof(uint8_t) * 4U + READ_PROG_SIZE);// must match 4 + read_prog_size to be able to read from device

        FRAM_context_data_t *ctx = (FRAM_context_data_t *) pvPortMalloc(sizeof(FRAM_context_data_t));
        ctx->chip_select = chip_select;
        ctx->txData = txData;
        ctx->rxData = rxData;
        ctx->mutex = nullptr;

        // configuration of the filesystem is provided by this struct
        cfg_FRAM->read = &read;
        cfg_FRAM->prog = &write;
        cfg_FRAM->erase = &erase;
        cfg_FRAM->sync = &sync;
        cfg_FRAM->lock = &lock;
        cfg_FRAM->unlock = &unlock;
        cfg_FRAM->read_size = READ_PROG_SIZE;
        cfg_FRAM->prog_size = READ_PROG_SIZE;
        cfg_FRAM->block_size = BLOCK_SIZE;
        cfg_FRAM->block_count = BLOCK_COUNT;
        cfg_FRAM->cache_size = CACHE_SIZE;
        cfg_FRAM->lookahead_size = 16u;
        cfg_FRAM->block_cycles = 500;
        cfg_FRAM->context = (void *) ctx;

        if (OSAL_MUTEX_Create(&(ctx->mutex)) == OSAL_RESULT_FAIL)
        {
            /*  If the mutex was not created because the memory required to
                hold the mutex could not be allocated then NULL is returned. */
            return FRAM_ERR_MUTEX_CREATE;
        }
        return FRAM_OK;
    }

    void deinit(struct lfs_config *cfg_FRAM) {
        FRAM_context_data_t *ctx = (FRAM_context_data_t *) cfg_FRAM->context;
        if(ctx != nullptr) {
            vPortFree(ctx->txData);
            vPortFree(ctx->rxData);
            vPortFree(ctx);
        }
    }

    // Read a region in a block. Negative error codes are propagated
    // to the user.
    int read(const struct lfs_config *c, lfs_block_t block, lfs_off_t off, void *buffer, lfs_size_t size) {
        uint32_t buff_offset = 0U;
        LOG_PRINT(LOG_LVL_DEBUG, "read() block:%d, offset:%d, size:%d", block, off, size);
        auto u8_buffer = static_cast<uint8_t *>(buffer);

        uint32_t addr;
        FRAM_context_data_t *ctx = (FRAM_context_data_t *) c->context;
        uint8_t *txData = ctx->txData;
        uint8_t *rxData = ctx->rxData;
        while (buff_offset < size) {
            addr = block * c->block_size + off + buff_offset;

            clear_CS_pin(ctx->chip_select);

            txData[0] = FRAM_CMD_READ;
            txData[1] = (uint8_t) (addr >> 16);
            txData[2] = (uint8_t) (addr >> 8);
            txData[3] = (uint8_t) (addr);

            bool was_accepted = false;
            uint16_t timeout_cnt = 0U;
            isTransferDone = false;
            do {
                was_accepted = SPI1_WriteRead(txData, 4U, rxData, READ_PROG_SIZE + 4U);
                if (was_accepted){
                    break;
                }
                if (++timeout_cnt > 10U) {
                    LOG_PRINT(LOG_LVL_ERROR, "Timeout! %d", __LINE__);
                    return FRAM_ERR_READ_TIMEOUT;
                }
                storage::delay(100U);

            } while (!was_accepted);

            int res = wait_for_transfer_done(FRAM_ERR_READ_TIMEOUT);
            if (res < 0)
                return res;

            if (buff_offset >= size) {
                LOG_MESSAGE(LOG_LVL_ERROR, "Overflow in FRAM read!");
                return FRAM_ERR_MEMORY_OVERFLOW;
            }
            memcpy(&u8_buffer[buff_offset], &rxData[4], READ_PROG_SIZE);

            buff_offset += READ_PROG_SIZE;
        }
        return 0;
    }


    // Program a region in a block. The block must have previously
    // been erased. Negative error codes are propagated to the user.
    // May return LFS_ERR_CORRUPT if the block should be considered bad.
    int write(const struct lfs_config *c, lfs_block_t block,
                            lfs_off_t off, const void *buffer, lfs_size_t size) {

        LOG_PRINT(LOG_LVL_DEBUG, "write() block:%d, offset:%d, size:%d", block, off, size);
        uint32_t buff_offset = 0U;

        bool was_accepted = false;
        auto *ctx = (FRAM_context_data_t *) c->context;
        uint8_t *txData = ctx->txData;
        uint8_t *rxData = ctx->rxData;
        uint32_t addr;

        while (buff_offset < size) { // if size is bigger than READ_WRITE_SIZE than do it multiple times
            addr = block * c->block_size + off + buff_offset;
            // Enable Writes to FRAM
            txData[0] = FRAM_CMD_WREN;
            clear_CS_pin(ctx->chip_select);
            //////
            isTransferDone = false;
            uint16_t timeout_cnt = 0U;
            do {
                was_accepted = SPI1_Write(txData, 1U);
                if (was_accepted){
                    break;
                }
                if (++timeout_cnt > 10U){
                    LOG_PRINT(LOG_LVL_ERROR, "Timeout! %d", __LINE__);
                    return FRAM_ERR_WRITE_TIMEOUT;
                }
                storage::delay(100U);
            } while (!was_accepted);

            int res = wait_for_transfer_done(FRAM_ERR_WRITE_TIMEOUT);
            if (res < 0) {
                return res;
            }
            //////

            //Copy the write command and the memory address to write to
            txData[0] = FRAM_CMD_WRITE;
            txData[1] = (uint8_t) (addr >> 16);
            txData[2] = (uint8_t) (addr >> 8);
            txData[3] = (uint8_t) (addr);

            if (buff_offset >= size) {
                LOG_MESSAGE(LOG_LVL_ERROR, "Overflow in FRAM write!");
                 return FRAM_ERR_MEMORY_OVERFLOW;
            }

            //Copy the data to be written to FRAM
            memcpy(&txData[4], buffer, READ_PROG_SIZE);
            clear_CS_pin(ctx->chip_select);
            /////////
            isTransferDone = false;
            timeout_cnt = 0U;
            do {
                was_accepted = SPI1_Write(txData, (4U + READ_PROG_SIZE));
                if (was_accepted){
                    break;
                }
                if (++timeout_cnt > 10U){
                    LOG_PRINT(LOG_LVL_ERROR, "Timeout! %d", __LINE__);
                    return FRAM_ERR_WRITE_TIMEOUT;
                }
                storage::delay(100U);
            } while (true);
            

            res = wait_for_transfer_done(FRAM_ERR_WRITE_TIMEOUT);
            if (res < 0) {
                return res;
            }
            //////////

            /* Read the status of the internal write operation  */
            txData[0] = FRAM_CMD_RDSR;
            clear_CS_pin(ctx->chip_select);

            // will try to read status of FRAM - it reports if internal process of writing was successful
            isTransferDone = false;
            timeout_cnt = 0U;
            do {
                was_accepted = SPI1_WriteRead(txData, 1U, rxData, 2U);
                if (was_accepted){
                    break;
                }
                if (++timeout_cnt > 10U){
                    LOG_PRINT(LOG_LVL_ERROR, "Timeout! %d", __LINE__);
                    return FRAM_ERR_WRITE_TIMEOUT;
                }
                storage::delay(100U); // microseconds
            } while (!was_accepted);


            ////////// check if the received data contains flag that write has been completed. If not read again
            timeout_cnt = 0U;
            while (true)
            {
                res = wait_for_transfer_done(FRAM_ERR_WRITE_TIMEOUT);
                if (res < 0){
                    return res;
                }
                if ((rxData[1] & 0x01)==0) {
                    /* It means write has been completed */
                    break;
                }
                // again read the status of the internal write operation
                txData[0] = FRAM_CMD_RDSR;
                clear_CS_pin(ctx->chip_select);
                SPI1_WriteRead(txData, 1U, rxData, 2U);
                if (++timeout_cnt > 30U) {
                    LOG_PRINT(LOG_LVL_ERROR, "Timeout! %d", __LINE__);
                    return FRAM_ERR_WRITE_TIMEOUT;
                }
            }
            
            buff_offset += READ_PROG_SIZE;
        }
        return FRAM_OK;
    }

    // Erase a block. A block must be erased before being programmed.
    // The state of an erased block is undefined. Negative error codes
    // are propagated to the user.
    // May return LFS_ERR_CORRUPT if the block should be considered bad.
    int erase(const struct lfs_config *c, lfs_block_t block) {
        //commented out, because erasing is not necessary for FRAM
        return FRAM_OK;
    }

    int clear_memory(struct lfs_config *cfg_FRAM){
        int result = FRAM_OK;
        void *data = pvPortMalloc(cfg_FRAM->block_size);
        if (data != nullptr) {
            memset(data, 0xFF, cfg_FRAM->block_size);
            for(uint32_t i=0U;i<cfg_FRAM->block_count;i++) {
                result = write(cfg_FRAM, i, 0U, data, cfg_FRAM->block_size);
                if (result!=FRAM_OK){
                    break;
                }
            }
            vPortFree(data);
        }
        return result;
    }

    // Sync the state of the underlying block device. Negative error codes
    // are propagated to the user.
    int sync(const struct lfs_config *c) {
        return 0;
    }

    int lock(const struct lfs_config *c){
        auto *ctx = (FRAM_context_data_t *) c->context;
        int res = 0;
        if (OSAL_MUTEX_Lock(&(ctx->mutex) , OSAL_WAIT_FOREVER ) == OSAL_RESULT_FAIL)
        {
            res = FRAM_ERR_MUTEX_ACQUIRE;
        }
        return res;
    }

    int unlock(const struct lfs_config *c){
        auto *ctx = (FRAM_context_data_t *) c->context;
        (void) OSAL_MUTEX_Unlock( &(ctx->mutex) );
        return 0;
    }
}
/*******************************************************************************
 End of File
*/