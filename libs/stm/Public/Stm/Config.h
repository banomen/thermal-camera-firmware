#pragma once

#include <cstdint>

#if !defined(STM32F3)
#error "Stm: only STM32F3 (F303) is supported, check DEVICE in CMakeLists.txt"
#endif

namespace Stm
{

using int8 = std::int8_t;
using int16 = std::int16_t;
using int32 = std::int32_t;
using uint8 = std::uint8_t;
using uint16 = std::uint16_t;
using uint32 = std::uint32_t;

/**
 * Called on configuration errors (a crystal that does not start, pins without the requested function).
 * Stores the message in GLastFault, where the debugger can read it, and halts.
 */
[[noreturn]] void Fault(const char* Message);

extern const char* GLastFault;

}
