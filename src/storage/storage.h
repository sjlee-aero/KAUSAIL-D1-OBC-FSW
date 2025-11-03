#ifndef STORAGE_H
#define STORAGE_H

#include <lfs.h>
#include "stdbool.h"

namespace storage {

    #define FLASH_DEVICE_NAME "FLASH"
    #define FRAM_DEVICE_NAME "FRAM"

    #define DEVICE_NAME_MAX_LEN 30U
    #define MAX_MOUNT_POINTS 7 // 3xFRAM 4x FLASH

    typedef struct {
        lfs_config *cfg;
        lfs_t *lfs;
        char device_name[DEVICE_NAME_MAX_LEN];
    } mount_point_t;


    bool file_read(const char *filepath, uint8_t **buffer, uint32_t *file_size, uint32_t offset=0U,
                   uint32_t max_len=0U);
    bool file_read(const char *filepath, lfs_file_t *file, lfs_t* lfs, uint8_t **buffer, uint32_t *read_size, uint32_t offset,
                       uint32_t max_len);
    bool file_write(const char *filepath, const uint8_t buffer[], uint32_t buffer_size, uint32_t offset=0U, int flags = -1);
    bool file_write(const char *filepath, lfs_file_t *file, lfs_t* lfs, const uint8_t *buffer, uint32_t buffer_size, uint32_t offset);
    bool file_remove(const char *filepath);

    bool list_directory(const char *path, char *out_buffer, uint32_t buff_size, bool print_unprintable);

    bool change_pwd(const char *path, char *pwd, unsigned int max_pwd);

    bool create_directory(const char *path);

    bool copy_file(const char* src, const char *dst, void (*print_cb)(const char *format, ...), uint32_t* file_size_p);

    bool mount_device(const char *mount_device_name, bool without_lfs_mount=false);
    bool unmount_device(const char *mount_device_name);
    bool format_device(const char *mount_device_name, bool do_clear_mem=false);

    mount_point_t* get_mount_point(const char *path, char **path_without_mount_device = nullptr);
    char* get_filename_from_path(const char* path);
    char **process_asterisk_in_path(const char *path, uint16_t &result_cnt);
    size_t file_size(const char *filepath);

    bool file_exists(const char *filepath);

    bool file_open(const char *filepath, lfs_file_t *file, lfs_t*(&lfs) , int flags);
    bool file_close(lfs_file_t *file, lfs_t* lfs);
    bool file_flush(lfs_file_t *file, lfs_t* lfs);

    bool compress_file(const char* path_src,const char* dest,int num_of_loops, void (*log)(const char *format, ...));
    bool decompress_file(const char* path_src,const char* dest,void (*log)(const char *format, ...));
}
#endif