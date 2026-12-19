#include "Stm/UsbSerial.h"

#include "Stm/Gpio.h"
#include "Stm/System.h"
#include "UsbCdcDescriptors.h"

#include <libopencm3/stm32/desig.h>
#include <libopencm3/stm32/rcc.h>
#include <libopencm3/usb/cdc.h>
#include <libopencm3/usb/usbd.h>

namespace Stm
{

namespace
{

// libopencm3 calls back plain C functions, so the state of the only device lives here
struct FUsbState
{
	usbd_device* Device = nullptr;
	bool bConfigured = false;					///< The PC has enumerated the device
	bool bHostOpen = false;						///< A program has opened the port
	bool bTxBusy = false;						///< A packet is waiting to be taken by the PC
	bool bZlpPending = false;
	bool bRxNak = false;						///< The PC is told to wait: no room for another packet
	uint8 RxBuffer[FUsbSerial::RxBufferSize];
	uint16 RxHead = 0;
	uint16 RxTail = 0;
	uint8 TxBuffer[FUsbSerial::TxBufferSize];
	uint16 TxHead = 0;
	uint16 TxTail = 0;
};

FUsbState GUsb;
uint8 GControlBuffer[128];
char GSerialNumber[25];
const char* GStrings[3] = { nullptr, nullptr, GSerialNumber };

int32 GetRxCount()
{
	return (GUsb.RxHead + FUsbSerial::RxBufferSize - GUsb.RxTail) % FUsbSerial::RxBufferSize;
}

int32 GetTxCount()
{
	return (GUsb.TxHead + FUsbSerial::TxBufferSize - GUsb.TxTail) % FUsbSerial::TxBufferSize;
}

void ClearTx()
{
	GUsb.TxTail = GUsb.TxHead;
	GUsb.bZlpPending = false;
}

/** A packet from the PC has arrived. */
void OnDataOut(usbd_device* Device, uint8_t)
{
	uint8 Packet[STM_USB_CDC_PACKET_SIZE];
	const uint16 Length = usbd_ep_read_packet(Device, STM_USB_CDC_DATA_OUT_EP, Packet, sizeof(Packet));
	for (uint16 Index = 0; Index < Length; ++Index)
	{
		const auto Next = static_cast<uint16>((GUsb.RxHead + 1) % FUsbSerial::RxBufferSize);
		if (Next == GUsb.RxTail)
		{
			break;
		}
		GUsb.RxBuffer[GUsb.RxHead] = Packet[Index];
		GUsb.RxHead = Next;
	}
	// Stop accepting packets until Read() frees room for a full one
	if (FUsbSerial::RxBufferSize - 1 - GetRxCount() < STM_USB_CDC_PACKET_SIZE)
	{
		usbd_ep_nak_set(Device, STM_USB_CDC_DATA_OUT_EP, 1);
		GUsb.bRxNak = true;
	}
}

/** The PC has taken the previous packet. */
void OnDataIn(usbd_device*, uint8_t)
{
	GUsb.bTxBusy = false;
}

usbd_request_return_codes OnControlRequest(usbd_device*, usb_setup_data* Request, uint8_t**, uint16_t* Length,
										   usbd_control_complete_callback*)
{
	switch (Request->bRequest)
	{
		case USB_CDC_REQ_SET_CONTROL_LINE_STATE:
			// Bit 0 is DTR: set while a program keeps the port open
			GUsb.bHostOpen = (Request->wValue & 1u) != 0;
			return USBD_REQ_HANDLED;
		case USB_CDC_REQ_SET_LINE_CODING:
			// The baud rate chosen on the PC means nothing for a virtual port
			return *Length < sizeof(usb_cdc_line_coding) ? USBD_REQ_NOTSUPP : USBD_REQ_HANDLED;
		default:
			return USBD_REQ_NOTSUPP;
	}
}

void OnSetConfig(usbd_device* Device, uint16_t)
{
	usbd_ep_setup(Device, STM_USB_CDC_DATA_OUT_EP, USB_ENDPOINT_ATTR_BULK, STM_USB_CDC_PACKET_SIZE, OnDataOut);
	usbd_ep_setup(Device, STM_USB_CDC_DATA_IN_EP, USB_ENDPOINT_ATTR_BULK, STM_USB_CDC_PACKET_SIZE, OnDataIn);
	usbd_ep_setup(Device, STM_USB_CDC_COMM_IN_EP, USB_ENDPOINT_ATTR_INTERRUPT, 16, nullptr);
	usbd_register_control_callback(Device, USB_REQ_TYPE_CLASS | USB_REQ_TYPE_INTERFACE,
								   USB_REQ_TYPE_TYPE | USB_REQ_TYPE_RECIPIENT, OnControlRequest);
	GUsb.bConfigured = true;
	GUsb.bTxBusy = false;
	GUsb.bRxNak = false;
	ClearTx();
}

void OnReset()
{
	GUsb.bConfigured = false;
	GUsb.bHostOpen = false;
	GUsb.bTxBusy = false;
	ClearTx();
}

/** Hands the next packet of up to 64 bytes from the transmit buffer to the USB hardware. */
void SendNextPacket()
{
	if (GUsb.bTxBusy)
	{
		return;
	}
	const int32 Count = GetTxCount();
	if (Count == 0)
	{
		// A transfer that ends with a full packet must be terminated by a zero-length packet
		if (GUsb.bZlpPending)
		{
			usbd_ep_write_packet(GUsb.Device, STM_USB_CDC_DATA_IN_EP, nullptr, 0);
			GUsb.bZlpPending = false;
			GUsb.bTxBusy = true;
		}
		return;
	}

	uint8 Packet[STM_USB_CDC_PACKET_SIZE];
	const uint16 Length = static_cast<uint16>(Count < STM_USB_CDC_PACKET_SIZE ? Count : STM_USB_CDC_PACKET_SIZE);
	for (uint16 Index = 0; Index < Length; ++Index)
	{
		Packet[Index] = GUsb.TxBuffer[(GUsb.TxTail + Index) % FUsbSerial::TxBufferSize];
	}
	if (usbd_ep_write_packet(GUsb.Device, STM_USB_CDC_DATA_IN_EP, Packet, Length) == Length)
	{
		GUsb.TxTail = static_cast<uint16>((GUsb.TxTail + Length) % FUsbSerial::TxBufferSize);
		GUsb.bTxBusy = true;
		GUsb.bZlpPending = Length == STM_USB_CDC_PACKET_SIZE;
	}
}

}

FUsbSerial::FUsbSerial(const char* Manufacturer, const char* Product)
{
	if (GUsb.Device)
	{
		Fault("UsbSerial: only one instance is allowed");
	}
	if (GetClockSource() == EClockSource::Hsi)
	{
		Fault("UsbSerial: USB needs the 72 MHz clock from HSE");
	}

	constexpr FPin DmPin = PA11;
	constexpr FPin DpPin = PA12;
	// D+ has an external pull-up: holding it low for a while makes the PC notice a reconnect after a reset
	Gpio::ConfigureOutput(DpPin);
	Gpio::Write(DpPin, false);
	Delay(20);
	rcc_periph_clock_enable(RCC_USB);
	Gpio::ConfigureAlternate(DmPin, 14);
	Gpio::ConfigureAlternate(DpPin, 14);

	desig_get_unique_id_as_string(GSerialNumber, sizeof(GSerialNumber));
	GStrings[0] = Manufacturer;
	GStrings[1] = Product;

	GUsb.Device = usbd_init(&st_usbfs_v1_usb_driver, &GStmUsbCdcDevice, &GStmUsbCdcConfig, GStrings, 3,
							GControlBuffer, sizeof(GControlBuffer));
	usbd_register_set_config_callback(GUsb.Device, OnSetConfig);
	usbd_register_reset_callback(GUsb.Device, OnReset);
}

void FUsbSerial::Update()
{
	// Processes USB events; the callbacks above are called from here
	usbd_poll(GUsb.Device);
	if (!IsHostOpen())
	{
		ClearTx();
		return;
	}
	SendNextPacket();
}

bool FUsbSerial::IsHostOpen() const
{
	return GUsb.bConfigured && GUsb.bHostOpen;
}

int32 FUsbSerial::Write(const uint8* Data, int32 Size)
{
	if (!IsHostOpen())
	{
		return 0;
	}
	const int32 Accepted = Size < GetTxFree() ? Size : GetTxFree();
	for (int32 Index = 0; Index < Accepted; ++Index)
	{
		GUsb.TxBuffer[GUsb.TxHead] = Data[Index];
		GUsb.TxHead = static_cast<uint16>((GUsb.TxHead + 1) % TxBufferSize);
	}
	return Accepted;
}

int32 FUsbSerial::GetTxFree() const
{
	// One byte stays unused to tell a full buffer from an empty one
	return TxBufferSize - 1 - GetTxCount();
}

int32 FUsbSerial::Read()
{
	if (GUsb.RxHead == GUsb.RxTail)
	{
		return -1;
	}
	const uint8 Byte = GUsb.RxBuffer[GUsb.RxTail];
	GUsb.RxTail = static_cast<uint16>((GUsb.RxTail + 1) % RxBufferSize);
	if (GUsb.bRxNak && RxBufferSize - 1 - GetRxCount() >= STM_USB_CDC_PACKET_SIZE)
	{
		usbd_ep_nak_set(GUsb.Device, STM_USB_CDC_DATA_OUT_EP, 0);
		GUsb.bRxNak = false;
	}
	return Byte;
}

}
