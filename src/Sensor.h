#pragma once

#include "SensorProtocol.h"

#include "Stm/Uart.h"

/**
 * GY-MCU90640 thermal module on a UART. Its baud rate may have been changed, so it is searched for:
 * if no valid frame arrives for a while, the next of 115200, 460800 and 9600 bps is tried.
 */
class FSensor
{
public:
	FSensor(Stm::FPin TxPin, Stm::FPin RxPin);

	/**
	 * Handles the received bytes. Returns true when a new frame has arrived; GetFrame() keeps it until the next one.
	 * Call it often: at 460800 bps the UART receive buffer fills up in 5 ms.
	 */
	bool Update();

	const FThermalFrame& GetFrame() const { return Frame; }

	/** Frames arrive; false while the baud rate is being searched for. */
	bool IsReceiving() const { return bReceiving; }
	Stm::uint32 GetBaud() const;
	Stm::uint32 GetFramesReceived() const { return FramesReceived; }
	Stm::uint32 GetChecksumErrors() const { return ChecksumErrors; }
	Stm::uint32 GetCommandsSent() const { return CommandsSent; }
	/** Percent, 0 if unknown. */
	Stm::uint8 GetEmissivity() const { return Parser.GetEmissivity(); }

	void SendCommand(ESensorCommand Command, Stm::uint8 Value);

private:
	void SelectBaud(Stm::int32 Index);

	Stm::FUart Uart;
	FSensorParser Parser;
	FThermalFrame Frame{};
	bool bReceiving = false;
	Stm::int32 BaudIndex = 0;
	Stm::uint32 BaudSelectedMs = 0;
	Stm::uint32 LastFrameMs = 0;
	Stm::uint32 FramesReceived = 0;
	Stm::uint32 ChecksumErrors = 0;
	Stm::uint32 CommandsSent = 0;
};
