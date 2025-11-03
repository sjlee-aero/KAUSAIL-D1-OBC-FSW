//
// Created by zz on 3.4.24.
//

/**
   Extract filename component from path
*/
#include "storage.h"

#include <locale>

#include "lfs.h"
#include "definitions.h"                // SYS function prototypes
#include "FRAM_CY15B104.h"
#include "FLASH_S25FL256.h"
#include "commons.h"
#include <stdlib.h>     /* strtol */

namespace storage {
    // this array holds all currently mounted points
    mount_point_t* mount_points[MAX_MOUNT_POINTS] = {nullptr};

    bool check_filename(const char *filename)
    {
        bool result = true;
        for (size_t i=0U;i<strlen(filename) && i<256U;i++)
        {
            if (!std::isalnum(filename[i]) && filename[i]!= U'.' && filename[i]!= U'_'
                && filename[i]!= U'.' && filename[i]!= U'-' && filename[i]!= U'/')
            {
                result = false;
                break;
            }
        }
        return result;
    }

    /* This function will return mount point from mount points array 'mount_points'
     * Note: have to deallocate ptr path_without_mount_device (only if was given) and if this function
     * didn't return nullptr
     */
    mount_point_t* get_mount_point(const char * const path, char **path_without_mount_device){
        mount_point_t* result_t = nullptr;
        bool result = false;
        int found_mount_cfg = 0;
        uint16_t device_name_len = 0U;
        // the given path starts with mount device name
        // by that, identify mount_config
        // path can contain /FRAM0 or more like /FRAM0/folder1/file.cfg, but only the first part applies

        size_t len = strlen(path);
        if(len>1U && path[0]=='/') {

            //make local copy, otherwise the string would be affected (replacing spaces for null chars)
            auto parse_path = reinterpret_cast<char *>(pvPortMalloc(len * sizeof(char)));
            strcpy(parse_path, &path[1]); // without slash
            char *pch = strtok(parse_path, "/");
            if (pch != nullptr) { // just first part
                //check currently mounted devices
                for (int i = 0; i < MAX_MOUNT_POINTS; i++) {
                    if (mount_points[i]!=nullptr) { // is not free
                        if (strcmp(mount_points[i]->device_name, pch) == 0) {
                            result = true; // stop, we found it
                            found_mount_cfg = i;
                            device_name_len = strlen(pch) + 2U;
                            break;
                        }
                    }
                }
            }
            vPortFree(parse_path);

            if(result) {
                if (mount_points[found_mount_cfg]->cfg != nullptr) {
                    result = true;
                    if(path_without_mount_device != nullptr) { // only if the argument is given
                        *path_without_mount_device = reinterpret_cast<char *>(pvPortMalloc(len * sizeof(char)));
                        if (device_name_len >= len) {
                            //too short, put empty string
                            *path_without_mount_device[0] = '\0';
                        } else {
                            strncpy(*path_without_mount_device, &path[device_name_len], len);

                            (*path_without_mount_device)[len - device_name_len] = '\0';
                        }
                    }

                }
            }
        }else{
            result = false;
        }

        if(!result){
            result_t = nullptr;
        }else{
            result_t = mount_points[found_mount_cfg];
        }
        return result_t;
    }

    bool mount_device(const char *mount_device_name, bool without_lfs_mount){
        bool result = true;

        //check currently mounted devices, if we already have mounted that device_name
        for (auto & mount_point : mount_points) {
            if (mount_point!=nullptr) { // is not free
                if (strcmp(mount_point->device_name, mount_device_name) == 0) {
                    result = false; // stop, it is already mounted
                    LOG_PRINT(LOG_LVL_ERROR, "Device is already mounted!");
                    break;
                }
            }
        }
        mount_point_t* new_mount_point = nullptr;
        if(result) {
            new_mount_point = reinterpret_cast<mount_point_t *>(pvPortMalloc(sizeof(mount_point_t)));

            uint32_t device_path_len = strlen(mount_device_name);
            int chip_select = 0;
            int res;

            new_mount_point->cfg = reinterpret_cast<lfs_config *>(pvPortCalloc(1, sizeof(lfs_config)));
            new_mount_point->lfs = reinterpret_cast<lfs_t *>(pvPortCalloc(1, sizeof(lfs_t)));

            if (device_path_len > 0U) {
                if (strncmp(mount_device_name, FLASH_DEVICE_NAME, strlen(FLASH_DEVICE_NAME)) == 0) {
                    char *p_end=nullptr;
                    const char *str = &mount_device_name[strlen(FLASH_DEVICE_NAME)];
                    long l_val = strtol(str, &p_end, 10);
                    if (p_end != str && device_path_len==strlen(FLASH_DEVICE_NAME)+1U) // it is number and there is just one digit
                    {
                        chip_select = l_val;
                        if (chip_select >= 0 && chip_select <= 3) {
                            res = FLASH_S25FL256::init(new_mount_point->cfg, static_cast<uint8_t>(chip_select));
                            if (res < 0) {
                                LOG_PRINT(LOG_LVL_ERROR, "Error initializing FLASH! err.:%d", res);
                                result = false;
                            } else {
                                result = true;
                            }
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "Bad device number! %d", chip_select);
                            result = false;
                        }
                    }else
                    {
                        LOG_PRINT(LOG_LVL_ERROR, "Bad device number!");
                        result = false;
                    }
                } else if (strncmp(mount_device_name, FRAM_DEVICE_NAME, strlen(FRAM_DEVICE_NAME)) == 0) {
                    char *p_end=nullptr;
                    const char *str = &mount_device_name[strlen(FRAM_DEVICE_NAME)];
                    long l_val = strtol(str, &p_end, 10);
                    if (p_end != str && device_path_len==strlen(FRAM_DEVICE_NAME)+1U) // it is number and there is just one digit
                    {
                        chip_select = l_val;
                        if (chip_select >= 0 && chip_select <= 2) {
                            res = FRAM_CY15B104::init(new_mount_point->cfg, static_cast<uint8_t>(chip_select));
                            if (res < 0) {
                                LOG_PRINT(LOG_LVL_ERROR, "Error initializing FRAM! err.:%d", res);
                                result = false;
                            } else {
                                result = true;
                            }
                        } else {
                            LOG_PRINT(LOG_LVL_ERROR, "Bad device number! %d", chip_select);
                            result = false;
                        }
                    }else
                    {
                        LOG_PRINT(LOG_LVL_ERROR, "Bad device number!");
                        result = false;
                    }
                } else {
                    result = false;
                }
                if (result) {
                    int err = 0;
                    if(!without_lfs_mount) {
                        // mount the filesystem
                        err = lfs_mount(new_mount_point->lfs, new_mount_point->cfg);
                    }
                    if (err < 0) {
                        LOG_PRINT(LOG_LVL_ERROR, "Failed to mount filesystem! error:%d", err);
                        result = false;
                    } else {
                        result = true;
                        (void)strcpy(new_mount_point->device_name, mount_device_name);

                        // all good, so add it to the list - find first free
                        bool found_free = false;
                        for (auto & mount_point : mount_points) {
                            if (mount_point==nullptr) { // is free
                               mount_point = new_mount_point;
                               found_free = true;
                               break;
                            }
                        }
                        if(found_free) {
                            result = true;
                        }else{
                            LOG_MESSAGE(LOG_LVL_ERROR, "No free slot for mount point!");
                            result = false;
                        }
                    }
                }
            }
        }
        if(!result){ // release resources
            if(new_mount_point!=nullptr) {
                //deinit what was partially created
                if (strncmp(mount_device_name, FLASH_DEVICE_NAME, strlen(FLASH_DEVICE_NAME)) == 0) {
                    FLASH_S25FL256::deinit(new_mount_point->cfg); //release driver allocated data
                } else if (strncmp(mount_device_name, FRAM_DEVICE_NAME, strlen(FRAM_DEVICE_NAME)) == 0) {
                    FRAM_CY15B104::deinit(new_mount_point->cfg); //release driver allocated data
                }
                if (new_mount_point->cfg != nullptr) {
                    vPortFree(new_mount_point->cfg);
                    new_mount_point->cfg = nullptr;
                }
                if (new_mount_point->lfs != nullptr) {
                    vPortFree(new_mount_point->lfs);
                    new_mount_point->lfs = nullptr;
                }

                vPortFree(new_mount_point);
            }
        }
        return result;
    }

    bool unmount_device(const char *mount_device_name) {
        bool result = true;

        // add '/' to the beginning, so make path from device name
        auto mount_path = reinterpret_cast<char*>(pvPortMalloc(strlen(mount_device_name)+2U));
        (void)strcpy(&mount_path[1], mount_device_name);
        mount_path[0] = '/';
        mount_point_t * mp = get_mount_point(mount_path);
        vPortFree(mount_path);
        if(mp == nullptr){
            //mount device in path is not mounted
            result = false;
        }else {
            if(mp->lfs != nullptr) {
                // release any resources we were using
                int ret = lfs_unmount(mp->lfs);
                if (ret < 0) {
                    LOG_PRINT(LOG_LVL_ERROR, "Failed to unmount lfs! Return code:%d", ret);
                    result = false;
                }
            }

            if (strncmp(mount_device_name, FLASH_DEVICE_NAME, strlen(FLASH_DEVICE_NAME)) == 0) {
                FLASH_S25FL256::deinit(mp->cfg); //release driver allocated data
            } else if (strncmp(mount_device_name, FRAM_DEVICE_NAME, strlen(FRAM_DEVICE_NAME)) == 0) {
                FRAM_CY15B104::deinit(mp->cfg); //release driver allocated data
            } else {
                result = false;
            }

            if (result) {
                if (mp->cfg != nullptr) {
                    vPortFree(mp->cfg);
                    mp->cfg = nullptr;
                }
                if (mp->lfs != nullptr) {
                    vPortFree(mp->lfs);
                    mp->lfs = nullptr;
                }

                //now just find the mount point in global "mount_points", because zeroing mp would not affect it
                for (auto & mount_point : mount_points) {
                    if (mount_point!=nullptr) { // is not free
                        if (strcmp(mount_point->device_name, mp->device_name) == 0) {
                            vPortFree(mount_point);
                            mount_point = nullptr;
                            break;
                        }
                    }
                }
            }
        }
        return result;
    }

    /*
     * Device must be unmounted. This method mount and format the memory device.
     * if do_clear_mem is true, clears all bytes of memory to 0xFF, not performing littleFS format
     * */
    bool format_device(const char *mount_device_name, bool do_clear_mem) {
        bool result = true;
        LOG_MESSAGE_L(LOG_LVL_INFO, "formatting device...");

        //check currently mounted devices, if we already have mounted that device_name
        for (auto & mount_point : mount_points) {
            if (mount_point!=nullptr) { // is not free
                if (strcmp(mount_point->device_name, mount_device_name) == 0) {
                    result = false; // stop, it is already mounted
                    LOG_PRINT(LOG_LVL_ERROR, "Device for formatting cannot be mounted!");
                    break;
                }
            }
        }
        if(result){ // if we are not mounted
            // add '/' to the beginning, so make path from device name
            auto mount_path = reinterpret_cast<char*>(pvPortMalloc(strlen(mount_device_name)+2U));
            (void)strcpy(&mount_path[1], mount_device_name);
            mount_path[0] = '/';
            result = mount_device(mount_device_name, true);
            if(result) {
                mount_point_t *mp = get_mount_point(mount_path);
                if (mp == nullptr) {
                    //mount device in path is not mounted
                    result = false;
                } else {
                    if(do_clear_mem){
                        if (strncmp(mount_device_name, FLASH_DEVICE_NAME, strlen(FLASH_DEVICE_NAME)) == 0) {
                            int res = FLASH_S25FL256::clear_memory(mp->cfg);
                            if (res < 0) {
                                LOG_PRINT(LOG_LVL_ERROR, "Error clearing FLASH! err.:%d", res);
                                result = false;
                            } else {
                                result = true;
                            }
                        } else if (strncmp(mount_device_name, FRAM_DEVICE_NAME, strlen(FRAM_DEVICE_NAME)) == 0) {
                            int res = FRAM_CY15B104::clear_memory(mp->cfg);
                            if (res < 0) {
                                LOG_PRINT(LOG_LVL_ERROR, "Error clearing FRAM! err.:%d", res);
                                result = false;
                            } else {
                                result = true;
                            }
                        } else {
                            result = false;
                        }
                    }
                    if (result){
                        int ret = lfs_format(mp->lfs, mp->cfg);
                        if (ret != 0) {
                            LOG_PRINT(LOG_LVL_ERROR, "FAILED - %d", ret);
                            result = false;
                        } else {
                            result = true;
                        }
                    }
                    //free lfs, because format left device unmounted
                    if (mp->lfs != nullptr) {
                        vPortFree(mp->lfs);
                        mp->lfs = nullptr;
                    }

                    //next unmount to proper handle on our side (lfs is nullptr so no lfs_unmount is called)
                    if (!unmount_device(mount_device_name)) {
                        LOG_PRINT(LOG_LVL_ERROR, "Failed to unmount after formatting!");
                        result = false;
                    }
                }
            }
            vPortFree(mount_path);
        }
        return result;
    }

    bool file_open(const char *filepath, lfs_file_t *file, lfs_t*(&lfs), int flags)
    {
        bool result = true;

        if (flags == -1) {// create if not exists, truncate to zero if exists, write access
            flags = LFS_O_WRONLY | LFS_O_CREAT | LFS_O_TRUNC;
        }

        char *sub_filepath = nullptr;
        mount_point_t * mp = get_mount_point(filepath, &sub_filepath);
        if(mp == nullptr){
            //mount device in path is not mounted
            result = false;
        }else {
            if (!check_filename(sub_filepath))
            {
                LOG_PRINT(LOG_LVL_ERROR, "Invalid character detected in string '%s'", sub_filepath);
                result = false;
            }else
            {
                // variables used by the filesystem, allocated on RTOS heap (normally would be on stack, but we are in RTOS task)
                lfs = mp->lfs;
                int ret = 0;

                ret = lfs_file_open(mp->lfs, file, sub_filepath, flags);
                if (ret < 0) {
                    LOG_PRINT(LOG_LVL_ERROR, "Failed to open the file '%s'! Return code:%d",filepath, ret);
                    result = false;
                }
            }
        }
        vPortFree(sub_filepath);
        return result;
    }

    bool file_close(lfs_file_t *file, lfs_t* lfs)
    {
        bool result = false;
        if (lfs!=nullptr && file !=nullptr)
        {
            int ret = lfs_file_close(lfs, file);
            if (ret < 0) {
                LOG_PRINT(LOG_LVL_ERROR, "Failed to close the file! Return code:%d", ret);
                result = false;
            }else
            {
                result = true;
            }
        }
        return result;
    }
    bool file_flush(lfs_file_t *file, lfs_t* lfs)
    {
        bool result = false;
        if (lfs!=nullptr && file !=nullptr)
        {
            int ret = lfs_file_sync(lfs, file);
            if (ret < 0) {
                LOG_PRINT(LOG_LVL_ERROR, "Failed to flush the file! Return code:%d", ret);
                result = false;
            }else
            {
                result = true;
            }
        }
        return result;
    }


/*
 * Writes file to filesystem, using buffer and size.
 * FLags are optional, see lfs.h for enumerations. Join flags by OR (e.g. LFS_O_RDWR | LFS_O_CREAT)
 *
 * */
    bool file_write(const char *filepath, const uint8_t *buffer, uint32_t buffer_size, uint32_t offset, int flags) {
        bool result = true;

        lfs_file_t file = {nullptr};
        lfs_t *lfs = nullptr;
        if (!file_open(filepath, &file, lfs, flags))
        {
            result = false;
        }else{
            result = file_write(filepath, &file, lfs, buffer, buffer_size, offset);
            // remember the storage is not updated until the file is closed successfully
            if (!file_close(&file, lfs))
            {
                result=false;
            }
        }

        return result;
    }

    bool file_write(const char *filepath, lfs_file_t *file, lfs_t* lfs, const uint8_t *buffer, uint32_t buffer_size, uint32_t offset)
    {
        bool result = true;
        int ret = 0;
        int32_t bytes_written = 0;

        //TODO: performance upgrade - we dont have to do seek always, but just in case of change,
        // this can be handled on storage level

        ret = lfs_file_seek(lfs, file, static_cast<lfs_soff_t>(offset), 0);
        if (ret < 0) {
            result = false;
        }
        if(result) {
            bytes_written = lfs_file_write(lfs, file, buffer, buffer_size);
        }
        if (result) {
            if (bytes_written < 0) {
                LOG_PRINT(LOG_LVL_ERROR, "Failed to write the file! err:%d", bytes_written);
                result = false;
            } else {
                if(offset>0U){
                    LOG_PRINT(LOG_LVL_DEBUG, "Written %dB with offset %d to file '%s'", bytes_written,
                                    offset, filepath);
                }else {
                    LOG_PRINT(LOG_LVL_DEBUG, "Written %dB to file '%s'", bytes_written, filepath);
                }
                result = true;
            }
        }
        return result;
    }

    // always return null terminated string, so real size is +1 read_size
    bool file_read(const char *filepath, uint8_t **buffer, uint32_t *read_size, uint32_t offset,
                   uint32_t max_len) {
        bool result = true;

        lfs_file_t file = {nullptr};
        lfs_t *lfs = nullptr;
        if (!file_open(filepath, &file, lfs, LFS_O_RDWR))
        {
            result = false;
        }else{
            if (!file_read(filepath, &file, lfs, buffer, read_size, offset, max_len))
            {
                result = false;
            }
            // remember the storage is not updated until the file is closed successfully
            if (!file_close(&file, lfs))
            {
                result = false;
            }
        }
        return result;
    }
    // always return null terminated string, so real size is +1 read_size
    bool file_read(const char *filepath, lfs_file_t *file, lfs_t* lfs, uint8_t **buffer, uint32_t *read_size,
        uint32_t offset, uint32_t max_len) {
        bool result = false;

        *buffer = nullptr; // reset at start, then if this function succeeds it will malloc buffer
        uint32_t local_read_size = 0U;
        if (read_size == nullptr) // pointer to get read size was not given
        {
            read_size = &local_read_size; // use local read size, it will diminish after
        }
        *read_size = lfs_file_size(lfs, file);
        if (*read_size <= 0U) {
            result = false;
        } else {
            //TODO: performance upgrade - we dont have to do seek always, but just in case of change,
            // this can be handled on storage level

            if(*read_size>offset)
            {
                *read_size -= offset; // we will not read all lines, it will be smaller by offset

                int res = lfs_file_seek(lfs, file, static_cast<lfs_soff_t>(offset), 0);
                if(res >= 0) {
                    result = true;
                }
            }else if(*read_size==offset){ // in case that we want to read exactly the offset as is the file size, result is ok but we read 0 bytes, this happens with sqlu lib
                *read_size = 0U;
                result = true;
            }else{
                LOG_PRINT(LOG_LVL_ERROR, "Size of file %d B is lesser than offset %d B !",
                                *read_size, offset);
                result = false;
            }

            if(max_len>0U && *read_size > max_len){ // if we are restricting read length
                *read_size = max_len;
            }
            if(result) {
                *buffer = (uint8_t *) pvPortMalloc((*read_size) + 1U);// +1 for null termination
                uint32_t bytes_read = lfs_file_read(lfs, file, *buffer, *read_size);
                (*buffer)[bytes_read] = 0U;
                LOG_PRINT(LOG_LVL_DEBUG, "File '%s' of size %dB was loaded", filepath, bytes_read);
            }
        }
        return result;
    }

    size_t file_size(const char *filepath) {
        size_t result = 0U;

        lfs_file_t file = {nullptr};
        lfs_t *lfs = nullptr;
        if (!file_open(filepath, &file, lfs, LFS_O_RDWR))
        {
            result = 0U;
        }else{
            result = static_cast<size_t>(lfs_file_size(lfs, &file));
        }
        if(result > 0U) {
            if (!file_close(&file, lfs))
            {
                result=false;
            }
        }
        return result;
    }

    bool file_exists(const char *filepath) {
        bool result = false;

        lfs_file_t file = {nullptr};
        lfs_t *lfs = nullptr;

        if (!file_open(filepath, &file, lfs, LFS_O_RDWR))
        {
            result = false;
        }else{
            if (!file_close(&file, lfs)){
                result=false;
            }else{
                result = true;
            }
        }
        return result;
    }

    bool file_remove(const char *filepath) {
        bool result = false;
        char *sub_filepath = nullptr;
        mount_point_t * mp = get_mount_point(filepath, &sub_filepath);
        if(mp == nullptr){
            //mount device in path is not mounted
            result = false;
        }else {
            if (lfs_remove(mp->lfs, sub_filepath) == LFS_ERR_OK) {
                LOG_PRINT(LOG_LVL_INFO, "File/folder %s was removed", filepath);
                result = true;
            } else {
                //LOG_PRINT(LOG_LVL_ERROR, "Unable to remove the file/folder %s", filepath);
                result = false;
            }
            vPortFree(sub_filepath);
        }
        return result;
    }


    bool list_directory(const char *path, char *out_buffer, uint32_t buff_size, bool print_nonprintable) {

        bool result = true;

        uint32_t caret = 0U;
        uint32_t line_caret = 0U;
        size_t path_len = strlen(path);
        if(path_len==0U){ // print just mounted devices - this is root directory
            (void)snprintf(&out_buffer[caret], buff_size - caret, ".\r\n");

            caret = strlen(out_buffer);
            for (auto & mount_point : mount_points) {
                if(mount_point !=nullptr) {

                    lfs_fsinfo info = {0U};
                    uint32_t total_size = 0U;
                    uint32_t current_occupy = 0U;
                    if (lfs_fs_stat(mount_point->lfs, &info)>=0)
                    {
                        total_size = info.block_count*info.block_size;
                        int32_t size = lfs_fs_size(mount_point->lfs);
                        if (size>=0)
                        {
                            current_occupy = static_cast<uint32_t>(size)*info.block_size;
                        }
                    }


                   (void)snprintf(&out_buffer[caret], buff_size - caret, "%s \t%d/%d kB \r\n",
                                 mount_point->device_name, current_occupy/1024U, total_size/1024U);
                    caret = strlen(out_buffer);
                }
            }
        }else {
            char *sub_filepath = nullptr;
            char *sub_filepath2 = nullptr;
            mount_point_t *mp = get_mount_point(path, &sub_filepath);
            if (mp == nullptr) {
                //mount device in path is not mounted
                result = false;
            } else {
                char *asterisk_pos = strchr(sub_filepath, '*');
                // if there is asterisk in subpath, we take base to read directory, then the rest is used to filter out items
                if (sub_filepath!=nullptr && asterisk_pos!=nullptr && strlen(sub_filepath) > 0U) {
                    size_t pos = static_cast<size_t>(asterisk_pos - sub_filepath);
                    if (pos >0U) {
                        // remove all chars up to / in sub_filepath
                        char* slash_pos = strchr(sub_filepath, '/');
                        size_t remainder_size = 0U;
                        if (slash_pos==nullptr) {
                            remainder_size=0U;
                        }else {
                            remainder_size=slash_pos - sub_filepath;
                        }
                        sub_filepath2 = static_cast<char*>(pvPortMalloc(remainder_size + 1U));
                        strncpy(sub_filepath2, sub_filepath, remainder_size);
                        sub_filepath2[remainder_size] = '\0';
                    }
                }
                lfs_dir_t dir;
                int err = lfs_dir_open(mp->lfs, &dir, sub_filepath2==nullptr?sub_filepath:sub_filepath2);
                if (err < 0) {
                    result = false;
                } else {
                    struct lfs_info info{};
                    while (true) {
                        int res = lfs_dir_read(mp->lfs, &dir, &info);
                        if (res <= 0) {
                            if (res < 0) {
                                result = false;
                            }
                            break;
                        } else {
                            line_caret = caret;
                            if (print_nonprintable)// go through string and replace non-printable chars with ??
                            { // this is not default behaviour since it can be time consuming
                                for (size_t i=0U;i<strlen(info.name) && i<256U;i++)
                                {
                                    if (!std::isalnum(info.name[i]) && info.name[i]!= U'.' && info.name[i]!= U'_'
                                        && info.name[i]!= U'.' && info.name[i]!= U'-')
                                    {
                                        info.name[i] = '?';
                                    }
                                }
                            }
                            bool fits_in_filter = true;
                            if (asterisk_pos!=nullptr){ // if there is asterisk in subpath, we check for filtering out some items
                                uint16_t shift = strlen(sub_filepath2)==0U?0U:(strlen(sub_filepath2)+1U);
                                if (shift>=strlen(sub_filepath)) {
                                    shift = 0U;
                                }
                                int compare_size = asterisk_pos-sub_filepath-shift;
                                if (compare_size <0) {
                                    compare_size = 0;
                                }
                                //compare if the subpath is the same as file/dir name to the point where is asterisk
                                if (strncmp(&sub_filepath[shift], info.name, static_cast<size_t>(compare_size))!=0) {
                                    fits_in_filter = false; // filter out current item
                                }
                            }
                            if (fits_in_filter) {
                                switch (info.type) {
                                    case LFS_TYPE_REG:
                                        (void)snprintf(&out_buffer[caret], buff_size - caret, "%s\t", info.name);
                                        break;
                                    case LFS_TYPE_DIR:
                                        (void) snprintf(&out_buffer[caret], buff_size - caret, "%s/\t", info.name);
                                        break;
                                    default:
                                        (void)snprintf(&out_buffer[caret], buff_size - caret, "(?)%s\t", info.name);
                                        break;
                                }
                                caret = strlen(out_buffer);
                                line_caret = caret - line_caret;
                                while (line_caret <= 8U * 3U) {// compensate name size with tab
                                    (void)snprintf(&out_buffer[caret], buff_size - caret, "\t");
                                    line_caret += 8U;
                                    caret = strlen(out_buffer);
                                }

                                static const char *prefixes[] = {"", "K", "M", "G"};
                                for (int i = sizeof(prefixes) / sizeof(prefixes[0]) - 1; i >= 0; i--) {
                                    if (info.size >= (1 << 10 * i) - 1) {
                                        (void)snprintf(&out_buffer[caret], buff_size - caret, "%*u%sB\r\n", 4 - (i != 0),
                                                     info.size >> 10 * i,
                                                     prefixes[i]);
                                        break;
                                    }
                                }
                                caret = strlen(out_buffer);
                            }
                        }
                    }
                }

                err = lfs_dir_close(mp->lfs, &dir);
                if (err < 0) {
                    result = false;
                }
                vPortFree(sub_filepath);
                vPortFree(sub_filepath2);
            }
        }
        if (caret == 0U){ out_buffer[0] = '\0';} // terminate if no results were printed
        return result;
    }

    // will return array of strings - paths to files that comply with the path using asterisk
    // if it does not contain * -> it will just return the given path
    // supports follwing patterns:
    // /path/to/file/myfile*  -> gives all files, that filepath starts with string before *
    // user have to deallocate what is returned (array of strings)
    char **process_asterisk_in_path(const char *path, uint16_t &result_cnt) {
        char ** paths = static_cast<char**>(pvPortMalloc(sizeof(char*))); // for first item

        size_t path_len = strlen(path); // e.g. path is "/FRAM0/folder/myfile*"
        if(path_len>0U) {
            if (strchr(path, '*')!=nullptr) {
                char *sub_filepath = nullptr; // e.g. path is "/folder/myfile*"
                char *sub_filepath2 = nullptr; // e.g. path is "folder"
                char *abs_path_start = static_cast<char*>(pvPortMalloc(path_len + 1U)); // e.g. path is "/FRAM0/folder"
                strcpy(abs_path_start, path);

                mount_point_t *mp = get_mount_point(path, &sub_filepath);
                if (mp != nullptr) {
                    char *asterisk_pos = strchr(sub_filepath, '*');
                    if (asterisk_pos != nullptr) {
                        // if there is asterisk in subpath, we take base to read directory, then the rest is used to filter out items
                        if (sub_filepath!=nullptr && asterisk_pos!=nullptr && strlen(sub_filepath) > 0U) {
                            size_t pos = static_cast<size_t>(asterisk_pos - sub_filepath);
                            if (pos >0U) {
                                // remove all chars up to / in sub_filepath
                                char* slash_pos = strchr(sub_filepath, '/');
                                size_t remainder_size = 0U;
                                if (slash_pos==nullptr) {
                                    remainder_size=0U;
                                }else {
                                    remainder_size=slash_pos - sub_filepath;
                                }
                                sub_filepath2 = static_cast<char*>(pvPortMalloc(remainder_size + 1U));
                                strncpy(sub_filepath2, sub_filepath, remainder_size);
                                sub_filepath2[remainder_size] = '\0';

                                (void)strlen(sub_filepath);
                                (void)strlen(sub_filepath2);
                                uint16_t cut_place = path_len - strlen(sub_filepath) +
                                    (strlen(sub_filepath2)==0?0:(strlen(sub_filepath2)+1U)) -1U;
                                if (cut_place<path_len) {
                                    abs_path_start[cut_place] = '\0';
                                }
                            }
                        }
                    }
                    lfs_dir_t dir;
                    int err = lfs_dir_open(mp->lfs, &dir, sub_filepath2==nullptr?sub_filepath:sub_filepath2);
                    if (err >= 0) {
                        lfs_info info{};
                        while (true) {
                            int res = lfs_dir_read(mp->lfs, &dir, &info);
                            if (res <= 0) {
                                if (res < 0) {
                                    LOG_PRINT(LOG_LVL_ERROR, "Failed to read directory '%s'! Return code:%d", path, res);
                                }
                                break;
                            } else {
                                bool fits_in_filter = true;
                                if (asterisk_pos!=nullptr){ // if there is asterisk in subpath, we check for filtering out some items
                                    uint16_t shift = strlen(sub_filepath2)==0U?0U:(strlen(sub_filepath2)+1U);
                                    if (shift>=strlen(sub_filepath)) {
                                        shift = 0U;
                                    }
                                    int compare_size = asterisk_pos-sub_filepath-shift;
                                    if (compare_size <0) {
                                        compare_size = 0;
                                    }
                                    //compare if the subpath is the same as file/dir name to the point where is asterisk
                                    if (strncmp(&sub_filepath[shift], info.name, static_cast<size_t>(compare_size))!=0) {
                                        fits_in_filter = false; // filter out current item
                                    }
                                }
                                if (fits_in_filter) {
                                    //enlarge array of strings by 1
                                    if (result_cnt!=0U) {// first already created
                                        paths = static_cast<char**>(pvPortRealloc(paths, sizeof(char*)*(result_cnt+1U)));
                                    }
                                    size_t first_part_len = strlen(abs_path_start)+ (sub_filepath2==nullptr?strlen(sub_filepath):strlen(sub_filepath2)) + 1U;

                                    uint16_t str_len =  strlen(info.name) + first_part_len+2U;
                                    paths[result_cnt] = static_cast<char*>(pvPortMalloc(str_len));

                                    snprintf(paths[result_cnt], str_len, "%s/%s/%s",abs_path_start,
                                        sub_filepath2==nullptr?sub_filepath:sub_filepath2, info.name);
                                    paths[result_cnt][str_len] = '\0';
                                    result_cnt++;
                                }
                            }
                        }
                    } else {
                        LOG_PRINT(LOG_LVL_ERROR, "Failed to open directory '%s'! Return code:%d", path, err);
                    }

                    err = lfs_dir_close(mp->lfs, &dir);
                    if (err < 0) {
                        LOG_PRINT(LOG_LVL_ERROR, "Failed to close directory '%s'! Return code:%d", path, err);
                    }
                    vPortFree(sub_filepath);
                    vPortFree(sub_filepath2);
                    vPortFree(abs_path_start);
                }
            }
            if(result_cnt == 0) { // if there was no asterisk in path, return the path itself, for convinience
                paths[result_cnt++] = static_cast<char*>(pvPortMalloc(strlen(path)+1U));
                strcpy(paths[result_cnt-1U], path);
            }
        }
        return paths;
    }

    bool change_pwd(const char *path, char *pwd, const unsigned int max_pwd) {
        bool result = true;
        auto temp_pwd = reinterpret_cast<char *>(pvPortMalloc(max_pwd*sizeof(char)));
        temp_pwd[0] = '\0';
        /////////////// make local copy, otherwise the string would be affected (replacing spaces for null chars)
        auto parse_path = reinterpret_cast<char *>(pvPortMalloc(max_pwd*sizeof(char)));
        if(strlen(path)>0U && path[0]=='/'){ // if path starts with / then it is absolute path
            (void)snprintf(parse_path, max_pwd, "%s", path);
        }else {
            (void)snprintf(parse_path, max_pwd, "%s/%s", pwd, path); // join pwd and path
        }
        char *pch = strtok(parse_path, "/");
        uint32_t insert_caret = 0U;
        while (pch != nullptr) {
            if(strcmp(pch, ".")!=0) { // we need to ignore dot (current directory)
                (void)snprintf(&temp_pwd[insert_caret], max_pwd, "/%s", pch);
                insert_caret = strlen(temp_pwd);
            }
            pch = strtok(nullptr, "/");
        }

        (void)strcpy(parse_path, temp_pwd);
        // solve double dot (..) - go to upper folder if possible
        uint32_t last_caret = 0U;
        while(strstr(temp_pwd, "..")!=nullptr){
            char *pch2 = strtok(parse_path, "/");
            insert_caret = 0U;
            while (pch2 != nullptr) {
                if(strcmp(pch2, "..")!=0) { // no double dot
                    (void)snprintf(&temp_pwd[insert_caret], max_pwd, "/%s", pch2);
                    last_caret = insert_caret;
                    insert_caret = strlen(temp_pwd);
                }else{ // we got double dot, erase previous part
                    temp_pwd[last_caret]='\0';
                    insert_caret = last_caret;
                }
                pch2 = strtok(nullptr, "/");
            }
        }
        if(strlen(temp_pwd) == 0U) { //we are at root directory
            (void)strcpy(pwd, "");
        } else {
            char *sub_filepath = nullptr;
            mount_point_t *mp = get_mount_point(temp_pwd, &sub_filepath);
            if (mp == nullptr) {
                //mount device in path is not mounted
                result = false;
            } else {
                lfs_dir_t dir;
                int err = lfs_dir_open(mp->lfs, &dir, sub_filepath);
                if (err < 0) {
                    result = false;
                } else {
                    (void)strcpy(pwd, temp_pwd);
                    err = lfs_dir_close(mp->lfs, &dir);
                    if (err > 0) {
                        result = false;
                    }
                }
                vPortFree(sub_filepath);
            }
            vPortFree(temp_pwd);
            vPortFree(parse_path);
        }
        return result;
    }

    bool create_directory(const char *path) {
        bool result = true;
        char *sub_filepath = nullptr;
        mount_point_t * cfg = get_mount_point(path, &sub_filepath);
        if(cfg == nullptr){
            //mount device in path is not mounted
            result = false;
        }else {
            int err = lfs_mkdir(cfg->lfs, sub_filepath);
            if (err<0) {
                result = false;
            } else {
                result = true;
            }
            vPortFree(sub_filepath);
        }
        return result;
    }

    bool copy_file(const char* src, const char *dst, void (*print_cb)(const char *format, ...), uint32_t* file_size_p) {
        uint8_t *buffer = nullptr;
        uint32_t file_size = 0U;
        bool result = false;


        if (file_read(src, &buffer, &file_size)) {
            if (file_write(dst, buffer, file_size)) {
                result = true;
            }else{
                print_cb("Unable to write destination file!");
            }
        }else{
            print_cb("Unable to read source file!");
        }
        if (buffer != nullptr){
            vPortFree(buffer); // release allocated buffer from file_read()
        }

        if(file_size_p!= nullptr) {
            *file_size_p = file_size;
        }
        return result;
    }

    void nop_delay() {
        __asm volatile (
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            "nop\n\t"
            );

    }

    //this function can be used only when not called from freertos task - it uses system delay
    void delay(uint32_t microseconds) {
        for (uint32_t i = 0U;i<microseconds;i++) {
            nop_delay();
        }
    }

    char* get_filename_from_path(const char* path){
        char *result = nullptr;
        if(path != nullptr){
            int len = static_cast<int>(strlen(path));
            if(len > 2) {
                for (int i = len - 1; i >= 0; i--) {
                    if (path[i] == U'/') {
                        int new_len = len-i;
                        result = reinterpret_cast<char*>(pvPortMalloc(new_len));
                        (void)strcpy(result, &path[i+1]);
                        break;
                    }
                }
            }
        }
        return result;
    }
}