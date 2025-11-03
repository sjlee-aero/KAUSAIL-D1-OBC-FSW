//
// Created by zz on 20.1.25.
//

#include <stddef.h>
#include "logging.h"

static LOG_LVL fErrLvl = LOG_LVL_ERROR;
static bool fLogToFile = false;
static bool fLFS_logging = false;
static void(*plog_method)(const char* msg) = NULL;

void LOG_TO_FILE_PRINT(const char* fmt, ...){

}
void LOG_TO_FILE_MESSAGE(const char* msg){
    plog_method(msg);
}

bool get_logging_to_file(void){
    return fLogToFile;
}
void set_logging_to_file(bool enable){
    fLogToFile = enable;
}
void set_logging_to_file_method(void(*log_method)(const char* msg)){
    plog_method = log_method;
}

void LOG_LevelSet(LOG_LVL level){
    fErrLvl = level;
}
LOG_LVL LOG_LevelGet(void){
    return fErrLvl;
}

bool get_lfs_logging(void){
    return fLFS_logging;
}
void set_lfs_logging(bool enable){
    fLFS_logging = enable;
}
