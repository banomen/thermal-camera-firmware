#pragma once

#include "Stm/Pins.h"

namespace Stm
{

enum class EPull : uint8
{
	None,
	Up,
	Down,
};

namespace Gpio
{

/** Push-pull output, low speed. The port clock is enabled automatically. */
void ConfigureOutput(FPin Pin);
/** Pin driven by a peripheral (UART, USB): Af is the alternate function number from the datasheet. */
void ConfigureAlternate(FPin Pin, uint8 Af, EPull Pull = EPull::None);

void Write(FPin Pin, bool bHigh);
void Toggle(FPin Pin);

}

/** Digital output, e.g. an LED: FOutput Led(PB6); Led.Toggle(); */
class FOutput
{
public:
	explicit FOutput(FPin InPin);

	void Write(bool bHigh) { Gpio::Write(Pin, bHigh); }
	void Toggle() { Gpio::Toggle(Pin); }

private:
	FPin Pin;
};

}
