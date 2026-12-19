#include "PcLink.h"

using namespace Stm;

FPcLink::FPcLink()
	: Usb("ROOT", "Thermal imaging subsystem")
{
}

void FPcLink::Update()
{
	Usb.Update();
	Rtt.Update();
}

EPcChannel FPcLink::GetChannel() const
{
	if (Usb.IsHostOpen())
	{
		return EPcChannel::Usb;
	}
	return Rtt.IsHostReading() ? EPcChannel::StLink : EPcChannel::None;
}

bool FPcLink::Send(int32 Size)
{
	if (Usb.IsHostOpen())
	{
		return Usb.GetTxFree() >= Size && Usb.Write(Packet, Size) == Size;
	}
	if (Rtt.IsHostReading())
	{
		return Rtt.GetTxFree() >= Size && Rtt.Write(Packet, Size) == Size;
	}
	return false;
}

bool FPcLink::SendFrame(const FThermalFrame& Frame)
{
	if (!IsConnected())
	{
		return false;
	}
	if (!Send(MakeFramePacket(Frame, Packet)))
	{
		++FramesDropped;
		return false;
	}
	++FramesSent;
	return true;
}

void FPcLink::SendStatus(const FBoardStatus& Status)
{
	Send(MakeStatusPacket(Status, Packet));
}

void FPcLink::SendAck(EPacketType Command, EAckResult Result)
{
	Send(MakeAckPacket(Command, Result, Packet));
}

bool FPcLink::ReadCommand(FPcCommand& OutCommand)
{
	// Commands are taken from the same channel the packets go to
	int32 Byte;
	while ((Byte = Usb.IsHostOpen() ? Usb.Read() : Rtt.Read()) >= 0)
	{
		if (Parser.Feed(static_cast<uint8>(Byte), OutCommand))
		{
			return true;
		}
	}
	return false;
}
