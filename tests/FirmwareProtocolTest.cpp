// Test of the firmware parts that do not touch the hardware: SensorProtocol and PcProtocol. Built for the PC.
// Also writes packets made by the firmware to a file that FirmwareCompatibilityTest of ThermalViewer reads back.

#include "PcProtocol.h"
#include "SensorProtocol.h"

#include <cstdio>
#include <cstring>
#include <vector>

using namespace Stm;

namespace
{

int32 GFailures = 0;

void Check(bool bCondition, const char* Description)
{
	if (!bCondition)
	{
		std::printf("FAIL: %s\n", Description);
		++GFailures;
	}
}

/** Same pattern as TestFrames.pixels() in ThermalViewer. */
int16 MakePixel(int32 Index)
{
	return static_cast<int16>(2000 + (Index * 7) % 1500 - (Index % 97 == 0 ? 500 : 0));
}

std::vector<uint8> MakeModuleFrame(int16 Ambient)
{
	std::vector<uint8> Bytes = { 0x5A, 0x5A, 0x02, 0x06 };
	auto PushWord = [&](uint16 Word)
	{
		Bytes.push_back(static_cast<uint8>(Word));
		Bytes.push_back(static_cast<uint8>(Word >> 8));
	};
	for (int32 Index = 0; Index < PixelCount; ++Index)
	{
		PushWord(static_cast<uint16>(MakePixel(Index)));
	}
	PushWord(static_cast<uint16>(Ambient));

	uint16 Sum = 0;
	for (size_t Index = 0; Index < Bytes.size(); Index += 2)
	{
		Sum = static_cast<uint16>(Sum + (Bytes[Index] | (Bytes[Index + 1] << 8)));
	}
	PushWord(Sum);
	return Bytes;
}

void TestSensorCommands()
{
	const uint8 Emissivity[4] = { 0xA5, 0x45, 0x5F, 0x49 };
	Check(std::memcmp(MakeSensorCommand(ESensorCommand::SetEmissivity, 95).Bytes, Emissivity, 4) == 0,
		  "emissivity command");
	const uint8 Save[4] = { 0xA5, 0x65, 0x01, 0x0B };
	Check(std::memcmp(MakeSensorCommand(ESensorCommand::SaveSettings, 1).Bytes, Save, 4) == 0, "save command");
}

void TestSensorParser()
{
	// Garbage, a damaged frame right after a stray 0x5A, an emissivity reply and a good frame
	std::vector<uint8> Stream = { 0x5A, 0x01, 0x5A };
	std::vector<uint8> Damaged = MakeModuleFrame(-150);
	Damaged[700] ^= 0x10;
	Stream.insert(Stream.end(), Damaged.begin(), Damaged.end());
	const uint8 EmissivityReply[] = { 0x5A, 0x5A, 0x5F, 0x13 };
	Stream.insert(Stream.end(), EmissivityReply, EmissivityReply + 4);
	std::vector<uint8> Good = MakeModuleFrame(-150);
	Stream.insert(Stream.end(), Good.begin(), Good.end());

	FSensorParser Parser;
	FThermalFrame Frame{};
	int32 Frames = 0;
	int32 ChecksumErrors = 0;
	int32 EmissivityReplies = 0;
	for (uint8 Byte : Stream)
	{
		switch (Parser.Feed(Byte, Frame))
		{
			case ESensorReply::Frame:
				++Frames;
				break;
			case ESensorReply::ChecksumError:
				++ChecksumErrors;
				break;
			case ESensorReply::Emissivity:
				++EmissivityReplies;
				break;
			default:
				break;
		}
	}

	Check(Frames == 1, "one valid module frame");
	Check(ChecksumErrors == 1, "one module checksum error");
	Check(EmissivityReplies == 1 && Parser.GetEmissivity() == 95, "emissivity reply");
	bool bPixelsMatch = true;
	for (int32 Index = 0; Index < PixelCount; ++Index)
	{
		bPixelsMatch = bPixelsMatch && Frame.Pixels[Index] == MakePixel(Index);
	}
	Check(bPixelsMatch, "module frame pixels");
	Check(Frame.Ambient == -150, "module frame ambient");

	// Emissivity 90% starts with three 0x5A bytes, like a frame header preceded by a stray byte
	const uint8 Reply90[] = { 0x5A, 0x5A, 0x5A, 0x0E };
	ESensorReply Last = ESensorReply::None;
	for (uint8 Byte : Reply90)
	{
		Last = Parser.Feed(Byte, Frame);
	}
	Check(Last == ESensorReply::Emissivity && Parser.GetEmissivity() == 90, "emissivity 90% reply");
}

void TestCommandParser()
{
	// Made by BoardProtocol of ThermalViewer, see BoardProtocolTest.commandsMatchFirmwareTestVectors
	const std::vector<uint8> Stream = { 0x00, 0xAA, 0xAA, 0x55, 0x83, 0x01, 0x00, 0x5F, 0x0E, 0x5E, // emissivity 95
										0xAA, 0x55, 0x80, 0x00, 0x00, 0xC6, 0xF8,                   // bad CRC
										0xAA, 0x55, 0x82, 0x01, 0x00, 0x04, 0x24, 0xC3 };           // 8 Hz

	FCommandParser Parser;
	std::vector<FPcCommand> Commands;
	FPcCommand Command{};
	for (uint8 Byte : Stream)
	{
		if (Parser.Feed(Byte, Command))
		{
			Commands.push_back(Command);
		}
	}

	Check(Commands.size() == 2, "two valid commands");
	if (Commands.size() == 2)
	{
		Check(Commands[0].Type == EPacketType::SetEmissivity && Commands[0].PayloadSize == 1 &&
				  Commands[0].Payload[0] == 95,
			  "set emissivity command");
		Check(Commands[1].Type == EPacketType::SetRefreshRate && Commands[1].Payload[0] == 4,
			  "set refresh rate command");
	}
}

void TestCrc()
{
	const char Text[] = "123456789";
	Check(Crc16(reinterpret_cast<const uint8*>(Text), 9) == 0x29B1, "CRC-16/CCITT-FALSE check value");
}

bool IsPatternFrame(const FThermalFrame& Frame, int16 Ambient)
{
	bool bMatch = Frame.Ambient == Ambient;
	for (int32 Index = 0; Index < PixelCount; ++Index)
	{
		bMatch = bMatch && Frame.Pixels[Index] == MakePixel(Index);
	}
	return bMatch;
}

/** Every bit of a module frame is inverted in turn; a good frame with another ambient temperature follows. */
void TestModuleFrameBitErrors()
{
	const std::vector<uint8> Source = MakeModuleFrame(-150);
	const std::vector<uint8> Next = MakeModuleFrame(2500);
	int32 Variants = 0;
	int32 Accepted = 0;
	int32 ChecksumErrors = 0;
	int32 FalseReplies = 0;
	int32 NextLost = 0;
	for (size_t Bit = 0; Bit < Source.size() * 8; ++Bit)
	{
		std::vector<uint8> Stream = Source;
		Stream[Bit / 8] ^= static_cast<uint8>(1u << (Bit % 8));
		Stream.insert(Stream.end(), Next.begin(), Next.end());

		FSensorParser Parser;
		FThermalFrame Frame{};
		bool bNextReceived = false;
		for (uint8 Byte : Stream)
		{
			const ESensorReply Reply = Parser.Feed(Byte, Frame);
			ChecksumErrors += Reply == ESensorReply::ChecksumError;
			FalseReplies += Reply == ESensorReply::Emissivity;
			if (Reply == ESensorReply::Frame)
			{
				IsPatternFrame(Frame, 2500) ? bNextReceived = true : ++Accepted;
			}
		}
		NextLost += !bNextReceived;
		++Variants;
	}
	std::printf("Module frame, one inverted bit: %d variants, %d accepted, %d checksum errors, %d false replies, "
				"next frame lost %d times\n",
				Variants, Accepted, ChecksumErrors, FalseReplies, NextLost);
	Check(Accepted == 0, "no module frame with an inverted bit is accepted");
	Check(NextLost == 0, "the frame after a damaged one is received");
}

/** The same for the commands of the PC; the same command without errors follows three times.
 * A wrong length makes the parser wait for up to 8 extra bytes, so it can take the next one or two commands with it. */
void TestCommandBitErrors()
{
	const std::vector<std::vector<uint8>> Sources = { { 0xAA, 0x55, 0x83, 0x01, 0x00, 0x5F, 0x0E, 0x5E },
													  { 0xAA, 0x55, 0x82, 0x01, 0x00, 0x04, 0x24, 0xC3 },
													  { 0xAA, 0x55, 0x80, 0x00, 0x00, 0xC6, 0xF7 } };
	int32 Variants = 0;
	int32 Accepted = 0;
	int32 NextLost = 0;
	int32 TwoLost = 0;
	int32 ThreeLost = 0;
	for (const std::vector<uint8>& Source : Sources)
	{
		for (size_t Bit = 0; Bit < Source.size() * 8; ++Bit)
		{
			std::vector<uint8> Damaged = Source;
			Damaged[Bit / 8] ^= static_cast<uint8>(1u << (Bit % 8));
			FCommandParser Parser;
			FPcCommand Command{};
			auto Feed = [&](const std::vector<uint8>& Bytes)
			{
				int32 Commands = 0;
				for (uint8 Byte : Bytes)
				{
					Commands += Parser.Feed(Byte, Command);
				}
				return Commands;
			};
			Accepted += Feed(Damaged);
			const bool bFirst = Feed(Source) == 1;
			const bool bSecond = Feed(Source) == 1;
			NextLost += !bFirst;
			const bool bThird = Feed(Source) == 1;
			TwoLost += !bFirst && !bSecond;
			ThreeLost += !bFirst && !bSecond && !bThird;
			++Variants;
		}
	}
	std::printf("PC command, one inverted bit: %d variants, %d accepted, next command lost %d times, two in a row %d, "
				"three %d\n",
				Variants, Accepted, NextLost, TwoLost, ThreeLost);
	Check(Accepted == 0, "no command with an inverted bit is accepted");
	Check(ThreeLost == 0, "at most two commands after a damaged one are lost");
}

/** The PC compares the CRC of Type..Payload with the received one: every inverted bit has to change the result. */
void TestPacketBitErrors()
{
	FThermalFrame Frame{};
	for (int32 Index = 0; Index < PixelCount; ++Index)
	{
		Frame.Pixels[Index] = MakePixel(Index);
	}
	uint8 Packet[MaxPacketSize];
	const int32 Size = MakeFramePacket(Frame, Packet);
	auto IsCrcValid = [&]
	{ return Crc16(Packet + 2, Size - 4) == static_cast<uint16>(Packet[Size - 2] | (Packet[Size - 1] << 8)); };
	Check(IsCrcValid(), "CRC of the source packet");
	int32 Variants = 0;
	int32 Undetected = 0;
	for (int32 Bit = 2 * 8; Bit < Size * 8; ++Bit)
	{
		Packet[Bit / 8] ^= static_cast<uint8>(1u << (Bit % 8));
		Undetected += IsCrcValid();
		Packet[Bit / 8] ^= static_cast<uint8>(1u << (Bit % 8));
		++Variants;
	}
	std::printf("Frame packet, one inverted bit: %d variants, %d undetected\n", Variants, Undetected);
	Check(Undetected == 0, "CRC detects every inverted bit of a frame packet");
}

void WritePackets(const char* Path)
{
	std::vector<uint8> Bytes;
	uint8 Packet[MaxPacketSize];

	FThermalFrame Frame{};
	for (int32 Index = 0; Index < PixelCount; ++Index)
	{
		Frame.Pixels[Index] = MakePixel(Index);
	}
	Frame.Ambient = -1234;
	Frame.Sequence = 42;
	Frame.TimestampMs = 987654;
	int32 Size = MakeFramePacket(Frame, Packet);
	Check(Size == MaxPacketSize, "frame packet size");
	Bytes.insert(Bytes.end(), Packet, Packet + Size);

	FBoardStatus Status{};
	Status.bSensorReceiving = true;
	Status.bStreaming = false;
	Status.Emissivity = 95;
	Status.SensorBaud = 460800;
	Status.FramesReceived = 100;
	Status.ChecksumErrors = 3;
	Status.FramesDropped = 5;
	Status.UptimeMs = 60000;
	Size = MakeStatusPacket(Status, Packet);
	Bytes.insert(Bytes.end(), Packet, Packet + Size);

	Size = MakeAckPacket(EPacketType::SetRefreshRate, EAckResult::InvalidPayload, Packet);
	Bytes.insert(Bytes.end(), Packet, Packet + Size);

	FILE* File = std::fopen(Path, "wb");
	Check(File != nullptr, "open output file");
	if (File)
	{
		std::fwrite(Bytes.data(), 1, Bytes.size(), File);
		std::fclose(File);
	}
}

}

int main(int ArgumentCount, char** Arguments)
{
	TestSensorCommands();
	TestSensorParser();
	TestCommandParser();
	TestCrc();
	TestModuleFrameBitErrors();
	TestCommandBitErrors();
	TestPacketBitErrors();
	WritePackets(ArgumentCount > 1 ? Arguments[1] : "firmware_packets.bin");

	std::printf(GFailures == 0 ? "All firmware protocol tests passed\n" : "%d check(s) failed\n", GFailures);
	return GFailures == 0 ? 0 : 1;
}
