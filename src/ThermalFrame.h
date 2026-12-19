#pragma once

#include "Stm/Config.h"

inline constexpr Stm::int32 FrameWidth = 32;
inline constexpr Stm::int32 FrameHeight = 24;
inline constexpr Stm::int32 PixelCount = FrameWidth * FrameHeight;

/** One picture of the MLX90640 sensor. */
struct FThermalFrame
{
	/**
	 * Temperatures in hundredths of a degree Celsius (2537 = 25.37 °C), row by row in the sensor output order:
	 * (Col 1, Row 1), (Col 2, Row 1) ... (Col 32, Row 24).
	 */
	Stm::int16 Pixels[PixelCount];
	/** Temperature of the sensor itself, hundredths of a degree Celsius. */
	Stm::int16 Ambient;
	/** Number of the frame since power-on. */
	Stm::uint32 Sequence;
	/** Time of arrival, milliseconds since power-on. */
	Stm::uint32 TimestampMs;
};
