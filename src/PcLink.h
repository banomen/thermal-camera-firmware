#pragma once

#include "PcProtocol.h"

#include "Stm/Rtt.h"
#include "Stm/UsbSerial.h"

enum class EPcChannel : Stm::uint8
{
	None,
	Usb,
	StLink,
};

/**
 * Connection to the program on the PC over one of two channels:
 *   - the USB USER connector of the board (virtual COM port) while the program keeps the port open;
 *   - the ST-LINK debug probe (SEGGER RTT) while the program reads it through OpenOCD.
 * If both are connected, USB is used. Nothing blocks: a packet that does not fit is not sent.
 */
class FPcLink
{
public:
	FPcLink();

	/** Call it from the main loop: USB needs it every few milliseconds. */
	void Update();

	bool IsConnected() const { return GetChannel() != EPcChannel::None; }
	EPcChannel GetChannel() const;

	/** Returns false if the frame was not sent; frames the PC did not keep up with are counted. */
	bool SendFrame(const FThermalFrame& Frame);
	void SendStatus(const FBoardStatus& Status);
	void SendAck(EPacketType Command, EAckResult Result);

	/** Returns true when a command from the PC has arrived. */
	bool ReadCommand(FPcCommand& OutCommand);

	Stm::uint32 GetFramesSent() const { return FramesSent; }
	Stm::uint32 GetFramesDropped() const { return FramesDropped; }

private:
	/** Sends Packet[0 .. Size) completely or not at all. */
	bool Send(Stm::int32 Size);

	Stm::FUsbSerial Usb;
	Stm::FRtt Rtt;
	FCommandParser Parser;
	Stm::uint8 Packet[MaxPacketSize];
	Stm::uint32 FramesSent = 0;
	Stm::uint32 FramesDropped = 0;
};
