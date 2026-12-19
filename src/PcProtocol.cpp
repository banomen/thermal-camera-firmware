#include "PcProtocol.h"

using namespace Stm;

namespace
{

/** Appends little-endian values to a packet. */
struct FPacketWriter
{
	uint8* Out;
	int32 Size = 0;

	void U8(uint8 Value) { Out[Size++] = Value; }

	void U16(uint16 Value)
	{
		U8(static_cast<uint8>(Value));
		U8(static_cast<uint8>(Value >> 8));
	}

	void U32(uint32 Value)
	{
		U16(static_cast<uint16>(Value));
		U16(static_cast<uint16>(Value >> 16));
	}

	void Begin(EPacketType Type, int32 PayloadSize)
	{
		U8(PcSyncByte1);
		U8(PcSyncByte2);
		U8(static_cast<uint8>(Type));
		U16(static_cast<uint16>(PayloadSize));
	}

	/** Appends the CRC of everything after the sync bytes and returns the packet size. */
	int32 Finish()
	{
		U16(Crc16(Out + 2, Size - 2));
		return Size;
	}
};

}

uint16 Crc16(const uint8* Data, int32 Size)
{
	uint16 Crc = 0xFFFF;
	for (int32 Index = 0; Index < Size; ++Index)
	{
		Crc = static_cast<uint16>(Crc ^ (Data[Index] << 8));
		for (int32 Bit = 0; Bit < 8; ++Bit)
		{
			Crc = static_cast<uint16>((Crc & 0x8000u) ? (Crc << 1) ^ 0x1021u : Crc << 1);
		}
	}
	return Crc;
}

int32 MakeFramePacket(const FThermalFrame& Frame, uint8* Out)
{
	FPacketWriter Packet{ Out };
	Packet.Begin(EPacketType::Frame, FramePayloadSize);
	Packet.U32(Frame.Sequence);
	Packet.U32(Frame.TimestampMs);
	Packet.U16(static_cast<uint16>(Frame.Ambient));
	Packet.U8(FrameWidth);
	Packet.U8(FrameHeight);
	for (int16 Pixel : Frame.Pixels)
	{
		Packet.U16(static_cast<uint16>(Pixel));
	}
	return Packet.Finish();
}

int32 MakeStatusPacket(const FBoardStatus& Status, uint8* Out)
{
	FPacketWriter Packet{ Out };
	Packet.Begin(EPacketType::Status, 24);
	Packet.U8(PcProtocolVersion);
	Packet.U8(Status.bSensorReceiving ? 1 : 0);
	Packet.U8(Status.bStreaming ? 1 : 0);
	Packet.U8(Status.Emissivity);
	Packet.U32(Status.SensorBaud);
	Packet.U32(Status.FramesReceived);
	Packet.U32(Status.ChecksumErrors);
	Packet.U32(Status.FramesDropped);
	Packet.U32(Status.UptimeMs);
	return Packet.Finish();
}

int32 MakeAckPacket(EPacketType Command, EAckResult Result, uint8* Out)
{
	FPacketWriter Packet{ Out };
	Packet.Begin(EPacketType::Ack, 2);
	Packet.U8(static_cast<uint8>(Command));
	Packet.U8(static_cast<uint8>(Result));
	return Packet.Finish();
}

bool FCommandParser::Feed(uint8 Byte, FPcCommand& OutCommand)
{
	// Bytes 0 and 1: sync 0xAA 0x55. "0xAA 0xAA 0x55" is still a valid start
	if ((Count == 0 && Byte != PcSyncByte1) || (Count == 1 && Byte != PcSyncByte2))
	{
		Count = Byte == PcSyncByte1 ? 1 : 0;
		return false;
	}
	Buffer[Count++] = Byte;
	if (Count < PacketHeaderSize)
	{
		return false;
	}

	// Bytes 3 and 4: payload size
	const int32 PayloadSize = Buffer[3] | (Buffer[4] << 8);
	if (PayloadSize > MaxCommandPayloadSize)
	{
		Count = 0;
		return false;
	}
	const int32 CrcOffset = PacketHeaderSize + PayloadSize;
	if (Count < CrcOffset + PacketCrcSize)
	{
		return false;
	}

	// The whole packet is here
	Count = 0;
	const auto Crc = static_cast<uint16>(Buffer[CrcOffset] | (Buffer[CrcOffset + 1] << 8));
	if (Crc != Crc16(&Buffer[2], CrcOffset - 2))
	{
		return false;
	}
	OutCommand.Type = static_cast<EPacketType>(Buffer[2]);
	OutCommand.PayloadSize = static_cast<uint8>(PayloadSize);
	for (int32 Index = 0; Index < PayloadSize; ++Index)
	{
		OutCommand.Payload[Index] = Buffer[PacketHeaderSize + Index];
	}
	return true;
}
