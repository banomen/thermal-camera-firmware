#pragma once

#include "ThermalFrame.h"

/*
 * Serial protocol of the GY-MCU90640 module ("GY_MCU9064 user manual v1.pdf").
 * Does not touch the hardware, so tests/FirmwareProtocolTest.cpp checks it on the PC.
 */

/** Module output: frame 0x5A 0x5A <length 1538> <768 pixels> <ambient> <sum>, all words little-endian. */
inline constexpr Stm::uint8 SensorHeaderByte = 0x5A;
inline constexpr Stm::int32 SensorFrameSize = 1544;
inline constexpr Stm::uint16 SensorFrameDataLength = 1538;

/** Module commands: A5 <code> <value> <8-bit sum of the previous bytes>. */
enum class ESensorCommand : Stm::uint8
{
	SetBaud = 0x15,         ///< Value: ESensorBaud. Applied after SaveSettings and a power cycle
	SetRefreshRate = 0x25,  ///< Value: 0 = 0.5 Hz, 1 = 1 Hz, 2 = 2 Hz, 3 = 4 Hz, 4 = 8 Hz. Same as SetBaud
	SetOutputMode = 0x35,   ///< Value: 1 = frames on request, 2 = frames continuously
	SetEmissivity = 0x45,   ///< Value: 1..100 percent, applied at once
	QueryEmissivity = 0x55, ///< Value: 1. Reply: 0x5A 0x5A <percent> <sum>
	SaveSettings = 0x65,    ///< Value: 1. Saves all the settings above to the module flash
};

inline constexpr Stm::uint8 MaxRefreshRateCode = 4;

/** Values of ESensorCommand::SetBaud. */
enum class ESensorBaud : Stm::uint8
{
	Baud9600 = 1,
	Baud115200 = 2,
	Baud460800 = 3,
};

Stm::uint32 GetBaudValue(ESensorBaud Baud);

struct FSensorCommand
{
	Stm::uint8 Bytes[4];
};

FSensorCommand MakeSensorCommand(ESensorCommand Command, Stm::uint8 Value);

enum class ESensorReply : Stm::uint8
{
	None,          ///< The message is not complete yet
	Frame,         ///< A frame with a correct checksum
	Emissivity,    ///< A reply to QueryEmissivity
	ChecksumError, ///< A frame damaged on the way
};

/** Collects the module output byte by byte and recognizes frames and emissivity replies. */
class FSensorParser
{
public:
	/** On ESensorReply::Frame the frame is copied into OutFrame. Sequence and TimestampMs are not touched. */
	ESensorReply Feed(Stm::uint8 Byte, FThermalFrame& OutFrame);

	/** Value from the last emissivity reply, percent; 0 until a reply arrives. */
	Stm::uint8 GetEmissivity() const { return Emissivity; }

	void Reset() { Count = 0; }

private:
	Stm::uint16 ReadWord(Stm::int32 Offset) const;

	Stm::uint8 Buffer[SensorFrameSize];
	Stm::int32 Count = 0;
	Stm::uint8 Emissivity = 0;
};
