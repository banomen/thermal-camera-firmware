#pragma once

#include "ThermalFrame.h"

/*
 * Binary protocol between the board and the PC. Packet, multi-byte fields are little-endian:
 *
 *   0xAA 0x55 | Type (1) | PayloadSize (2) | Payload | CRC-16/CCITT-FALSE of Type..Payload (2)
 *
 * The PC side is the thermal-viewer project (ru.rsreu.thermal.protocol.BoardProtocol): keep both in sync.
 * Does not touch the hardware, so tests/FirmwareProtocolTest.cpp checks it on the PC.
 */

inline constexpr Stm::uint8 PcSyncByte1 = 0xAA;
inline constexpr Stm::uint8 PcSyncByte2 = 0x55;
inline constexpr Stm::uint8 PcProtocolVersion = 1;

enum class EPacketType : Stm::uint8
{
	// Board -> PC
	Frame = 0x01,  ///< Sequence u32, TimestampMs u32, Ambient i16, Width u8, Height u8, Pixels i16[Width * Height]
	Status = 0x02, ///< See FBoardStatus
	Ack = 0x03,    ///< Command type u8, EAckResult u8

	// PC -> Board
	GetStatus = 0x80,          ///< No payload, the reply is a Status packet
	SetStreaming = 0x81,       ///< 0 or 1
	SetRefreshRate = 0x82,     ///< 0..4, see ESensorCommand::SetRefreshRate
	SetEmissivity = 0x83,      ///< 1..100 percent
	SaveSensorSettings = 0x84, ///< No payload
	SetSensorBaud = 0x85,      ///< ESensorBaud, applied after saving and a power cycle of the module
};

enum class EAckResult : Stm::uint8
{
	Ok = 0,
	InvalidPayload = 1,
	UnknownCommand = 2,
};

/**
 * Payload, in this order: ProtocolVersion u8, SensorReceiving u8, Streaming u8, Emissivity u8,
 * SensorBaud u32, FramesReceived u32, ChecksumErrors u32, FramesDropped u32, UptimeMs u32.
 */
struct FBoardStatus
{
	bool bSensorReceiving;
	bool bStreaming;
	Stm::uint8 Emissivity; ///< Percent, 0 if unknown
	Stm::uint32 SensorBaud;
	Stm::uint32 FramesReceived;
	Stm::uint32 ChecksumErrors;
	Stm::uint32 FramesDropped;
	Stm::uint32 UptimeMs;
};

inline constexpr Stm::int32 PacketHeaderSize = 5;
inline constexpr Stm::int32 PacketCrcSize = 2;
inline constexpr Stm::int32 FramePayloadSize = 12 + PixelCount * 2;
/** The frame packet is the largest one: 1555 bytes. */
inline constexpr Stm::int32 MaxPacketSize = PacketHeaderSize + FramePayloadSize + PacketCrcSize;

/** Each function writes a complete packet into Out, which holds MaxPacketSize bytes, and returns its size. */
Stm::int32 MakeFramePacket(const FThermalFrame& Frame, Stm::uint8* Out);
Stm::int32 MakeStatusPacket(const FBoardStatus& Status, Stm::uint8* Out);
Stm::int32 MakeAckPacket(EPacketType Command, EAckResult Result, Stm::uint8* Out);

/** CRC-16/CCITT-FALSE: polynomial 0x1021, initial value 0xFFFF. */
Stm::uint16 Crc16(const Stm::uint8* Data, Stm::int32 Size);

inline constexpr Stm::int32 MaxCommandPayloadSize = 8;

struct FPcCommand
{
	EPacketType Type;
	Stm::uint8 PayloadSize;
	Stm::uint8 Payload[MaxCommandPayloadSize];
};

/** Collects command packets from the PC byte by byte. Packets with a wrong CRC or too long are skipped. */
class FCommandParser
{
public:
	/** Returns true when OutCommand holds a complete command. */
	bool Feed(Stm::uint8 Byte, FPcCommand& OutCommand);

private:
	Stm::uint8 Buffer[PacketHeaderSize + MaxCommandPayloadSize + PacketCrcSize];
	Stm::int32 Count = 0;
};
