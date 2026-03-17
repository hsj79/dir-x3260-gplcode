#!/bin/sh

. ./flash.info

# Modify input/output image name
INPUT_NAME=DIR-X3260_uImage.bin
OUTPUT_NAME=DIR-X3260_uImage.bin.ecc 

./sbch e "$FLASH_NAME" "$INPUT_NAME" "$OUTPUT_NAME" 0 0 0


