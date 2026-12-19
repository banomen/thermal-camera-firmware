#include "SensorProtocol.h"

using namespace Stm;

uint32 GetBaudValue(ESensorBaud Baud)
{
	switch (Baud)
	{
		case ESensorBaud::Baud9600:
			return 9600;
		case ESensorBaud::Baud460800:
			return 460800;
		default:
			return 115200;
	}
}

FSensorCommand MakeSensorCommand(ESensorCommand Command, uint8 Value)
{
	constexpr uint8 CommandHeaderByte = 0xA5;
	const auto Code = static_cast<uint8>(Command);
	return { { CommandHeaderByte, Code, Value, static_cast<uint8>(CommandHeaderByte + Code + Value) } };
}

uint16 FSensorParser::ReadWord(int32 Offset) const
{
	return static_cast<uint16>(Buffer[Offset] | (Buffer[Offset + 1] << 8));
}

ESensorReply FSensorParser::Feed(uint8 Byte, FThermalFrame& OutFrame)
{
	Buffer[Count++] = Byte;

	// Bytes 0 and 1: header 0x5A 0x5A
	if (Count <= 2)
	{
		if (Byte != SensorHeaderByte)
		{
			Count = 0;
		}
		return ESensorReply::None;
	}

	// Bytes 2 and 3: the data length of a frame, or the value and the sum of an emissivity reply
	if (Count == 4)
	{
		if (ReadWord(2) == SensorFrameDataLength)
		{
			return ESensorReply::None;
		}
		if (Buffer[3] == static_cast<uint8>(SensorHeaderByte + SensorHeaderByte + Buffer[2]))
		{
			Count = 0;
			Emissivity = Buffer[2];
			return ESensorReply::Emissivity;
		}
		// Neither: the header may start one byte later ("0x5A 0x5A 0x5A 0x02 0x06 ..."), so the last three bytes are
		// parsed again. Feed() writes Buffer[0..2] while reading Buffer[1..3], so nothing is overwritten too early
		Count = 0;
		for (int32 Index = 1; Index < 4; ++Index)
		{
			Feed(Buffer[Index], OutFrame);
		}
		return ESensorReply::None;
	}

	if (Count < SensorFrameSize)
	{
		return ESensorReply::None;
	}

	// The whole frame is here: the last word is the sum of all the words before it
	Count = 0;
	uint16 Sum = 0;
	for (int32 Offset = 0; Offset < SensorFrameSize - 2; Offset += 2)
	{
		Sum = static_cast<uint16>(Sum + ReadWord(Offset));
	}
	if (Sum != ReadWord(SensorFrameSize - 2))
	{
		return ESensorReply::ChecksumError;
	}

	for (int32 Index = 0; Index < PixelCount; ++Index)
	{
		OutFrame.Pixels[Index] = static_cast<int16>(ReadWord(4 + Index * 2));
	}
	OutFrame.Ambient = static_cast<int16>(ReadWord(4 + PixelCount * 2));
	return ESensorReply::Frame;
}
