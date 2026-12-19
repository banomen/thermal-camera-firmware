#include "Stm/Gpio.h"

#include <libopencm3/stm32/gpio.h>
#include <libopencm3/stm32/rcc.h>

namespace Stm
{

namespace
{

constexpr uint32 PortAddresses[] = { GPIOA, GPIOB, GPIOC, GPIOD, GPIOE, GPIOF };
constexpr rcc_periph_clken PortClocks[] = { RCC_GPIOA, RCC_GPIOB, RCC_GPIOC, RCC_GPIOD, RCC_GPIOE, RCC_GPIOF };

uint32 GetPortAddress(FPin Pin)
{
	return PortAddresses[static_cast<uint8>(Pin.Port)];
}

/** A port does not respond until its clock is enabled. */
uint32 EnablePort(FPin Pin)
{
	rcc_periph_clock_enable(PortClocks[static_cast<uint8>(Pin.Port)]);
	return GetPortAddress(Pin);
}

}

namespace Gpio
{

void ConfigureOutput(FPin Pin)
{
	const uint32 Port = EnablePort(Pin);
	gpio_mode_setup(Port, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, Pin.GetMask());
}

void ConfigureAlternate(FPin Pin, uint8 Af, EPull Pull)
{
	const uint32 Port = EnablePort(Pin);
	const uint8 Pupd = Pull == EPull::Up ? GPIO_PUPD_PULLUP : Pull == EPull::Down ? GPIO_PUPD_PULLDOWN : GPIO_PUPD_NONE;
	gpio_set_af(Port, Af, Pin.GetMask());
	gpio_set_output_options(Port, GPIO_OTYPE_PP, GPIO_OSPEED_100MHZ, Pin.GetMask());
	gpio_mode_setup(Port, GPIO_MODE_AF, Pupd, Pin.GetMask());
}

void Write(FPin Pin, bool bHigh)
{
	if (bHigh)
	{
		gpio_set(GetPortAddress(Pin), Pin.GetMask());
	}
	else
	{
		gpio_clear(GetPortAddress(Pin), Pin.GetMask());
	}
}

void Toggle(FPin Pin)
{
	gpio_toggle(GetPortAddress(Pin), Pin.GetMask());
}

}

FOutput::FOutput(FPin InPin)
	: Pin(InPin)
{
	Gpio::ConfigureOutput(Pin);
}

}
