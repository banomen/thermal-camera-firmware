#include "StatusLeds.h"

#include "Board.h"

#include "Stm/Gpio.h"
#include "Stm/System.h"

using namespace Stm;

#if defined(STM32F303VC)

namespace
{

constexpr uint32 FastBlinkMs = 100; ///< Half period: something is missing
constexpr uint32 SlowBlinkMs = 500;
constexpr uint32 PulseMs = 150;     ///< A single event: long enough to be seen
constexpr uint32 BootStepMs = 60;   ///< Run around the ring after a reset, watchdog resets included

bool Blink(uint32 HalfPeriodMs)
{
	return Millis() / HalfPeriodMs % 2 == 0;
}

bool IsRecent(uint32 EventMs)
{
	return Millis() - EventMs < PulseMs;
}

}

FStatusLeds::FStatusLeds()
{
	for (const FPin Pin : Board::Leds::Ring)
	{
		Gpio::ConfigureOutput(Pin);
	}
}

void FStatusLeds::Update(const FDeviceState& State)
{
	const uint32 Now = Millis();

	if (State.FramesSent != Last.FramesSent)
	{
		bPcFramesOn = !bPcFramesOn;
	}
	if (State.FramesReceived != Last.FramesReceived)
	{
		bSensorFramesOn = !bSensorFramesOn;
	}
	if (State.PcCommands != Last.PcCommands)
	{
		PcCommandMs = Now;
	}
	if (State.PcCommandsRejected != Last.PcCommandsRejected || State.FramesDropped != Last.FramesDropped)
	{
		PcErrorMs = Now;
	}
	if (State.SensorCommands != Last.SensorCommands)
	{
		SensorCommandMs = Now;
	}
	if (State.ChecksumErrors != Last.ChecksumErrors)
	{
		SensorErrorMs = Now;
	}
	Last = State;

	constexpr int32 RingSize = sizeof(Board::Leds::Ring) / sizeof(Board::Leds::Ring[0]);
	const uint32 BootStep = Now / BootStepMs;
	if (BootStep < RingSize)
	{
		for (int32 Index = 0; Index < RingSize; ++Index)
		{
			Gpio::Write(Board::Leds::Ring[Index], Index == static_cast<int32>(BootStep));
		}
		return;
	}

	using namespace Board::Leds;
	const bool bPcConnected = State.PcChannel != EPcChannel::None;

	// PC: frames go out, commands come in; solid blue is USB, blinking blue is the ST-LINK
	Gpio::Write(PcError, IsRecent(PcErrorMs));
	Gpio::Write(PcCommand, IsRecent(PcCommandMs));
	if (State.bStreaming)
	{
		Gpio::Write(PcFrames, bPcConnected && State.bSensorReceiving && bPcFramesOn);
	}
	else
	{
		// The PC has paused the frames
		Gpio::Write(PcFrames, bPcConnected && Blink(SlowBlinkMs));
	}
	Gpio::Write(PcChannel, State.PcChannel == EPcChannel::Usb ||
							   (State.PcChannel == EPcChannel::StLink && Blink(SlowBlinkMs)));

	// Module: without frames the red LED blinks while the baud rate is searched for, each attempt sends a command
	Gpio::Write(SensorError, State.bSensorReceiving ? IsRecent(SensorErrorMs) : Blink(FastBlinkMs));
	Gpio::Write(SensorCommand, IsRecent(SensorCommandMs));
	Gpio::Write(SensorFrames, State.bSensorReceiving && bSensorFramesOn);
	Gpio::Write(SensorAnswers, State.bSensorAnswers);
}

#else

namespace
{

constexpr uint32 NoSensorBlinkMs = 100; ///< Fast blinking: no frames from the module
constexpr uint32 NoPcBlinkMs = 1000;    ///< Slow blinking: frames arrive, but the PC does not take them

}

FStatusLeds::FStatusLeds()
{
	Gpio::ConfigureOutput(Board::Led);
}

void FStatusLeds::Update(const FDeviceState& State)
{
	Last = State;

	const bool bSendingFrames = State.bSensorReceiving && State.bStreaming && State.PcChannel != EPcChannel::None;
	if (bSendingFrames)
	{
		// Everything works: the LED is on
		Gpio::Write(Board::Led, true);
		return;
	}
	const uint32 HalfPeriodMs = State.bSensorReceiving ? NoPcBlinkMs : NoSensorBlinkMs;
	if (Millis() - LastBlinkMs >= HalfPeriodMs)
	{
		LastBlinkMs = Millis();
		Gpio::Toggle(Board::Led);
	}
}

#endif
