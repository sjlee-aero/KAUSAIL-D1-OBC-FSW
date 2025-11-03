#!/bin/bash

# Function to find USB device port by VID:PID
find_usb_port() {
    local VID=$1
    local PID=$2

    # Convert VID and PID to lowercase for case-insensitive comparison
    VID=$(echo "$VID" | tr '[:upper:]' '[:lower:]')
    PID=$(echo "$PID" | tr '[:upper:]' '[:lower:]')

    # Check if VID and PID are provided
    if [ -z "$VID" ] || [ -z "$PID" ]; then
        echo "Usage: $0 <VID> <PID>"
        return 1
    fi

    # Search through USB devices
    for sysdevpath in $(find /sys/bus/usb/devices/usb*/ -name dev); do
        syspath="${sysdevpath%/dev}"
        devname="$(udevadm info -q name -p $syspath)"
        [[ "$devname" == "bus/"* ]] && continue
        eval "$(udevadm info -q property --export -p $syspath)"
        [[ -z "$ID_SERIAL" ]] && continue
        
        # Compare VID and PID, ignoring case
        if [[ "${ID_VENDOR_ID,,}" == "$VID" && "${ID_MODEL_ID,,}" == "$PID" ]]; then
            if [[ ! -z "$devname" ]]; then
                echo "/dev/$devname"
                return 0
            fi
        fi
    done

    echo "No device found with VID:$VID and PID:$PID"
    return 1
}

# Example usage:
# find_usb_port "0403" "6001"
# Call the function with VID and PID from command line arguments
#find_usb_port "$1" "$2"
