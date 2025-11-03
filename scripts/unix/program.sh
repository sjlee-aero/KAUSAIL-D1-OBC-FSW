#!/bin/bash

# We have many arguments now and debug don't need some parameters. It should be
# switched to getopt(s).

set -u

if [ "${1:-}" = "-h" ]; then
	echo "Usage: $(basename $0) [<fw> [<device> [<programmer> [<mode>]]]]"
	echo
	echo "Default fw is 'full', default device is 'dt', default programmer is 'atmelice' and default mode is 'flash'."
	exit 0
fi

fw=${1:-full}
dev=${2:-dt}
prog=${3:-atmelice}
mode=${4:-flash}

echo "Mode ${mode} of ${fw} for ${dev} via ${prog}."

case "${fw}" in
    bl)
        fw_suffix="-bl"
        ;;
    app)
        fw_suffix="-app"
        ;;
    app-standalone)
        fw_suffix=""
        ;;
    full)
        fw_suffix="-full"
        ;;
    *)
        echo "Unknown fw '${fw}' to flash."
        exit 1
        ;;
esac

binary_path=../../build/fw_${dev}${fw_suffix}.bin
openocd_cfg=../../openocd/atmel_samv71_${prog}.cfg

case "${mode}" in
    flash)
        # The protection is for bootloader
        if [ "${fw}" = "app" ]; then
          openocd -f ${openocd_cfg} \
              -c init \
              -c targets \
              -c 'reset init' \
              -c 'flash protect 0 8 last off' \
              -c 'flash erase_sector 0 8 last' \
              -c 'reset halt' \
              -c "flash write_image $binary_path 0x00420000" \
              -c 'flash protect 0 0 7 on' \
              -c "verify_image $binary_path 0x00420000" \
              -c 'atsamv gpnvm set 1' \
              -c 'reset run' \
              -c shutdown
        else
          openocd -f ${openocd_cfg} \
              -c init \
              -c targets \
              -c 'reset init' \
              -c 'flash protect 0 0 last off' \
              -c 'flash erase_sector 0 0 last' \
              -c 'reset halt' \
              -c "flash write_image $binary_path 0x00400000" \
              -c 'flash protect 0 0 7 on' \
              -c "verify_image $binary_path 0x00400000" \
              -c 'atsamv gpnvm set 1' \
              -c 'reset run' \
              -c shutdown
        fi
        ;;
    verify_app)
        if [ "${fw}" != "app" ]; then
            echo
            echo "Warning, mode 'verify_app' makes sense only with fw 'app'."
            echo
        fi
        openocd -f ${openocd_cfg} \
            -c 'init' \
            -c 'reset halt' \
            -c "verify_image $binary_path 0x00420000" \
            -c shutdown
        ;;
    flash_noerase)
        if [ "${fw}" = "app" ]; then
          openocd -f ${openocd_cfg} \
              -c init \
              -c targets \
              -c 'reset halt' \
              -c "flash write_image erase unlock $binary_path 0x00420000" \
              -c 'reset halt' \
              -c "verify_image $binary_path 0x00420000" \
              -c 'atsamv gpnvm set 1' \
              -c 'reset run' \
              -c shutdown
        else
          openocd -f ${openocd_cfg} \
              -c init \
              -c targets \
              -c 'reset halt' \
              -c "flash write_image erase unlock $binary_path 0x00400000" \
              -c 'reset halt' \
              -c "verify_image $binary_path 0x00400000" \
              -c 'atsamv gpnvm set 1' \
              -c 'reset run' \
              -c shutdown
        fi
        ;;
    flash_debug)
        openocd -f ${openocd_cfg} \
            -c init \
            -c targets \
            -c 'reset init' \
            -c 'flash protect 0 0 last off' \
            -c 'flash erase_sector 0 0 last' \
            -c 'reset halt' \
            -c "flash write_image $binary_path 0x00400000" \
            -c 'flash protect 0 0 7 on' \
            -c "verify_image $binary_path 0x00400000" \
            -c 'atsamv gpnvm set 1' \
            -c 'reset halt'
        ;;
    debug)
        openocd -f ${openocd_cfg} \
            -c init \
            -c targets \
            -c 'reset halt'
        ;;
    *)
        echo "Unknown mode '${mode}'."
        exit 1
        ;;
esac
