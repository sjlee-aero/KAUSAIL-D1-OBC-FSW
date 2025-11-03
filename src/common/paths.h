//
// Created by zz on 8.1.25.
//

#ifndef FW_DT_PATHS_H
#define FW_DT_PATHS_H

namespace paths {

    char *get_absolute_path(const char *path, const char *pwd);
    char *get_dir_from_path(const char *path);
}
#endif //FW_DT_PATHS_H
