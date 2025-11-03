//
// Created by zz on 5.6.24.
//
#include "tests.h"
#include "storage.h"
#include "lfs.h"
#include "definitions.h"                // SYS function prototypes
#include "FRAM_CY15B104.h"
#include "FLASH_S25FL256.h"
#include <csp/arch/csp_time.h>
#include <crc32.h>

namespace tests {
// low level tests - testing basic IC and driver functionality
// !! WARING - MEMORY DESTRUCTIVE !! (will corrupt memory system and then needs to be formatted)

    bool test_FLASH_IO() {
        bool result1 = FLASH_S25FL256::test_SPI();
        bool result2 = FLASH_S25FL256::test_QSPI();// temporarily disabled

        return result1 && result2;
    }

    bool test_FRAM_IO() {
        bool result1 = FRAM_CY15B104::test();

        return result1;
    }

    bool storage_do_destructive_tests() {
        bool result1 = test_FLASH_IO();
        bool result2 = test_FRAM_IO();

        return result1 && result2;
    }

// NON-DESTRUCTIVE TESTS USING LITTLE FS ///////////////////////////
    bool test_FRAM_rw_count() {
        bool result = true;
        // variables used by the filesystem, allocated on RTOS heap (normally would be on stack, but we are in RTOS task)
        struct lfs_config cfg_FRAM = {0};
        lfs_t lfs = {0};
        lfs_file_t file = {0};

        uint8_t chip_select = 2U;
        LOG_PRINT(LOG_LVL_ERROR, "Starting FRAM2 rw count test for chip_id:%d", chip_select);

        int res = FRAM_CY15B104::init(&cfg_FRAM, chip_select);
        if (res < 0) {
            LOG_PRINT(LOG_LVL_ERROR, "Error initializing FRAM! err.:%d", res);
            result = false;
        }

        if (result)
        {
            // mount the filesystem
            int err = lfs_mount(&lfs, &cfg_FRAM);
            if (err != LFS_ERR_OK) {
                LOG_PRINT(LOG_LVL_ERROR, "FAILED to mount FRAM - err.ID:%d", err);
                result = false;
                // reformat if we can't mount the filesystem
                // this should only happen on the first boot
                /*LOG_MESSAGE_L(LOG_LVL_ERROR, "reformatting FRAM...");
                int ret = lfs_format(&lfs, &cfg_FRAM);

                if (ret == 0) {
                    LOG_MESSAGE(LOG_LVL_ERROR, "OK");
                } else {
                    LOG_PRINT(LOG_LVL_ERROR, "FAILED - %d", ret);
                    return false;
                }

                LOG_MESSAGE_L(LOG_LVL_ERROR, "mounting FRAM...");
                ret = lfs_mount(&lfs, &cfg_FRAM);
                if (ret == 0) {
                    LOG_MESSAGE(LOG_LVL_ERROR, "OK");
                } else {
                    LOG_PRINT(LOG_LVL_ERROR, "FAILED - err.ID:%d", ret);
                    return false;
                }*/

            } else {
                LOG_MESSAGE(LOG_LVL_ERROR, "succesfully mounted FRAM");

                // read current count
                uint32_t rw_count = 0U;
                result = LFS_ERR_OK == lfs_file_open(&lfs, &file, "rw_count", LFS_O_RDWR | LFS_O_CREAT);
                result = result && (0<=lfs_file_read(&lfs, &file, &rw_count, sizeof(rw_count)));

                // update rw count
                rw_count += 1U;
                result = result && (LFS_ERR_OK == lfs_file_rewind(&lfs, &file));
                result = result && (0<=lfs_file_write(&lfs, &file, &rw_count, sizeof(rw_count)));

                // remember the storage is not updated until the file is closed successfully
                result = result && (LFS_ERR_OK == lfs_file_close(&lfs, &file));

                // release any resources we were using
                result = result && (LFS_ERR_OK == lfs_unmount(&lfs));

                //release driver allocated data
                FRAM_CY15B104::deinit(&cfg_FRAM);

                // print the rw count
                LOG_PRINT(LOG_LVL_INFO, "rw_count: %d", rw_count);
            }
        }
        return result;
    }

/*
 * Test that formats FLASH if it is not already, mount it, reads file with number indicating rw_count increments and
 * writes it back.
 */
    bool test_FLASH_rw_count() {
        bool result = true;
        // variables used by the filesystem, allocated on RTOS heap (normally would be on stack, but we are in RTOS task)
        struct lfs_config cfg_FLASH = {0};
        lfs_t lfs = {0};
        lfs_file_t file = {0};
        static uint8_t chip_select = 1U;
        LOG_PRINT(LOG_LVL_ERROR, "Starting FLASH1 rw count test for chip_id:%d", chip_select);

        int res = FLASH_S25FL256::init(&cfg_FLASH, chip_select);
        if (res < 0) {
            LOG_PRINT(LOG_LVL_ERROR, "Error initializing FLASH! err.:%d", res);
            result = false;
        }

        if (result)
        {
            // mount the filesystem
            int err = lfs_mount(&lfs, &cfg_FLASH);
            if (err != LFS_ERR_OK) {
                LOG_PRINT(LOG_LVL_ERROR, "FAILED to mount the system, err:%d", err);
                result = false;
                // reformat if we can't mount the filesystem
                // this should only happen on the first boot
                /*LOG_MESSAGE_L(LOG_LVL_ERROR, "reformatting FLASH...");
                int ret = lfs_format(&lfs, &cfg_FLASH);

                if (ret == 0) {
                    LOG_MESSAGE(LOG_LVL_ERROR, "OK");
                } else {
                    LOG_PRINT(LOG_LVL_ERROR, "FAILED - %d", ret);
                    return false;
                }

                LOG_MESSAGE_L(LOG_LVL_ERROR, "mounting FLASH...");
                ret = lfs_mount(&lfs, &cfg_FLASH);
                if (ret == 0) {
                    LOG_MESSAGE(LOG_LVL_ERROR, "OK");
                } else {
                    LOG_PRINT(LOG_LVL_ERROR, "FAILED - %d", ret);
                    return false;
                }*/
            }else
            {
                LOG_MESSAGE(LOG_LVL_ERROR, "successfully mounted FLASH");


                // read current count
                uint32_t rw_count = 0U;
                result = (LFS_ERR_OK == lfs_file_open(&lfs, &file, "rw_count", LFS_O_RDWR | LFS_O_CREAT));
                result = result && (0<= lfs_file_read(&lfs, &file, &rw_count, sizeof(rw_count)));

                // update rw count
                rw_count += 1U;
                result = result && (LFS_ERR_OK == lfs_file_rewind(&lfs, &file));
                result = result && (0<= lfs_file_write(&lfs, &file, &rw_count, sizeof(rw_count)));

                // remember the storage is not updated until the file is closed successfully
                result = result && (LFS_ERR_OK == lfs_file_close(&lfs, &file));

                // release any resources we were using
                result = result && (LFS_ERR_OK == lfs_unmount(&lfs));

                //release driver allocated data
                FLASH_S25FL256::deinit(&cfg_FLASH);

                // print the rw count
                LOG_PRINT(LOG_LVL_INFO, "rw_count: %d", rw_count);
            }
        }
        return result;
    }

    bool storage_read_write_test() {
        const char *fram_file1 = "/FRAM0/test_storage_rw.cfg";
        const char *flash_file1 = "/FLASH0/test_storage_rw.cfg";

        bool result = true;
        LOG_PRINT(LOG_LVL_ALWAYS, "---FRAM---");
        if (!storage_read_write_test(fram_file1, 1024U, true)) {
            result = false;
        }

        LOG_PRINT(LOG_LVL_ALWAYS, "---FLASH---");
        if (!storage_read_write_test(flash_file1, 1024U, true)) {
            result = false;
        }

        LOG_PRINT(LOG_LVL_ALWAYS, "---FRAM---");
        if (!storage_read_write_test(fram_file1, 10240U, true)) {
            result = false;
        }

        LOG_PRINT(LOG_LVL_ALWAYS, "---FLASH---");
        if (!storage_read_write_test(flash_file1, 10240U, true)) {
            result = false;
        }

        if(!storage::file_remove(flash_file1)){
            LOG_PRINT(LOG_LVL_ALWAYS,
                            "Unable to remove file '%s'!", flash_file1);
            result = false;
        }
        if(!storage::file_remove(fram_file1)){
            LOG_PRINT(LOG_LVL_ALWAYS,
                            "Unable to remove file '%s'!", fram_file1);
            result = false;
        }
        return result;
    }
    bool storage_read_write_offset_test() {
        const char *fram_file1 = "/FRAM0/test_storage_off_rw.cfg";
        const char *flash_file1 = "/FLASH0/test_storage_off_rw.cfg";

        bool result = true;
        bool create_first = false;
        for (int i=0;i<2;i++)
        {
            create_first = i==1;
            LOG_PRINT(LOG_LVL_ALWAYS, "---CREATING FILE FIRST: %d---", static_cast<int>(create_first))
            LOG_PRINT(LOG_LVL_ALWAYS, "---FRAM---");
            if (!storage_read_write_offset_test(fram_file1, 1U, 100000U, create_first)) {
                result = false;
            }
            if(!storage::file_remove(fram_file1)){
                LOG_PRINT(LOG_LVL_ALWAYS,
                                "Unable to remove file '%s'!", flash_file1);
                result = false;
            }

            LOG_PRINT(LOG_LVL_ALWAYS, "---FLASH---");
            if (!storage_read_write_offset_test(flash_file1, 1U, 100000U, create_first)) {
                result = false;
            }
            if(!storage::file_remove(flash_file1)){
                LOG_PRINT(LOG_LVL_ALWAYS,
                                "Unable to remove file '%s'!", flash_file1);
                result = false;
            }

            LOG_PRINT(LOG_LVL_ALWAYS, "---FRAM---");
            if (!storage_read_write_offset_test(fram_file1, 1024U, 100000U, create_first)) {
                result = false;
            }

            if(!storage::file_remove(fram_file1)){
                LOG_PRINT(LOG_LVL_ALWAYS,
                                "Unable to remove file '%s'!", fram_file1);
                result = false;
            }

            LOG_PRINT(LOG_LVL_ALWAYS, "---FLASH---");
            if (!storage_read_write_offset_test(flash_file1, 1024U,  100000U, create_first)) {
                result = false;
            }
            if(!storage::file_remove(flash_file1)){
                LOG_PRINT(LOG_LVL_ALWAYS,
                                "Unable to remove file '%s'!", flash_file1);
                result = false;
            }
        }

        return result;
    }

    bool storage_full_capacity_test() {
        bool result = true;
        bool FRAM0_res = true;
        bool FLASH0_res = true;

        LOG_PRINT(LOG_LVL_ALWAYS,
                            "-- FRAM0 FULL capacity test --");
        (void)storage::unmount_device("FRAM0");
        if (!storage::format_device("FRAM0", false))
        {
            result = false;
        }else
        {
            if (storage::mount_device("FRAM0"))
            {
                FRAM0_res = storage_full_capacity_test("/FRAM0/test_storage_", ".cfg");
                LOG_PRINT(LOG_LVL_ALWAYS,
                                    "-- FLASH0 FULL capacity test --");
                (void)storage::unmount_device("FLASH0");
                if (!storage::format_device("FLASH0", false))
                {
                    result = false;
                }else
                {
                    if (storage::mount_device("FLASH0"))
                    {
                        FLASH0_res = storage_full_capacity_test("/FLASH0/test_storage_", ".cfg");
                    }
                    else
                    {
                        result = false;
                    }
                }
            }else
            {
                result = false;
            }
        }
        if (result && FRAM0_res && FLASH0_res) {
            LOG_PRINT(LOG_LVL_ALWAYS,
                            "-- FULL capacity tests PASSED --");
        }else {
            LOG_PRINT(LOG_LVL_ALWAYS,
                            "-- FULL capacity tests FAILED!! --");
        }
        return result && FRAM0_res && FLASH0_res;
    }

    bool storage_full_capacity_test(const char * files_path, const char * suffix) {
        const uint32_t file_cnt_max = 2500U;
        uint32_t file_cnt = 0U;
        const uint32_t file_size = 16000U; // it is better than 16384 because blocks are for FLASH for example 4kB so
        // it will occupy 4 of them, and not 4 and a bit
        bool result = true;
        uint32_t file_crc_list[file_cnt_max] = {};

        uint8_t *file_data = reinterpret_cast<uint8_t*>(pvPortMalloc(file_size));
        const int file_path_len = strlen(files_path) + strlen(suffix) + 5U;
        char *file_path = reinterpret_cast<char*>(pvPortMalloc(file_path_len)); // 5 places = 4 digits + 1 null termination
        const int prefix_len = strlen(files_path);

        strncpy(file_path, files_path, file_path_len);

        LOG_PRINT(LOG_LVL_ALWAYS,
                            "Creating files...");
        for (uint32_t f = 0U; f < file_cnt_max; f++) {
            //append end of the filename with number and suffix e.g. 0005.cfg
            snprintf(&file_path[prefix_len], file_path_len-prefix_len, "%04lu", f);
            strncpy(&file_path[prefix_len+4U], suffix, file_path_len - prefix_len-4);
            file_path[file_path_len-1] = '\0';
            ///
            uint32_t seed = csp_get_ms();
            uint32_t crc_exp =0xFFFFFFFF;

            for(uint32_t i = 0U; i<file_size; i++){
                file_data[i] = static_cast<uint8_t>(seed * i); // create some random data
                crc_exp = chksum_crc32_step(crc_exp, file_data[i]);
            }
            crc_exp = chksum_crc32_step_4b(crc_exp, file_size);
            crc_exp = crc_exp ^ 0xFFFFFFFF; // finish CRC
            file_crc_list[f] = crc_exp; // store expected crc

            if (!storage::file_write(file_path, file_data, file_size)) {
                break;
            }
            file_cnt ++;
            LOG_PRINT(LOG_LVL_ALWAYS,
                      "Created file %s", file_path);

            if (file_cnt%100U == 0U)
            {
                HeapStats_t heapStats;
                vPortGetHeapStats(&heapStats);
                LOG_PRINT(LOG_LVL_ALWAYS, "Free heap:\t\t %lu B", (uint32_t)heapStats.xAvailableHeapSpaceInBytes);
            }
        }
        if (file_cnt == 0U) {
            result = false;
        }else {
            LOG_PRINT(LOG_LVL_ALWAYS,
                                "Created %d files.", file_cnt);
            // try to delete last file, it was not able to write it completely, so maybe there is some remainder
            storage::file_remove(file_path);
        }
        vPortFree(file_data);

        if (result) {
            LOG_MESSAGE(LOG_LVL_ALWAYS,
                                "Verifying CRC of written files...");
            bool end_loop = false;
            for (uint32_t f = 0U; f < file_cnt; f++) {
                uint32_t read_size = 0U;
                uint8_t *read_buffer = nullptr;
                //append end of the filename with number and suffix e.g. 0005.cfg
                snprintf(&file_path[prefix_len], file_path_len-prefix_len, "%04lu", f);
                strncpy(&file_path[prefix_len+4U], suffix, file_path_len - prefix_len-4);
                file_path[file_path_len-1] = '\0';
                ///
                if (storage::file_read(file_path, &read_buffer, &read_size)) {
                    uint32_t crc_real =0xFFFFFFFF;
                    for(uint32_t i = 0U; i<read_size; i++){
                        crc_real = chksum_crc32_step(crc_real, read_buffer[i]);
                    }
                    crc_real = chksum_crc32_step_4b(crc_real, read_size);
                    crc_real = crc_real ^ 0xFFFFFFFF; // finish CRC

                    if (read_size != file_size) {
                        LOG_PRINT(LOG_LVL_ALWAYS,
                                "File size mismatch for file n.o. %d", f);
                        end_loop = true;
                    }
                    if (crc_real != file_crc_list[f]) {
                        LOG_PRINT(LOG_LVL_ALWAYS,
                                "File CRC mismatch for file n.o. %d", f);
                        end_loop = true;
                    }
                }else {
                    LOG_PRINT(LOG_LVL_ALWAYS,
                                "Unable to read file n.o. %d", f);
                    end_loop = true;
                }
                if (read_buffer != nullptr) {
                    vPortFree(read_buffer);
                }
                if (end_loop) {
                    result = false;
                    break;
                }
            }
            //cleanup - remove all created files
            for (uint32_t f = 0U; f < file_cnt; f++) {
                //append end of the filename with number and suffix e.g. 0005.cfg
                snprintf(&file_path[prefix_len], file_path_len-prefix_len, "%04lu", f);
                strncpy(&file_path[prefix_len+4U], suffix, file_path_len - prefix_len-4);
                file_path[file_path_len-1] = '\0';

                if (!storage::file_remove(file_path)) {
                    LOG_PRINT(LOG_LVL_ALWAYS,
                                "Unable to remove file n.o. %d", f);
                    result = false;
                }
            }
        }

        vPortFree(file_path);
        return result;
    }

    /* This method creates dummy file with given size and will make verification by reading it back */
    bool storage_read_write_test(const char *filepath, const uint32_t arr_size, bool print_speeds) {
        uint8_t *arr = reinterpret_cast<uint8_t*>(pvPortMalloc(arr_size));

        uint32_t seed = csp_get_ms();
        for(uint32_t i = 0U; i<arr_size; i++){
            arr[i] = static_cast<uint8_t>(seed*i);// create some random data
        }
        uint32_t write_size = arr_size;

        uint32_t duration=0U;

        uint32_t start = csp_get_ms();
        bool result = storage::file_write(filepath, arr, write_size);
        duration = csp_get_ms() - start;
        if (duration==0U){ duration = 1U;}
        if (print_speeds) {
            LOG_PRINT(LOG_LVL_ALWAYS, "Write of %d B took %d ms (%d B/s)", arr_size, duration, (arr_size*1000U)/(duration));
        }
        if (result) {
            uint32_t read_size;
            uint8_t *read_buffer;
            start = csp_get_ms();
            if (storage::file_read(filepath, &read_buffer, &read_size)) {
                duration = csp_get_ms() - start;
                if (duration==0U){ duration = 1U;}
                if (print_speeds) {
                    LOG_PRINT(LOG_LVL_ALWAYS, "Read of %d B took %d ms (%d B/s)", arr_size, duration, (arr_size*1000U)/(duration));
                }
                if (write_size != read_size) {
                    LOG_PRINT(LOG_LVL_ERROR, "Size mismatch!");
                    result = false;
                } else {
                    if (memcmp(static_cast<void *>(read_buffer), static_cast<void *>(arr), read_size) == 0) {
                        result = true;
                    } else {
                        LOG_PRINT(LOG_LVL_ERROR, "Data mismatch!");
                        result = false;
                    }
                }
            } else {
                LOG_PRINT(LOG_LVL_ERROR, "Failed to read test file!");
                result = false;
            }
            if (read_buffer != nullptr){
                vPortFree(read_buffer); // release allocated buffer from file_read()
            }
        } else {
            LOG_PRINT(LOG_LVL_ERROR, "Failed to write test file! %s", filepath);
        }

        if (arr != nullptr){
            vPortFree(arr); // release allocated buffer from file_read()
        }

        return result;
    }
    /* Tests read write with different offsets to see the timing difference */
    bool storage_read_write_offset_test(const char *filepath, const uint32_t arr_size, const uint32_t max_offset, bool create_first)
    {
        uint8_t *arr = reinterpret_cast<uint8_t*>(pvPortCalloc(arr_size,1U));
        bool result = true;

        if (create_first)
        {
            uint32_t start = csp_get_ms();
            //create the file first
            result = storage::file_write(filepath, arr, arr_size, max_offset);
            if (!result)
            {
                LOG_PRINT(LOG_LVL_ERROR, "Failed to create the file %s", filepath);
            }else
            {
                uint32_t duration = csp_get_ms() - start;
                LOG_PRINT(LOG_LVL_ALWAYS, "Creating the file took %u ms", duration);
            }
        }
        if (result){
            uint32_t seed = csp_get_ms();
            for(uint32_t i = 0U; i<arr_size; i++){
                arr[i] = static_cast<uint8_t>(seed*i);// create some random data
            }

            uint32_t durations[4]={};
            uint32_t offsets[4]={ 0U, max_offset/4U, 2U*max_offset/4U, 3U*max_offset/4U};

            result = true;
            for(uint32_t f = 0U; f < 4U; f++){
                uint32_t start = csp_get_ms();
                result = result && storage::file_write(filepath, arr, arr_size, offsets[f], LFS_O_WRONLY | LFS_O_CREAT);
                durations[f] = csp_get_ms() - start;
                if (!result)
                {
                    break;
                }
            }

            if (result)
            {
                for(uint32_t f = 0U; f < 4U; f++)
                {
                    if (durations[f]==0U){ durations[f] = 1U;}
                    LOG_PRINT(LOG_LVL_ALWAYS, "Write of %d B with offset %d took %d ms (%d B/s)", arr_size, offsets[f], durations[f], (arr_size*1000U)/(durations[f]));
                }

                result = true;
                uint32_t read_size = 0U;
                uint8_t *read_buffer = nullptr;
                for(uint32_t f = 0U; f < 4U; f++){
                    uint32_t start = csp_get_ms();
                    result = result && storage::file_read(filepath, &read_buffer, &read_size, offsets[f], arr_size);
                    durations[f] = csp_get_ms() - start;

                    vPortFree(read_buffer); // release allocated buffer from file_read()
                    read_buffer = nullptr;
                }
                if (result)
                {
                    for(uint32_t f = 0U; f < 4U; f++)
                    {
                        if (durations[f]==0U){ durations[f] = 1U;}
                        LOG_PRINT(LOG_LVL_ALWAYS, "Read of %d B with offset %d took %d ms (%d B/s)", arr_size, offsets[f], durations[f], (arr_size*1000U)/(durations[f]));
                    }
                }else
                {
                    LOG_PRINT(LOG_LVL_ERROR, "Failed to read file %s", filepath);
                }
            }else
            {
                LOG_PRINT(LOG_LVL_ERROR, "Failed to write file %s", filepath);
            }
        }
        if (arr != nullptr){
            vPortFree(arr); // release allocated buffer from file_read()
        }

        return result;
    }
}