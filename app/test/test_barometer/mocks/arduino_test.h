#pragma once

#include <cmath>
#include <cstdint>
#include <limits>

// Minimal Arduino compatibility layer for host tests. Add only APIs that the
// production header/source under test actually needs.
class TwoWire {};

namespace ArduinoTest {
inline uint64_t now_ms = 0;

inline void reset_clock()
{
	now_ms = 0;
}
}

inline uint64_t millis()
{
	return ArduinoTest::now_ms;
}

inline void delay(uint32_t duration_ms)
{
	ArduinoTest::now_ms += duration_ms;
}

using std::abs;
