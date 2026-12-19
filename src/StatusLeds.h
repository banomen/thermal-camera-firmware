#pragma once

#include "PcLink.h"

/** What the LEDs show: collected from the module and the PC link on every pass of the main loop. */
struct FDeviceState
{
	bool bSensorReceiving = false; ///< Frames arrive from the module
	bool bSensorAnswers = false;   ///< The module replies to commands, so the line to it works too
	bool bStreaming = false;       ///< The PC has not turned sending frames off
	EPcChannel PcChannel = EPcChannel::None;

	// Counters: the LEDs react to every change
	Stm::uint32 FramesReceived = 0;
	Stm::uint32 ChecksumErrors = 0;
	Stm::uint32 SensorCommands = 0;
	Stm::uint32 FramesSent = 0;
	Stm::uint32 FramesDropped = 0;
	Stm::uint32 PcCommands = 0;
	Stm::uint32 PcCommandsRejected = 0;
};

/**
 * Status indication. The target board has one LED: it blinks at 5 Hz while the module is searched for, at 0.5 Hz
 * while frames do not reach the PC and is on while frames go to the PC. STM32F3DISCOVERY shows each part on its own LED of the ring,
 * see README.md.
 */
class FStatusLeds
{
public:
	FStatusLeds();

	void Update(const FDeviceState& State);

private:
	FDeviceState Last;
	bool bPcFramesOn = false;
	bool bSensorFramesOn = false;
	Stm::uint32 PcCommandMs = 0;
	Stm::uint32 PcErrorMs = 0;
	Stm::uint32 SensorCommandMs = 0;
	Stm::uint32 SensorErrorMs = 0;
	Stm::uint32 LastBlinkMs = 0;
};
