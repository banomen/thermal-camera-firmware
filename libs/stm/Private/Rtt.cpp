#include "Stm/Rtt.h"

#include "Stm/System.h"

#include <cstring>

namespace Stm
{

namespace
{

// Memory layout defined by SEGGER RTT; the PC finds the control block in RAM by its ID string
struct FRttBuffer
{
	const char* Name;
	uint8* Data;
	uint32 Size;
	volatile uint32 WriteOffset;
	volatile uint32 ReadOffset;
	uint32 Flags; ///< 0: skip data that does not fit, never block
};

struct FRttControlBlock
{
	char Id[16];
	int32 MaxUpBuffers;
	int32 MaxDownBuffers;
	FRttBuffer Up;   ///< Target -> PC
	FRttBuffer Down; ///< PC -> target
};

constexpr uint32 HostTimeoutMs = 1000;

uint8 GTxBuffer[FRtt::TxBufferSize];
uint8 GRxBuffer[FRtt::RxBufferSize];
uint32 GLastReadOffset = 0;
uint32 GLastHostActivityMs = 0;
bool GHostSeen = false;

/** The PC reads RAM at any moment: data must be in memory before the offset that publishes it. */
void MemoryBarrier()
{
	__asm volatile("dmb" ::: "memory");
}

int32 GetUsed(const FRttBuffer& Buffer)
{
	return static_cast<int32>((Buffer.WriteOffset + Buffer.Size - Buffer.ReadOffset) % Buffer.Size);
}

}

}

// The standard symbol name lets tools that read the ELF file locate the block without searching RAM
extern "C" Stm::FRttControlBlock _SEGGER_RTT;
Stm::FRttControlBlock _SEGGER_RTT;

namespace Stm
{

FRtt::FRtt()
{
	FRttControlBlock& Block = _SEGGER_RTT;
	Block.MaxUpBuffers = 1;
	Block.MaxDownBuffers = 1;
	Block.Up = { "Terminal", GTxBuffer, TxBufferSize, 0, 0, 0 };
	Block.Down = { "Terminal", GRxBuffer, RxBufferSize, 0, 0, 0 };

	// The ID goes last so the PC never sees a half-initialized block
	MemoryBarrier();
	const char Id[] = "SEGGER RTT";
	std::memcpy(Block.Id, Id, sizeof(Id));
	MemoryBarrier();
}

void FRtt::Update()
{
	const uint32 ReadOffset = _SEGGER_RTT.Up.ReadOffset;
	if (ReadOffset != GLastReadOffset)
	{
		GLastReadOffset = ReadOffset;
		GLastHostActivityMs = Millis();
		GHostSeen = true;
	}
}

bool FRtt::IsHostReading() const
{
	return GHostSeen && (GetUsed(_SEGGER_RTT.Up) == 0 || Millis() - GLastHostActivityMs < HostTimeoutMs);
}

int32 FRtt::Write(const uint8* Data, int32 Size)
{
	FRttBuffer& Up = _SEGGER_RTT.Up;
	const int32 Count = Size < GetTxFree() ? Size : GetTxFree();
	uint32 Offset = Up.WriteOffset;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		Up.Data[Offset] = Data[Index];
		Offset = Offset + 1 == Up.Size ? 0 : Offset + 1;
	}
	MemoryBarrier();
	Up.WriteOffset = Offset;
	return Count;
}

int32 FRtt::GetTxFree() const
{
	// One byte stays unused to tell a full buffer from an empty one
	return static_cast<int32>(_SEGGER_RTT.Up.Size) - 1 - GetUsed(_SEGGER_RTT.Up);
}

int32 FRtt::Read()
{
	FRttBuffer& Down = _SEGGER_RTT.Down;
	if (GetUsed(Down) == 0)
	{
		return -1;
	}
	const uint8 Byte = Down.Data[Down.ReadOffset];
	MemoryBarrier();
	Down.ReadOffset = Down.ReadOffset + 1 == Down.Size ? 0 : Down.ReadOffset + 1;

	GLastHostActivityMs = Millis();
	GHostSeen = true;
	return Byte;
}

}
