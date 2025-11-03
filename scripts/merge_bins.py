#!/usr/bin/env python3

# quick-and-dirty script to merge bootloader and app binaries into a single file

# DeepThought version

import sys
import re
import argparse
from argparse import RawTextHelpFormatter


# function to insert bytes from one file into another
def patch(file_in, file_out, in_start, out_start, len):
    file_in.seek(in_start)
    bytes = file_in.read(len) # this can actually read fewer bytes if the file is smaller!
    file_out.seek(out_start)
    file_out.write(bytes)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(formatter_class=RawTextHelpFormatter, description='''
        Binary file merge script
    ''')
    parser.add_argument('bl_bin', metavar='bl_bin', type=str, help='Bootloader binary file (.bin)')
    parser.add_argument('app_bin', metavar='app_bin', type=str, help='Application binary file (.bin)')
    parser.add_argument('out_bin', metavar='out_bin', type=str, help='Output binary file (.bin)')
    args = parser.parse_args()

    with open(args.out_bin, "w+b") as file_out:
        file_out.seek(0)

        # the first sector must be full, it's for BL. Don't care about the rest - we don't need to flash full 2 MiB of 0xFF!
        file_out.write(b'\xff' * (128*1024))
        
        with open(args.bl_bin, "rb") as file_bl:
            patch(file_bl, file_out, 0, 0, 128*1024)
        
        with open(args.app_bin, "rb") as file_app:
            patch(file_app, file_out, 0, 0x20000, 2048*1024 - 128*1024*3)

        print("Generated combined binary")
