# The part of libopencm3 used by this project, see README.md in this folder
add_library(libopencm3 STATIC
        lib/cm3/assert.c
        lib/cm3/nvic.c
        lib/cm3/systick.c
        lib/cm3/vector.c
        lib/stm32/common/desig_common_all.c
        lib/stm32/common/desig_common_v1.c
        lib/stm32/common/flash_common_all.c
        lib/stm32/common/gpio_common_all.c
        lib/stm32/common/gpio_common_f0234.c
        lib/stm32/common/iwdg_common_all.c
        lib/stm32/common/rcc_common_all.c
        lib/stm32/common/st_usbfs_core.c
        lib/stm32/common/usart_common_all.c
        lib/stm32/common/usart_common_v2.c
        lib/stm32/f3/rcc.c
        lib/stm32/st_usbfs_v1.c
        lib/usb/usb.c
        lib/usb/usb_control.c
        lib/usb/usb_standard.c
)

set(LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/ld/${DEVICE}.ld)
if(NOT EXISTS ${LINKER_SCRIPT})
    message(FATAL_ERROR "Unknown DEVICE ${DEVICE}: stm32f303cb or stm32f303vc is expected")
endif()

string(TOUPPER ${DEVICE} DEVICE_MACRO)
set(CPU_FLAGS -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16)

target_include_directories(libopencm3 SYSTEM PUBLIC include)
target_compile_definitions(libopencm3 PUBLIC STM32F3 STM32F3CCM ${DEVICE_MACRO})
target_compile_options(libopencm3 PUBLIC ${CPU_FLAGS} PRIVATE -Os -w)
target_link_options(libopencm3 INTERFACE ${CPU_FLAGS} -T${LINKER_SCRIPT})
set_target_properties(libopencm3 PROPERTIES PREFIX "" INTERFACE_LINK_DEPENDS ${LINKER_SCRIPT})
