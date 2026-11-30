# The ESP-IDF build of inkwell, checked: a program that links the component and exercises every
# platform call base/ makes, built by CI for the ESP32-S3 and runnable on one.
#
#   . $IDF_PATH/export.sh
#   idf.py set-target esp32s3 build
#   idf.py -p <port> flash monitor      # prints "inkwell esp-idf: N checks, 0 failed"
cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(inkwell-esp-idf-check)
