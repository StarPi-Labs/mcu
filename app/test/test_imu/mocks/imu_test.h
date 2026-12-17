#pragma once

#include "arduino_test.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <limits>

#define IMU_CS 15
#define IMU_FIFO_ENABLE 0
#define IMU_CALIBRATION_TIME 5000

#define LSM6DSO32_32g 32
#define LSM6DSO32_2000dps 2000

namespace ImuTestFakes {
struct SensorState {
	int begin_result = 0;
	int read_id_result = 0;
	uint8_t id = 0x6C;
	int enable_x_result = 0;
	int enable_g_result = 0;
	int set_x_fs_result = 0;
	int set_g_fs_result = 0;
	int get_x_result = 0;
	int get_g_result = 0;
	std::array<int32_t, 3> accelerometer{1000, 0, 0};
	std::array<int32_t, 3> gyroscope{0, 0, 0};
	int begin_calls = 0;
	int read_id_calls = 0;
	int enable_x_calls = 0;
	int enable_g_calls = 0;
	int set_x_fs_calls = 0;
	int set_g_fs_calls = 0;
	int get_x_calls = 0;
	int get_g_calls = 0;
};

inline SensorState sensor;

inline void reset()
{
	ArduinoTest::reset_clock();
	sensor = {};
}
}

class SPIClass {};
inline SPIClass SPI2;

class LSM6DSO32Sensor {
public:
	LSM6DSO32Sensor(SPIClass*, int) {}

	int begin()
	{
		ImuTestFakes::sensor.begin_calls++;
		return ImuTestFakes::sensor.begin_result;
	}
	int ReadID(uint8_t* id)
	{
		ImuTestFakes::sensor.read_id_calls++;
		*id = ImuTestFakes::sensor.id;
		return ImuTestFakes::sensor.read_id_result;
	}
	int Enable_X()
	{
		ImuTestFakes::sensor.enable_x_calls++;
		return ImuTestFakes::sensor.enable_x_result;
	}
	int Enable_G()
	{
		ImuTestFakes::sensor.enable_g_calls++;
		return ImuTestFakes::sensor.enable_g_result;
	}
	int Set_X_FS(int)
	{
		ImuTestFakes::sensor.set_x_fs_calls++;
		return ImuTestFakes::sensor.set_x_fs_result;
	}
	int Set_G_FS(int)
	{
		ImuTestFakes::sensor.set_g_fs_calls++;
		return ImuTestFakes::sensor.set_g_fs_result;
	}
	int Get_X_Axes(int32_t* axes)
	{
		ImuTestFakes::sensor.get_x_calls++;
		if (ImuTestFakes::sensor.get_x_result == 0) {
			axes[0] = ImuTestFakes::sensor.accelerometer[0];
			axes[1] = ImuTestFakes::sensor.accelerometer[1];
			axes[2] = ImuTestFakes::sensor.accelerometer[2];
		}
		return ImuTestFakes::sensor.get_x_result;
	}
	int Get_G_Axes(int32_t* axes)
	{
		ImuTestFakes::sensor.get_g_calls++;
		if (ImuTestFakes::sensor.get_g_result == 0) {
			axes[0] = ImuTestFakes::sensor.gyroscope[0];
			axes[1] = ImuTestFakes::sensor.gyroscope[1];
			axes[2] = ImuTestFakes::sensor.gyroscope[2];
		}
		return ImuTestFakes::sensor.get_g_result;
	}
};

extern LSM6DSO32Sensor IMU;
void imu_reset_health_state();

enum SourceSubsystem { S_IMU };
enum MessageType { T_SYSLOG };
inline void log(SourceSubsystem, MessageType, const char*) {}
