#pragma once

#include "Stm/Config.h"

/**
 * Independent watchdog: resets the MCU if Feed() is not called within the timeout, e.g. after Stm::Fault().
 * It cannot be stopped once started. It is paused while the debugger halts the core.
 */
namespace Stm::Watchdog
{

/** The actual timeout depends on the LSI oscillator accuracy (+-50%). */
void Start(uint32 TimeoutMs);
void Feed();

}
