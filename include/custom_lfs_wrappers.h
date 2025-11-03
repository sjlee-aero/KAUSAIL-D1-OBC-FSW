//
// Created by zz on 10.4.24.
//

#ifndef FW_DT_CUSTOM_LFS_ASSERT_H
#define FW_DT_CUSTOM_LFS_ASSERT_H

#include "definitions.h"                // SYS function prototypes

#define BASENAME(_file) ((strrchr(_file, '/') ? : (strrchr(_file, '\\') ? : _file)) + 1)

#define LFS_ASSERT(exp) {\
		if (!(exp)) {\
			const char *assertion = #exp;\
			const char *file = BASENAME(__FILENAME__);\
			int line = __LINE__;\
			LOG_PRINT(LOG_LVL_ERROR, "Assertion \'%s\' failed in %s:%d \r\n",\
			       assertion, file, line);        \
				while(1);             \
		}\
}

#define CUSTOM_LFS_TRACE_(fmt, ...) \
	LOG_PRINT(get_lfs_logging()?LOG_LVL_INFO:999, "%s:%d:trace: " fmt "%s\n", __FILENAME__, __LINE__, __VA_ARGS__)

#define CUSTOM_LFS_TRACE(...) CUSTOM_LFS_TRACE_(__VA_ARGS__, "")

#endif //FW_DT_CUSTOM_LFS_ASSERT_H
