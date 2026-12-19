#include "Stm/System.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wregister" // libopencm3 cortex.h uses "register"
#include <libopencm3/cm3/cortex.h>
#pragma GCC diagnostic pop
#include <libopencm3/cm3/systick.h>
#include <libopencm3/stm32/rcc.h>

namespace Stm
{

const char* GLastFault = nullptr;

void Fault(const char* Message)
{
	GLastFault = Message;
	cm_disable_interrupts();
	while (true)
	{
	}
}

namespace
{

volatile uint32 GMillis = 0;
EClockSource GClockSource = EClockSource::Hsi;

/** libopencm3 would wait for a missing crystal forever, so the start is checked with a timeout. */
bool StartHse(bool bBypass)
{
	if (bBypass)
	{
		rcc_osc_bypass_enable(RCC_HSE);
	}
	rcc_osc_on(RCC_HSE);
	// About 0.1 s on the 8 MHz HSI, well above the startup time of any crystal
	for (uint32 Index = 0; Index < 200000; ++Index)
	{
		if (rcc_is_osc_ready(RCC_HSE))
		{
			return true;
		}
	}
	return false;
}

}

void InitClock(EClockSource Source, uint8 HseMhz)
{
	GClockSource = Source;
	if (Source == EClockSource::Hsi)
	{
		rcc_clock_setup_pll(&rcc_hsi_configs[RCC_CLOCK_HSI_64MHZ]);
	}
	else
	{
		if (HseMhz != 8 && HseMhz != 16)
		{
			Fault("Clock: HSE must be 8 or 16 MHz");
		}
		if (!StartHse(Source == EClockSource::HseBypass))
		{
			Fault("Clock: HSE did not start");
		}
		rcc_clock_scale Scale = rcc_hse8mhz_configs[RCC_CLOCK_HSE8_72MHZ];
		if (HseMhz == 16)
		{
			// The same 72 MHz configuration with 16 MHz divided by 2 before the PLL
			Scale.plldiv = RCC_CFGR2_PREDIV_DIV2;
		}
		rcc_clock_setup_pll(&Scale);
	}

	// SysTick interrupt every millisecond, see sys_tick_handler() below
	systick_set_clocksource(STK_CSR_CLKSOURCE_AHB);
	systick_set_frequency(1000, rcc_ahb_frequency);
	systick_interrupt_enable();
	systick_counter_enable();
}

EClockSource GetClockSource()
{
	return GClockSource;
}

uint32 Millis()
{
	return GMillis;
}

void Delay(uint32 Ms)
{
	const uint32 Start = Millis();
	while (Millis() - Start <= Ms)
	{
	}
}

}

extern "C" void sys_tick_handler()
{
	Stm::GMillis = Stm::GMillis + 1;
}
