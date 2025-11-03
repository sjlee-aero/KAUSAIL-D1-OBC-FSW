//
// Created by zz on 20.1.25.
//

#ifndef LOGGING_H
#define LOGGING_H

// DOM-IGNORE-BEGIN
#ifdef __cplusplus  // Provide C++ Compatibility
    extern "C" {
#endif
        // DOM-IGNORE-END

#include <stdbool.h>

#define LOG_LVL_DEFINED
typedef enum e_LOG_LVL
{
    /* Message that has to be print out always. */
    LOG_LVL_ALWAYS     = 0U,

    /* Errors that have the potential to cause a system crash. */
    LOG_LVL_FATAL     = 1U,

    /* Errors that have the potential to cause incorrect behavior. */
    LOG_LVL_ERROR     = 2U,

    /* Warnings about potentially unexpected behavior or side effects. */
    LOG_LVL_WARNING   = 3U,

    /* Information helpful to understanding potential errors and warnings. */
    LOG_LVL_INFO      = 4U,

    /* Verbose information helpful during debugging and testing. */
    LOG_LVL_DEBUG     = 5U,

    /* Verbose information helpful during debugging and testing - with LFS */
    LOG_LVL_DEBUG2     = 6U

}LOG_LVL;

void LOG_LevelSet(LOG_LVL level);
LOG_LVL LOG_LevelGet();

void LOG_TO_FILE_PRINT(const char* fmt, ...);
void LOG_TO_FILE_MESSAGE(const char* msg);
bool get_logging_to_file(void);
void set_logging_to_file(bool enable);
void set_logging_to_file_method(void(*log_method)(const char* msg));

bool get_lfs_logging(void);
void set_lfs_logging(bool enable);

#ifndef LOG_PRINT_L // without linefeed
#define LOG_PRINT_L(level, format, ...)    do { \
if(level <= LOG_LevelGet()) {\
 SYS_CONSOLE_Print(SYS_DEBUG_ConsoleInstanceGet(), format, ##__VA_ARGS__);\
if(get_logging_to_file()){ \
LOG_TO_FILE_PRINT(format, ##__VA_ARGS__);\
} } } while (false);
#endif

#ifndef LOG_PRINT
#define LOG_PRINT(level, format, ...)\
LOG_PRINT_L(level, format"\r\n", ##__VA_ARGS__)
#endif


#ifndef LOG_MESSAGE_L // without linefeed
#define LOG_MESSAGE_L(level, text)    do { \
if(level <= LOG_LevelGet()) {\
SYS_CONSOLE_Print(SYS_DEBUG_ConsoleInstanceGet(), text);\
if(get_logging_to_file()){ \
LOG_TO_FILE_MESSAGE(text);\
} } } while (false);
#endif

#ifndef LOG_MESSAGE
#define LOG_MESSAGE(level, text)\
LOG_MESSAGE_L(level, text"\r\n")
#endif

        //DOM-IGNORE-BEGIN
#ifdef __cplusplus
    }
#endif
//DOM-IGNORE-END

#endif //LOGGING_H
