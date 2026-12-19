#pragma once

#include <libopencm3/usb/usbstd.h>

#define STM_USB_CDC_DATA_OUT_EP 0x01
#define STM_USB_CDC_DATA_IN_EP 0x82
#define STM_USB_CDC_COMM_IN_EP 0x83
#define STM_USB_CDC_PACKET_SIZE 64

#ifdef __cplusplus
extern "C"
{
#endif

extern const struct usb_device_descriptor GStmUsbCdcDevice;
extern const struct usb_config_descriptor GStmUsbCdcConfig;

#ifdef __cplusplus
}
#endif
