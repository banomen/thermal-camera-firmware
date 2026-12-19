message(CHECK_START "\tstm (C++ API)")


#===============================================================================
add_library(stm STATIC
    Private/Gpio.cpp
    Private/Rtt.cpp
    Private/System.cpp
    Private/Uart.cpp
    Private/UsbCdcDescriptors.c
    Private/UsbSerial.cpp
    Private/Watchdog.cpp
)

target_include_directories(stm
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/Public
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Private
)

target_link_libraries(stm PUBLIC libopencm3)

# No RTTI and no thread-safe statics: there is no OS and no use for them on the MCU
target_compile_options(stm PUBLIC
    $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti -fno-threadsafe-statics>
)

set_target_properties(stm
    PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)


message(CHECK_PASS "Done")
