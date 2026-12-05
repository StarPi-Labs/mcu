#pragma once

#include "arduino_test.h"

namespace BarometerTestFakes {
struct SensorState {
	bool begin_result = true;
	int read_status = 0;
	float pressure_pa = 101250.0f;
	float temperature_c = 20.0f;
	int begin_calls = 0;
	int reset_calls = 0;
	int read_calls = 0;
};

inline SensorState sensor1;
inline SensorState sensor2;

inline SensorState& sensor(uint8_t address)
{
	return address == 0x77 ? sensor1 : sensor2;
}

inline void reset()
{
	ArduinoTest::reset_clock();
	sensor1 = {};
	sensor2 = {};
}
}

constexpr uint8_t OSR_ULTRA_HIGH = 12;

class MS5611 {
public:
	MS5611(uint8_t address, TwoWire*) : address_(address) {}

	bool begin()
	{
		auto& state = BarometerTestFakes::sensor(address_);
		state.begin_calls++;
		return state.begin_result;
	}
	void reset() { BarometerTestFakes::sensor(address_).reset_calls++; }
	int read(uint8_t)
	{
		auto& state = BarometerTestFakes::sensor(address_);
		state.read_calls++;
		return state.read_status;
	}
	float getPressurePascal() const { return BarometerTestFakes::sensor(address_).pressure_pa; }
	float getTemperature() const { return BarometerTestFakes::sensor(address_).temperature_c; }

private:
	uint8_t address_;
};

enum SourceSubsystem { S_BARO };
enum MessageType { T_SYSLOG, T_PRESSURE, T_TEMPERATURE };

inline void log(SourceSubsystem, MessageType, const char*) {}
inline void log(SourceSubsystem, MessageType, float, float) {}

#define BARO_OSR 12
#define TO_STR(value) #value
#define TO_XSTR(value) TO_STR(value)

