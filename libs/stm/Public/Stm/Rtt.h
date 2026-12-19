#pragma once

#include "Stm/Config.h"

namespace Stm
{

/**
 * Byte stream to the PC through the ST-LINK debug probe (SEGGER RTT, channel 0): no extra cable is needed.
 * The buffers live in RAM, and the PC reads and writes them over SWD while the program runs, e.g. with OpenOCD:
 *
 *     openocd -f interface/stlink.cfg -f target/stm32f3x.cfg -c init
 *             -c "rtt setup 0x20000000 0x8000 {SEGGER RTT}" -c "rtt start" -c "rtt server start 19021 0"
 *
 * and then connect to TCP port 19021. Only one instance is allowed. Writing never blocks.
 */
class FRtt
{
public:
	static constexpr int32 TxBufferSize = 4096;
	static constexpr int32 RxBufferSize = 256;

	FRtt();

	/** Tracks whether the PC reads the buffer; call it from the main loop. */
	void Update();

	/** The PC has read the buffer recently or has read everything written so far. */
	bool IsHostReading() const;

	/** Returns the number of bytes accepted. */
	int32 Write(const uint8* Data, int32 Size);
	int32 GetTxFree() const;

	/** Returns -1 if nothing was received. */
	int32 Read();
};

}
