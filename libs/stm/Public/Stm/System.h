#pragma once

#include "Stm/Config.h"

namespace Stm
{

enum class EClockSource : uint8
{
	Hse,       ///< Crystal on OSC_IN/OSC_OUT
	HseBypass, ///< External clock on OSC_IN, e.g. the ST-LINK MCO on STM32F3DISCOVERY
	Hsi,       ///< Internal RC oscillator: no USB, it needs an accurate clock
};

/**
 * Starts the PLL (72 MHz from HSE, 64 MHz from HSI) and the 1 ms SysTick timer.
 * Call it first in main(): everything else depends on the clock. HseMhz is 8 or 16.
 */
void InitClock(EClockSource Source, uint8 HseMhz = 8);
EClockSource GetClockSource();

/** Milliseconds since InitClock(), wraps around after 49 days. */
uint32 Millis();
/** Busy wait. */
void Delay(uint32 Ms);

}
