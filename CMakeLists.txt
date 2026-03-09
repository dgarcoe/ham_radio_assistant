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

# Exclude SDK components we don't need (and that have build errors on IDF v5.5)
set(EXCLUDE_COMPONENTS LoRaWAN lora)

project(hf_propagation)

# The SenseCAP SDK was written for ESP-IDF v5.1 / GCC 12. When building
# with ESP-IDF v5.5 / GCC 14, many warnings are promoted to hard errors
# (-Werror=all). Downgrade errors to warnings for the external SDK components.
set(_SDK_COMPONENTS bsp bus iot_button i2c_devices)
foreach(_comp ${_SDK_COMPONENTS})
    if(TARGET __idf_${_comp})
        target_compile_options(__idf_${_comp} PRIVATE
            -Wno-error=incompatible-pointer-types
            -Wno-error=enum-int-mismatch
            -Wno-error=implicit-function-declaration
            -Wno-error=int-conversion
            -Wno-error=discarded-qualifiers
            -Wno-error=override-init
            -Wno-error=calloc-transposed-args
        )
    endif()
endforeach()
