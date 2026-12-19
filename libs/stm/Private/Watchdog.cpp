#include "Stm/Watchdog.h"

#include <libopencm3/stm32/iwdg.h>

namespace Stm::Watchdog
{

namespace
{
// DBGMCU_APB1_FZ: the watchdog stops while the debugger halts the core, otherwise it would reset it
constexpr uintptr_t DbgmcuApb1Fz = 0xE0042008u;
constexpr uint32 DbgIwdgStop = 1u << 12;
}

void Start(uint32 TimeoutMs)
{
	*reinterpret_cast<volatile uint32*>(DbgmcuApb1Fz) |= DbgIwdgStop;
	// Starting first turns on LSI, which is required to update the prescaler and reload registers
	iwdg_start();
	iwdg_set_period_ms(TimeoutMs);
}

void Feed()
{
	iwdg_reset();
}

}
