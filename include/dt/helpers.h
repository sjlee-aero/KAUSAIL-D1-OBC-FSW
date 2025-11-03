/**
 * Helper macros
 */

#ifndef _DT_HELPERS_H
#define _DT_HELPERS_H

// this is also defined in HAL utils
#ifndef ARRAY_SIZE
#define ARRAY_SIZE(x)           (sizeof(x) / sizeof((x)[0]))
#endif

// The two levels allow the parameter to be a macro itself
#define xstringify(x...)        #x
#define stringify(x...)         xstringify(x)

#ifndef MAX
#define MAX(x, y) (((x) > (y)) ? (x) : (y))
#endif

#ifndef MIN
#define MIN(x, y) (((x) < (y)) ? (x) : (y))
#endif

#define WARN_UNUSED __attribute__((warn_unused_result))

#endif //_DT_HELPERS_H
