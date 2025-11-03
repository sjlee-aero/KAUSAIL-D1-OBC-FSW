//
// Created by zz on 8.1.25.
//

#include "paths.h"
#include <string>

namespace paths {
// this will join current pwd and given path
// user has to free returned char pointer
// if given path starts with '/' it is already absolute path
    char *get_absolute_path(const char *path, const char *pwd) {
        char *aux_filepath = nullptr;
        size_t aux_len = strlen(pwd) + strlen(path) + 2U;
        if (strlen(path) > 0U) {
            aux_filepath = reinterpret_cast<char *>(pvPortMalloc(aux_len));

            if (path[0] == U'/') { // it is already absolute, take just path, don't add pwd
                (void)snprintf(aux_filepath, aux_len, "%s", path);
            } else {
                (void)snprintf(aux_filepath, aux_len, "%s/%s", pwd, path);
            }
        }
        return aux_filepath;
    }

// from /FRAM0/test/myfile.lua gets /FRAM0/test
    char *get_dir_from_path(const char *path) {
        char *ret_filepath = nullptr;
        size_t path_len = strlen(path);
        if (path_len > 0U) {
            if (path[path_len - 1U] == U'/') { // if it ends with / then return original path
                ret_filepath = reinterpret_cast<char *>(pvPortMalloc(path_len + 1U));
                strncpy(ret_filepath, path, path_len + 1U);
            } else {
                std::string str = path;
                char delimiter = '/';

                // Find the position of the last delimiter
                size_t lastDelimiterPos = str.rfind(delimiter);

                if (lastDelimiterPos != std::string::npos) {
                    ret_filepath = reinterpret_cast<char *>(pvPortMalloc(lastDelimiterPos + 1U)); // + null terminator
                    strncpy(ret_filepath, path, lastDelimiterPos);
                } else {
                    ret_filepath = reinterpret_cast<char *>(pvPortMalloc(path_len + 1U));
                    strncpy(ret_filepath, path, path_len + 1U);
                }
            }
        }
        return ret_filepath;
    }
}