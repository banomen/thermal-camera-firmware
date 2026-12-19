#pragma once

#include "Stm/Config.h"

namespace Stm
{

enum class EPort : uint8
{
	A,
	B,
	C,
	D,
	E,
	F,
};

/** Pin of the MCU: port and number, e.g. PB6 is { EPort::B, 6 }. */
struct FPin
{
	EPort Port;
	uint8 Index;

	constexpr bool operator==(const FPin& Other) const { return Port == Other.Port && Index == Other.Index; }
	constexpr bool operator!=(const FPin& Other) const { return !(*this == Other); }
	constexpr uint16 GetMask() const { return static_cast<uint16>(1u << Index); }
};

// PA0 ... PF15
#define STM_DEFINE_PORT_PINS(X)                                                                                        \
	inline constexpr FPin P##X##0 { EPort::X, 0 }, P##X##1 { EPort::X, 1 }, P##X##2 { EPort::X, 2 },                   \
		P##X##3 { EPort::X, 3 }, P##X##4 { EPort::X, 4 }, P##X##5 { EPort::X, 5 }, P##X##6 { EPort::X, 6 },            \
		P##X##7 { EPort::X, 7 }, P##X##8 { EPort::X, 8 }, P##X##9 { EPort::X, 9 }, P##X##10 { EPort::X, 10 },          \
		P##X##11 { EPort::X, 11 }, P##X##12 { EPort::X, 12 }, P##X##13 { EPort::X, 13 }, P##X##14 { EPort::X, 14 },    \
		P##X##15 { EPort::X, 15 };

STM_DEFINE_PORT_PINS(A)
STM_DEFINE_PORT_PINS(B)
STM_DEFINE_PORT_PINS(C)
STM_DEFINE_PORT_PINS(D)
STM_DEFINE_PORT_PINS(E)
STM_DEFINE_PORT_PINS(F)

#undef STM_DEFINE_PORT_PINS

}
