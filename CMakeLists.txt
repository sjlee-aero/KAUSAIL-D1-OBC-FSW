cmake_minimum_required(VERSION 3.10)

add_compile_options(-fdiagnostics-color=always) # to colorify build output

set(CMAKE_C_COMPILER "arm-none-eabi-gcc")
set(CMAKE_CXX_COMPILER "arm-none-eabi-g++")
set(CMAKE_SIZE "arm-none-eabi-size")
set(CMAKE_OBJCOPY "arm-none-eabi-objcopy")

set(CMAKE_C_FLAGS "--specs=nano.specs --specs=nosys.specs -mthumb -Os -ffunction-sections -mlong-calls -g0 -Wall -std=gnu99 -D__SAMV71Q21B__ -mcpu=cortex-m7 -mfloat-abi=softfp -mfpu=fpv4-sp-d16")
set(CMAKE_CXX_FLAGS "--specs=nano.specs --specs=nosys.specs -mthumb -Os -ffunction-sections -mlong-calls -g0 -Wall -std=gnu++17 -D__SAMV71Q21B__ -mcpu=cortex-m7 -mfloat-abi=softfp -mfpu=fpv4-sp-d16")
set(CMAKE_EXE_LINKER_FLAGS "-Xlinker --gc-sections -u _printf_float")

# this is just to have short __FILENAME__ file paths, not the absolute ones
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -D__FILENAME__='\"$(subst ${CMAKE_SOURCE_DIR}/,,$(abspath $<))\"'")

# The classic compiler test doesn't work, because we are cross-compiling.
# Try to build a static library at least.
set(CMAKE_TRY_COMPILE_TARGET_TYPE "STATIC_LIBRARY")

# String options
set(BUILD_TYPE app-standalone CACHE STRING "Build type (app, app-standalone)")

project(fw_dt)

set(EXECUTABLE_STANDALONE ${PROJECT_NAME}-standalone.elf)
set(EXECUTABLE_APP ${PROJECT_NAME}-app.elf)

set(BINARY_STANDALONE ${PROJECT_NAME}-standalone.bin)
set(BINARY_APP ${PROJECT_NAME}-app.bin)

option(BUILD_TESTS "Build with tests" ON)

set(CMAKE_BUILD_TYPE Debug)

option(DEBUG_GDB "Enable debug via GDB server" OFF)
if(DEBUG_GDB)
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O0 -ggdb")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O0 -ggdb")
endif()

# Get the version information
execute_process(
        COMMAND git describe --tags --dirty
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_VARIABLE GIT_VERSION_STRING
        OUTPUT_STRIP_TRAILING_WHITESPACE
)

# Fallback if not in Git repo or cannot get describe
if("${GIT_VERSION_STRING}" STREQUAL "")
    set(GIT_VERSION_STRING "unknown")
endif()

# MCU platform config
set(CORE_SAMV71 ON)

# CSP node address
option(CSP_NODE_ADDR "CSP node address" OFF)
if(CSP_NODE_ADDR)
    set(CSP_NODE_ADDR ${CSP_NODE_ADDR})
else()
    set(CSP_NODE_ADDR 1)
    message(WARNING "CSP_NODE_ADDR was not specified, using hard default (${CSP_NODE_ADDR})")
endif()

# CSP default hostname
option(CSP_HOSTNAME_DEFAULT "CSP default hostname" OFF)
if(CSP_HOSTNAME_DEFAULT)
    set(CSP_HOSTNAME_DEFAULT ${CSP_HOSTNAME_DEFAULT})
else()
    set(CSP_HOSTNAME_DEFAULT "DT")
    message(WARNING "CSP_HOSTNAME_DEFAULT was not specified, using hard default (${CSP_HOSTNAME_DEFAULT})")
endif()

#HACK: global defines
add_definitions(
    -DOBC_FIRMWARE=1
)

# CSP config
set(CSP_FREERTOS ON)
set(CSP_USE_IFC_KISS OFF)
set(CSP_USE_IFC_KISS_FREERTOS ON)
set(CSP_USE_IFC_CAN ON)
set(CSP_CAN_SOCKETCAN OFF)
set(CSP_CAN_FREERTOS ON)
set(CSP_I2C_FREERTOS ON)
set(CSP_USE_DEDUP OFF)
set(DEEPTHOUGHT_PLATFORM ON)

set(CSP_LOG_LEVEL_DEBUG ON)


# Our CSP debug options
option(CSP_DEBUG_APP "Enable CSP debug in application" OFF)

# Payloads lib config
set(PLD_HAVE_EXPORT OFF)

# build LittleFS
set(BUILD_LITTLEFS ON)

add_subdirectory("lib")

# ~~~ Parse build type ~~~
set(APP_STANDALONE OFF)

if(BUILD_TYPE STREQUAL "app-standalone")
    set(APP_STANDALONE ON)
    set(EXECUTABLE_APP ${EXECUTABLE_STANDALONE})
    set(BINARY_APP ${BINARY_STANDALONE})
elseif(BUILD_TYPE STREQUAL "app")
    set(APP_STANDALONE OFF)
else()
    message(FATAL_ERROR "BUILD_TYPE must be either 'app' or 'app-standalone', was \"${BUILD_TYPE}\"")
endif()

# print basic information
message("--------------------")
message("-- GITREV: ${GIT_VERSION_STRING}")
message("-- CSP_NODE_ADDR: ${CSP_NODE_ADDR}")
message("-- CSP_HOSTNAME_DEFAULT: ${CSP_HOSTNAME_DEFAULT}")
message("-- CSP routing table file: ${CSP_RTABLE_FILE}")
message("--------------------\n")


# Libraries linked to all targets
set(COMMON_LIBS
    csp
    harmony
)

# Defines for all targets
set(COMMON_INCLUDES
    "include"
    "src/common"
    "${PROJECT_BINARY_DIR}/include"
    "src/storage/"
    "src/storage/device_drivers/"
    "lib/argtable3/"
    "src/sm_cli/"
    "src/sm_cli/commands/"
    "lib/tinycbor/src"
    "src/conf_mgmt/"
    "src/protocubite/"
    "lib/protocubite_common/inc/"
    "src/mmc5983/"
    "src/onboard_sensors/"
    "lib/lz4/lib/"
    "src/bl_ifc/"
)

IF (BUILD_LITTLEFS)
    list(APPEND COMMON_INCLUDES "lib/littlefs")
endif()

IF (BUILD_TESTS)
    list(APPEND COMMON_INCLUDES "src/tests")
endif()

# Defines for all targets
set(COMMON_DEFINES
    DT_GIT_REV="${GIT_VERSION_STRING}"
    CSP_NODE_ADDR=${CSP_NODE_ADDR}
    CSP_HOSTNAME_DEFAULT="${CSP_HOSTNAME_DEFAULT}"
)

# ~~~ Targets ~~~
set(APP_SOURCES
    "src/startup_gcc.c"
    "src/common/get_uid.cpp"
    "src/common/crc32.c"
    "src/main.cpp"
    "src/freertos_hooks.c"
    "src/task_common.cpp"
    "src/task_init.cpp"
    "src/csp/csp_callbacks.c"
    "src/csp/csp_router.cpp"
    "src/csp/csp_server.cpp"
    "src/csp/csp_rpl.c"
    "src/csp/csp_buf_safe.c"
    "src/csp/csp_clock.c"
    "src/csp/csp_can.cpp"
    "src/csp/csp_kiss.cpp"
    "src/csp/csp_i2c.cpp"
    "src/storage/storage.cpp"
    "src/storage/device_drivers/FRAM_CY15B104.cpp"
    "src/storage/device_drivers/FLASH_S25FL256.cpp"
    "lib/argtable3/argtable3.c"
    "src/sm_cli/task_sm_cli.cpp"
    "src/common/task_mgmt.cpp"
    "src/common/paths.cpp"
    "src/onboard_sensors/onboard_sensors.cpp"
    "src/onboard_sensors/MMC5983/drv_MMC5983.cpp"
    "src/onboard_sensors/ICM42688/drv_ICM42688.cpp"
    "src/bl_ifc/bl_ifc.c"
    "src/bl_ifc/persistent.c"
)
FILE(GLOB CLI_CPP_FILES "src/sm_cli/commands/*.cpp")
list(APPEND APP_SOURCES ${CLI_CPP_FILES})

IF (BUILD_LITTLEFS)
    list(APPEND APP_SOURCES "lib/littlefs/lfs.c" "lib/littlefs/lfs_util.c")
endif()
IF (BUILD_TESTS)
    FILE(GLOB TEST_CPP_FILES "src/tests/*.cpp")
    list(APPEND APP_SOURCES ${TEST_CPP_FILES})
endif()

list(APPEND APP_SOURCES ${COMMON_SOURCES})
add_executable(${EXECUTABLE_APP} ${APP_SOURCES})

target_include_directories(${EXECUTABLE_APP} PRIVATE ${COMMON_INCLUDES} src)

target_link_libraries(${EXECUTABLE_APP}
    ${COMMON_LIBS}
)

# LZ4
target_compile_definitions(${EXECUTABLE_APP} PRIVATE LZ4_HEAPMODE LZ4_USER_MEMORY_FUNCTIONS LZ4_MEMORY_USAGE=10) # 1024 B memory usage for compressions
# protocubite
target_compile_definitions(${EXECUTABLE_APP} PRIVATE PB_MALLOC=pvPortMalloc PB_FREE=vPortFree PB_CALLOC=pvPortCalloc)

if(BUILD_LITTLEFS)
    # provide our RTOS malloc method for littleFS
    # we mustn't use generic malloc like functions,
    target_compile_definitions(${EXECUTABLE_APP} PRIVATE LFS_MALLOC=pvPortMalloc LFS_FREE=vPortFree LFS_THREADSAFE LFS_TRACE=CUSTOM_LFS_TRACE)
endif()

# flash sectors have size of 128kB
if(APP_STANDALONE)
    set(APP_START 0x00400000) # just app
    set(APP_LEN 0x00200000)
else()
    set(APP_START 0x00440000) # 256kB for BL (0x40 000), then app, then BL persist 128kB (0x20 000)
    set(APP_LEN 0x001A0000) # 2MB minus 3x 128kB
endif()

target_link_options(${EXECUTABLE_APP} PRIVATE
        "-Wl,--print-memory-usage,--defsym=__APP_START=${APP_START},--defsym=__APP_LEN=${APP_LEN},-Map=${PROJECT_NAME}.map,-T${PROJECT_SOURCE_DIR}/samv71q21b_flash.ld"
)
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_definitions(${EXECUTABLE_APP} PUBLIC DEBUG
    )
    target_compile_definitions(harmony PUBLIC # to debug also exception handlers like FaultHandler
            __DEBUG)
    if(BUILD_LITTLEFS)
        add_definitions(-include custom_lfs_wrappers.h) # provide our assert function & trace function for littleFS
    endif()
endif()

if(CSP_DEBUG_APP)
    target_compile_definitions(${EXECUTABLE_APP} PUBLIC CSP_DEBUG_APP)
endif()

target_compile_definitions(${EXECUTABLE_APP} PUBLIC ${COMMON_DEFINES})


add_custom_command(TARGET ${EXECUTABLE_APP}
    POST_BUILD
    COMMAND ${CMAKE_SIZE} ${EXECUTABLE_APP}
)

# extract binary via obj-copy
add_custom_command(TARGET ${EXECUTABLE_APP}
    POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} --gap-fill=0xFF -O binary ${EXECUTABLE_APP} ${BINARY_APP}
)