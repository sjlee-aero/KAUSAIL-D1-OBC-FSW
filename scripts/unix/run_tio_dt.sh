#!/bin/bash
source ./find_usb_port.sh
usb_port=$(find_usb_port "0d28" "0204") # get port by vid and pid

tio $usb_port -b 115200 -e
