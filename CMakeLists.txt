cmake_minimum_required(VERSION 3.25)

option(HOST_TESTS "Build the protocol tests for the PC instead of the firmware" OFF)

if(NOT HOST_TESTS)
    set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_LIST_DIR}/cmake/arm-none-eabi-gcc.cmake)
endif()

project(thermal_camera_firmware LANGUAGES CXX)

if(HOST_TESTS)
    enable_testing()
    add_subdirectory(tests)
    return()
endif()

enable_language(C)
enable_language(ASM)

set(DEVICE stm32f303cb CACHE STRING "Target MCU: stm32f303cb (thermal imaging board) or stm32f303vc (STM32F3DISCOVERY)")

add_subdirectory(libs/libopencm3)
add_subdirectory(libs/stm)
add_subdirectory(src)
include(cmake/Flash.cmake)
