# The protocol files do not touch the hardware, so they are built and checked on the PC
add_executable(protocol_tests
        FirmwareProtocolTest.cpp
        ${PROJECT_SOURCE_DIR}/src/PcProtocol.cpp
        ${PROJECT_SOURCE_DIR}/src/SensorProtocol.cpp
)

target_include_directories(protocol_tests PRIVATE ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}/libs/stm/Public)
target_compile_definitions(protocol_tests PRIVATE STM32F3)

set_target_properties(protocol_tests PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS NO
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)

if(MINGW)
    target_link_options(protocol_tests PRIVATE -static)
endif()

add_test(NAME protocol_tests COMMAND protocol_tests ${CMAKE_BINARY_DIR}/firmware_packets.bin)
