# The following lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.5)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# Point to SenseCAP Indicator SDK components folder.
# Set SEEED_SDK_PATH environment variable before building:
#   Windows CMD:        set SEEED_SDK_PATH=C:\path\to\SenseCAP_Indicator_ESP32
#   Windows PowerShell: $env:SEEED_SDK_PATH = "C:\path\to\SenseCAP_Indicator_ESP32"
#   Linux/macOS:        export SEEED_SDK_PATH=/path/to/SenseCAP_Indicator_ESP32
if(DEFINED ENV{SEEED_SDK_PATH})
    set(EXTRA_COMPONENT_DIRS $ENV{SEEED_SDK_PATH}/components)
else()
    message(FATAL_ERROR
        "SEEED_SDK_PATH environment variable is not set.\n"
        "Please set it to your SenseCAP_Indicator_ESP32 SDK clone path.\n"
        "  Windows: set SEEED_SDK_PATH=C:\\path\\to\\SenseCAP_Indicator_ESP32\n"
        "  Linux:   export SEEED_SDK_PATH=/path/to/SenseCAP_Indicator_ESP32")
endif()

set(EXCLUDE_COMPONENTS LoRaWAN)

project(hf_propagation)
