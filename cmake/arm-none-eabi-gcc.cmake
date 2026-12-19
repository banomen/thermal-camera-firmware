include(${CMAKE_CURRENT_LIST_DIR}/Tools.cmake)

fetch_tool(gcc arm-none-eabi-gcc 14.2.1-1.1
        win32-x64    0b2d496b383ba578182eb57b3f7d35ff510e36eda56257883b902fa07c3bba55
        linux-x64    ed8c7d207a85d00da22b90cf80ab3b0b2c7600509afadf6b7149644e9d4790a6
        linux-arm64  a1ac95c8d9347020d61e387e644a2c1806556b77162958a494d2f5f3d5fe7053
        darwin-x64   b5bf8d5af099fd464d1543e5b8901308fb64116fa7a244426cacf4ff1b882fc7
        darwin-arm64 f52ea3760c53b25d726a7345be60a210736293db85f92daa39d1d22d34e2c995
)

set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR ARM)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

set(TOOLCHAIN_PREFIX ${TOOLS_DIR}/gcc/bin/arm-none-eabi-)
if(CMAKE_HOST_WIN32)
    set(TOOLCHAIN_SUFFIX .exe)
endif()

set(CMAKE_C_COMPILER ${TOOLCHAIN_PREFIX}gcc${TOOLCHAIN_SUFFIX})
set(CMAKE_ASM_COMPILER ${TOOLCHAIN_PREFIX}gcc${TOOLCHAIN_SUFFIX})
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PREFIX}g++${TOOLCHAIN_SUFFIX})
set(SIZE_UTIL ${TOOLCHAIN_PREFIX}size${TOOLCHAIN_SUFFIX})

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# Настройки компилятора
add_compile_options(
        -ggdb3
        # Debug: -Og keeps variables and line stepping intact under a debugger; otherwise optimise for size
        $<IF:$<CONFIG:Debug>,-Og,-Os>
        -fdata-sections
        -ffunction-sections
        -fno-common
        -fno-exceptions
        -Wall
        -Wextra
        -Wshadow
        -Wdouble-promotion
        -Wundef
        -Wconversion
)

# Настройки компоновщика
add_link_options(
        -nostartfiles
        -specs=nano.specs
        -specs=nosys.specs
        -lc
        -lm
        -lnosys
        -Wl,--gc-sections
        -Wl,--no-warn-rwx-segments
)
