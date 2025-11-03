#!/bin/bash
rsync -ari --progress --stats --exclude='/config/default/startup_xc32.c' --exclude='/config/default/initialization.c' --exclude='/config/default/exceptions.c' --exclude='/config/default/libc_syscalls.c' --exclude='/main.c'  --exclude='CMakeLists.txt' \
--exclude='/config/default/system/debug/sys_debug.h' --exclude='/config/default/driver/i2c/src/drv_i2c.c'  --exclude='/config/default/driver/usart/src/drv_usart.c' --exclude='/third_party/rtos/FreeRTOS/Source/portable/MemMang/heap_4.c' --exclude='/third_party/rtos/FreeRTOS/Source/include/FreeRTOS.h' --exclude='/config/default/freertos_hooks.c' --exclude='/third_party/rtos/FreeRTOS/Source/include/portable.h' ./src/. ../lib/harmony/

# now run python script that will make custom overrides
python3 transfer_script.py