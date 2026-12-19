#pragma once

#include "Stm/Pins.h"
#include "Stm/System.h"

/** Pinout of the thermal imaging subsystem board (RGSHA.405949.001, STM32F303CBT6). */
namespace Board
{

#if defined(STM32F303VC)
// STM32F3DISCOVERY for debugging without the target board: no crystal, 8 MHz from the ST-LINK MCO
inline constexpr Stm::EClockSource ClockSource = Stm::EClockSource::HseBypass;
inline constexpr Stm::uint8 HseMhz = 8;

/** Ring of eight LEDs, clockwise from LD3. One half shows the PC, the other the module; red ones show errors. */
namespace Leds
{
inline constexpr Stm::FPin PcError = Stm::PE9;        ///< LD3, red
inline constexpr Stm::FPin PcCommand = Stm::PE10;     ///< LD5, orange
inline constexpr Stm::FPin PcFrames = Stm::PE11;      ///< LD7, green
inline constexpr Stm::FPin PcChannel = Stm::PE12;     ///< LD9, blue
inline constexpr Stm::FPin SensorError = Stm::PE13;   ///< LD10, red
inline constexpr Stm::FPin SensorCommand = Stm::PE14; ///< LD8, orange
inline constexpr Stm::FPin SensorFrames = Stm::PE15;  ///< LD6, green
inline constexpr Stm::FPin SensorAnswers = Stm::PE8;  ///< LD4, blue
inline constexpr Stm::FPin Ring[] = { PcError,     PcCommand,     PcFrames,     PcChannel,
									  SensorError, SensorCommand, SensorFrames, SensorAnswers };
}
#else
inline constexpr Stm::EClockSource ClockSource = Stm::EClockSource::Hse;
inline constexpr Stm::uint8 HseMhz = 16;   ///< Crystal ZQ1
inline constexpr Stm::FPin Led = Stm::PB6; ///< LED1, lit when high
#endif

inline constexpr Stm::FPin SensorTx = Stm::PA9;  ///< USART1 TX -> GY-MCU90640 RX
inline constexpr Stm::FPin SensorRx = Stm::PA10; ///< USART1 RX <- GY-MCU90640 TX

// USB USER connector: PA11 (D-), PA12 (D+), used by Stm::FUsbSerial
// Connector X3 to other robot modules, reserved for SPI2: PB13 (SCK), PB14 (MISO), PB15 (MOSI), PB3 (CS)

}
