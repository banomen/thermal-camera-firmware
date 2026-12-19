#include "Sensor.h"

#include "Stm/System.h"

using namespace Stm;

namespace
{

// The factory default comes first
constexpr ESensorBaud SearchOrder[] = { ESensorBaud::Baud115200, ESensorBaud::Baud460800, ESensorBaud::Baud9600 };
constexpr int32 SearchOrderSize = sizeof(SearchOrder) / sizeof(SearchOrder[0]);

/** A frame at 9600 bps takes 1.6 s, plus up to 2 s between frames at the 0.5 Hz refresh rate. */
uint32 GetSearchTimeoutMs(ESensorBaud Baud)
{
	return Baud == ESensorBaud::Baud9600 ? 5000 : 2500;
}

/** Without frames for this long the module is considered lost. */
constexpr uint32 LostTimeoutMs = 5000;

}

FSensor::FSensor(FPin TxPin, FPin RxPin)
	: Uart(TxPin, RxPin, GetBaudValue(SearchOrder[0]))
{
	SelectBaud(0);
}

void FSensor::SelectBaud(int32 Index)
{
	BaudIndex = Index;
	bReceiving = false;
	BaudSelectedMs = Millis();
	Uart.SetBaud(GetBaud());
	Uart.ClearRx();
	Parser.Reset();
	// The module may have been left in the "frames on request" mode, which would look like a wrong baud rate
	SendCommand(ESensorCommand::SetOutputMode, 2);
}

bool FSensor::Update()
{
	bool bNewFrame = false;
	int32 Byte;
	while ((Byte = Uart.Read()) >= 0)
	{
		const ESensorReply Reply = Parser.Feed(static_cast<uint8>(Byte), Frame);
		if (Reply == ESensorReply::Frame)
		{
			Frame.Sequence = FramesReceived++;
			Frame.TimestampMs = Millis();
			LastFrameMs = Frame.TimestampMs;
			bReceiving = true;
			bNewFrame = true;
		}
		else if (Reply == ESensorReply::ChecksumError)
		{
			++ChecksumErrors;
		}
	}

	const uint32 Now = Millis();
	if (bReceiving && Now - LastFrameMs > LostTimeoutMs)
	{
		// The module has been lost: the same baud rate is tried again first
		SelectBaud(BaudIndex);
	}
	else if (!bReceiving && Now - BaudSelectedMs > GetSearchTimeoutMs(SearchOrder[BaudIndex]))
	{
		SelectBaud((BaudIndex + 1) % SearchOrderSize);
	}
	return bNewFrame;
}

uint32 FSensor::GetBaud() const
{
	return GetBaudValue(SearchOrder[BaudIndex]);
}

void FSensor::SendCommand(ESensorCommand Command, uint8 Value)
{
	const FSensorCommand Bytes = MakeSensorCommand(Command, Value);
	Uart.Write(Bytes.Bytes, sizeof(Bytes.Bytes));
	++CommandsSent;
}
