#!/bin/sh
"true" '''\'
exec "$(dirname "$(readlink -f "$0")")"/venv/bin/python "$0" "$@"
'''
# shebang above executes special script, that activates python virtual environment (venv) placed in /scripts folder

import argparse
from termcolor import colored
from subprocess import Popen, PIPE, CalledProcessError

arguments = argparse.ArgumentParser()
arguments.add_argument("--fw", help="Firmware binary file (app/app_standalone)", default="app")
arguments.add_argument("--prog", help="Programmer (atmelice/cmsis-dap/stlink/stlink2-1)", default="atmelice")
arguments.add_argument("--mode", help="flash/flash_noerase/flash_debug/debug/verify_app", default="flash")
arguments.add_argument("--reldir", help="Release FW directory (e.g. v0.1.2)", default="v0.1.2")
args = arguments.parse_args()

print(f"Mode \'{args.mode}\' on \'{args.fw}\'")

openocd_cfg = f"../openocd/atmel_samv71_{args.prog}.cfg"

match args.fw:
    case "app":
        binary_path = f"../build/fw_dt-app.bin"
    case "app_standalone":
        binary_path = f"../build_standalone/fw_dt-standalone.bin"
    case _:
        print("Unknown fw type")
        exit()



ocd_command = "openocd -f " + openocd_cfg + " "
ocd_command += "-c init "

match args.mode:
    case "verify_app":  # verify_app is special with few arguments/commands
        if args.fw != "app":
            print("Verify only supported with 'app' binary")
            exit()
        else:
            ocd_command += "-c \"reset halt\" "
            ocd_command += f"-c \"verify_image {binary_path} 0x00420000\" "
            ocd_command += "-c \"reset run\" "
            ocd_command += "-c shutdown "
    case _:
        ocd_command += "-c targets "
        match args.mode:
            case "debug":
                ocd_command += "-c \"reset halt\""
            case "flash":
                if args.fw == "app":
                    protect_range = "0 8"  # protect bootloader
                    target_address = "0x00420000"  # write only app fw
                else:  # bl/full/app_standalone
                    protect_range = "0 0"  # protect nothing
                    target_address = "0x00400000"  # write from beginning

                ocd_command += f"-c \"reset init\" "
                ocd_command += f"-c \"flash protect {protect_range} last off\" "
                ocd_command += f"-c \"flash erase_sector {protect_range} last\" "
                ocd_command += f"-c \"reset halt\" "
                ocd_command += f"-c \"flash write_image {binary_path} {target_address}\" "
                ocd_command += f"-c \"flash protect 0 0 7 on\" "
                ocd_command += f"-c \"verify_image {binary_path} {target_address}\" "
                ocd_command += f"-c \"atsamv gpnvm set 1\" "
                ocd_command += f"-c \"reset run\" "
                ocd_command += f"-c shutdown"

            case "flash_noerase":
                if args.fw == "app":
                    target_address = "0x00420000"  # write after bl
                else:
                    target_address = "0x00400000"  # write from beginning

                ocd_command += f"-c \"reset halt\" "
                ocd_command += f"-c \"flash write_image erase unlock {binary_path} {target_address}\" "
                ocd_command += f"-c \"reset halt\" "
                ocd_command += f"-c \"verify_image {binary_path} {target_address}\" "
                ocd_command += f"-c \"atsamv gpnvm set 1\" "
                ocd_command += f"-c \"reset run\" "
                ocd_command += f"-c shutdown"

            case "flash_debug":
                protect_range = "0 0"  # protect nothing
                target_address = "0x00400000"  # write from beginning
                ocd_command += f"-c \"reset init\" "
                ocd_command += f"-c \"flash protect {protect_range} last off\" "
                ocd_command += f"-c \"flash erase_sector {protect_range} last\" "
                ocd_command += f"-c \"reset halt\" "
                ocd_command += f"-c \"flash write_image {binary_path} {target_address}\" "
                ocd_command += f"-c \"flash protect 0 0 7 on\" "
                ocd_command += f"-c \"verify_image {binary_path} {target_address}\" "
                ocd_command += f"-c \"atsamv gpnvm set 1\" "
                ocd_command += f"-c \"reset run\" "

print(colored(ocd_command, 'green'))

with Popen(ocd_command, stdout=PIPE, bufsize=1, universal_newlines=True, shell=True) as p:
    for line in p.stdout:
        print(line, end='')  # process line here

if p.returncode != 0:
    raise CalledProcessError(p.returncode, p.args)
