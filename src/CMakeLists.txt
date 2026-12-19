add_executable(firmware
        main.cpp
        PcLink.cpp
        PcProtocol.cpp
        Sensor.cpp
        SensorProtocol.cpp
        StatusLeds.cpp
)

target_include_directories(firmware PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(firmware PRIVATE stm)

set_target_properties(firmware PROPERTIES
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED YES
        CXX_EXTENSIONS NO
        SUFFIX .elf
        RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}
)

add_custom_command(TARGET firmware POST_BUILD COMMAND ${SIZE_UTIL} $<TARGET_FILE:firmware>)
