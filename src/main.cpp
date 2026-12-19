// Thermal imaging subsystem: reads frames of the GY-MCU90640 module over UART and sends them to the PC
// over USB or the ST-LINK.

#include "Board.h"
#include "PcLink.h"
#include "Sensor.h"
#include "StatusLeds.h"

#include "Stm/System.h"
#include "Stm/Watchdog.h"

using namespace Stm;

namespace
{

constexpr uint32 WatchdogTimeoutMs = 1000;
constexpr uint32 StatusPeriodMs = 1000;

/** The whole device: the sensor, the link to the PC and the LEDs. */
class FThermalCamera
{
public:
	FThermalCamera();

	/** One pass of the main loop. Nothing waits for the hardware, so it takes a fraction of a millisecond. */
	void Update();

private:
	void HandleCommand(const FPcCommand& Command);
	EAckResult ExecuteCommand(const FPcCommand& Command);
	void SendStatus();
	void UpdateLeds();

	FSensor Sensor{ Board::SensorTx, Board::SensorRx };
	FPcLink Pc;
	FStatusLeds Leds;
	bool bStreaming = true; ///< The PC may turn sending frames off
	uint32 LastStatusMs = 0;
	uint32 PcCommands = 0;
	uint32 PcCommandsRejected = 0;
};

FThermalCamera::FThermalCamera()
{
	Sensor.SendCommand(ESensorCommand::QueryEmissivity, 1);
}

void FThermalCamera::Update()
{
	Pc.Update();

	// 1. A new frame goes to the PC
	const bool bNewFrame = Sensor.Update();
	if (bNewFrame && bStreaming)
	{
		Pc.SendFrame(Sensor.GetFrame());
	}

	// 2. Commands from the PC
	FPcCommand Command{};
	while (Pc.ReadCommand(Command))
	{
		HandleCommand(Command);
	}

	// 3. Status once a second
	if (Millis() - LastStatusMs >= StatusPeriodMs)
	{
		LastStatusMs = Millis();
		// The module ignores commands while it starts up, so the query sent at power-on may be lost
		if (Sensor.IsReceiving() && Sensor.GetEmissivity() == 0)
		{
			Sensor.SendCommand(ESensorCommand::QueryEmissivity, 1);
		}
		if (Pc.IsConnected())
		{
			SendStatus();
		}
	}

	UpdateLeds();
}

void FThermalCamera::HandleCommand(const FPcCommand& Command)
{
	++PcCommands;
	if (Command.Type == EPacketType::GetStatus)
	{
		SendStatus();
		return;
	}
	const EAckResult Result = ExecuteCommand(Command);
	if (Result != EAckResult::Ok)
	{
		++PcCommandsRejected;
	}
	Pc.SendAck(Command.Type, Result);
}

EAckResult FThermalCamera::ExecuteCommand(const FPcCommand& Command)
{
	// Every command except SaveSensorSettings carries one byte
	const bool bHasValue = Command.PayloadSize == 1;
	const uint8 Value = Command.Payload[0];

	switch (Command.Type)
	{
		case EPacketType::SetStreaming:
			if (!bHasValue)
			{
				return EAckResult::InvalidPayload;
			}
			bStreaming = Value != 0;
			return EAckResult::Ok;

		case EPacketType::SetRefreshRate:
			if (!bHasValue || Value > MaxRefreshRateCode)
			{
				return EAckResult::InvalidPayload;
			}
			Sensor.SendCommand(ESensorCommand::SetRefreshRate, Value);
			return EAckResult::Ok;

		case EPacketType::SetEmissivity:
			if (!bHasValue || Value < 1 || Value > 100)
			{
				return EAckResult::InvalidPayload;
			}
			Sensor.SendCommand(ESensorCommand::SetEmissivity, Value);
			// The reply updates the value reported in the status
			Sensor.SendCommand(ESensorCommand::QueryEmissivity, 1);
			return EAckResult::Ok;

		case EPacketType::SaveSensorSettings:
			Sensor.SendCommand(ESensorCommand::SaveSettings, 1);
			return EAckResult::Ok;

		case EPacketType::SetSensorBaud:
			if (!bHasValue || Value < static_cast<uint8>(ESensorBaud::Baud9600) ||
				Value > static_cast<uint8>(ESensorBaud::Baud460800))
			{
				return EAckResult::InvalidPayload;
			}
			Sensor.SendCommand(ESensorCommand::SetBaud, Value);
			return EAckResult::Ok;

		default:
			return EAckResult::UnknownCommand;
	}
}

void FThermalCamera::SendStatus()
{
	FBoardStatus Status;
	Status.bSensorReceiving = Sensor.IsReceiving();
	Status.bStreaming = bStreaming;
	Status.Emissivity = Sensor.GetEmissivity();
	Status.SensorBaud = Sensor.GetBaud();
	Status.FramesReceived = Sensor.GetFramesReceived();
	Status.ChecksumErrors = Sensor.GetChecksumErrors();
	Status.FramesDropped = Pc.GetFramesDropped();
	Status.UptimeMs = Millis();
	Pc.SendStatus(Status);
}

void FThermalCamera::UpdateLeds()
{
	FDeviceState State;
	State.bSensorReceiving = Sensor.IsReceiving();
	State.bSensorAnswers = Sensor.IsReceiving() && Sensor.GetEmissivity() != 0;
	State.bStreaming = bStreaming;
	State.PcChannel = Pc.GetChannel();
	State.FramesReceived = Sensor.GetFramesReceived();
	State.ChecksumErrors = Sensor.GetChecksumErrors();
	State.SensorCommands = Sensor.GetCommandsSent();
	State.FramesSent = Pc.GetFramesSent();
	State.FramesDropped = Pc.GetFramesDropped();
	State.PcCommands = PcCommands;
	State.PcCommandsRejected = PcCommandsRejected;
	Leds.Update(State);
}

}

int main()
{
	// The clock comes first: UART baud rates, USB and Millis() depend on it
	InitClock(Board::ClockSource, Board::HseMhz);

	FThermalCamera Camera;

	// Stm::Fault() halts the MCU, the watchdog turns that into a restart
	Watchdog::Start(WatchdogTimeoutMs);

	while (true)
	{
		Watchdog::Feed();
		Camera.Update();
	}
}
