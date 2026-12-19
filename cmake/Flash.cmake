include(${CMAKE_CURRENT_LIST_DIR}/Tools.cmake)

fetch_tool(openocd openocd 0.12.0-1
        win32-x64    5cba78c08ad03aa38549e94186cbb4ec34c384565a40a6652715577e4f1a458f
        linux-x64    940f22eccddb0946b69149d227948f77d5917a2c5f1ab68e5d84d614c2ceed20
        linux-arm64  a86b3ecc256cb870f074a8e633e791ed09102c8ed0d639ae49782c51a404dfbc
        darwin-x64   ca569b6bfd9b3cd87a5bc88b3a33a5c4fe854be3cf95a3dcda1c194e8da9d7bb
        darwin-arm64 db4b501a059944551365ee6f6dad95f5a7d0808654939f747c167c5da743fdb7
)

set(OPENOCD ${TOOLS_DIR}/openocd/bin/openocd.exe)
if(NOT CMAKE_HOST_WIN32 AND NOT EXISTS ${OPENOCD})
    # The same path on every OS lets the CLion debug configurations in .run work everywhere
    file(CREATE_LINK openocd ${OPENOCD} SYMBOLIC)
endif()

add_custom_target(flash
        COMMAND ${OPENOCD}
                -f ${PROJECT_SOURCE_DIR}/openocd/openocd.cfg
                -c init
                -c "reset halt"
                -c "program {$<TARGET_FILE:firmware>}"
                -c reset
                -c shutdown
        DEPENDS firmware
        COMMENT "Flashing the firmware through the ST-LINK"
        USES_TERMINAL
        VERBATIM
)
