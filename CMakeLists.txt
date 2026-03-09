# The following lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.5)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# Point to SenseCAP Indicator SDK components folder.
# Set SEEED_SDK_PATH environment variable before building:
#   Windows: set SEEED_SDK_PATH=C:\path\to\SenseCAP_Indicator_ESP32
#   Linux:   export SEEED_SDK_PATH=/path/to/SenseCAP_Indicator_ESP32
set(EXTRA_COMPONENT_DIRS $ENV{SEEED_SDK_PATH}/components)

set(EXCLUDE_COMPONENTS LoRaWAN)

project(hf_propagation)
