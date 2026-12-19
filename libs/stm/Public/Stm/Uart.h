#pragma once

#include "Stm/Pins.h"

namespace Stm
{

/**
 * UART 8N1. Transmission waits until every byte is sent, received bytes are put into a ring buffer
 * by the interrupt handler. The USART number and alternate function are found from the pins.
 */
class FUart
{
public:
	static constexpr int32 RxBufferSize = 256;

	FUart(FPin Tx, FPin Rx, uint32 Baud = 115200);

	void SetBaud(uint32 Baud);

	void Write(const uint8* Data, int32 Size);

	/** Returns -1 if nothing was received. */
	int32 Read();
	/** Drops everything received so far. */
	void ClearRx();

private:
	uint8 Number; ///< 1 = USART1 ... 5 = UART5
	uint32 Base;
};

}
