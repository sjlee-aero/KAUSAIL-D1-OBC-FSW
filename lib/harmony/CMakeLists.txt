cmake_minimum_required(VERSION 3.10)

project(harmony)

file(GLOB_RECURSE HARMONY_SOURCES "../../src/common/exception_handlers.c"
  "config/default/*.c" "third_party/rtos/FreeRTOS/Source/*.c" "third_party/rtos/FreeRTOS/Source/portable/GCC/SAM/CM7/*.c" "third_party/rtos/FreeRTOS/Source/portable/MemMang/*.c"
        "main.c" "app.c"
)

add_library(harmony ${HARMONY_SOURCES})

message(PROJECT_SOURCE_DIR="${PROJECT_SOURCE_DIR}")

target_include_directories(harmony
  PUBLIC "${PROJECT_SOURCE_DIR}" # current dir
  PUBLIC "${PROJECT_SOURCE_DIR}/third_party/rtos/FreeRTOS/Source/include"
  PUBLIC "${PROJECT_SOURCE_DIR}/third_party/rtos/FreeRTOS/Source/portable/GCC/SAM/CM7"
  PUBLIC "${PROJECT_SOURCE_DIR}/packs/ATSAMV71Q21B_DFP"
  PUBLIC "${PROJECT_SOURCE_DIR}/packs/ATSAMV71Q21B_DFP/component"
  PUBLIC "${PROJECT_SOURCE_DIR}/config/default"
  PRIVATE "${PROJECT_SOURCE_DIR}/config/default/driver"
  PUBLIC "${PROJECT_SOURCE_DIR}/packs/CMSIS/CMSIS/Core/Include"
)

#target_link_libraries(libfat libasf4)

