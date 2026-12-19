#pragma once

#include "Stm/Config.h"

namespace Stm
{

/**
 * Virtual COM port (USB CDC ACM) on PA11/PA12. Only one instance is allowed.
 * Nothing blocks: call Update() from the main loop at least every few milliseconds.
 * Needs the 72 MHz clock from HSE.
 */
class FUsbSerial
{
public:
	static constexpr int32 RxBufferSize = 256;
	static constexpr int32 TxBufferSize = 4096;

	FUsbSerial(const char* Manufacturer, const char* Product);

	void Update();

	/** A program on the PC has opened the port (DTR is set). Written data is discarded otherwise. */
	bool IsHostOpen() const;

	/** Queues data for transmission. Returns the number of bytes accepted. */
	int32 Write(const uint8* Data, int32 Size);
	int32 GetTxFree() const;

	/** Returns -1 if nothing was received. */
	int32 Read();
};

}
