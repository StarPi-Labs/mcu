#include <unity.h>

#include "imu_test.h"
#include "imu.h"

TwoWire I2C1;

namespace {
void reset_fakes()
{
	ImuTestFakes::reset();
}
}

void setUp() {}
void tearDown() {}

void test_setup_succeeds_with_valid_sensor()
{
	reset_fakes();

	TEST_ASSERT_TRUE(imu_setup());
	TEST_ASSERT_EQUAL_INT(1, ImuTestFakes::sensor.begin_calls);
	TEST_ASSERT_EQUAL_INT(1, ImuTestFakes::sensor.read_id_calls);
	TEST_ASSERT_EQUAL_INT(1, ImuTestFakes::sensor.enable_x_calls);
	TEST_ASSERT_EQUAL_INT(1, ImuTestFakes::sensor.enable_g_calls);
	TEST_ASSERT_EQUAL_INT(1, ImuTestFakes::sensor.set_x_fs_calls);
	TEST_ASSERT_EQUAL_INT(1, ImuTestFakes::sensor.set_g_fs_calls);
}

void test_setup_stops_when_begin_fails()
{
	reset_fakes();
	ImuTestFakes::sensor.begin_result = -1;

	TEST_ASSERT_FALSE(imu_setup());
	TEST_ASSERT_EQUAL_INT(1, ImuTestFakes::sensor.begin_calls);
	TEST_ASSERT_EQUAL_INT(0, ImuTestFakes::sensor.read_id_calls);
}

void test_setup_rejects_wrong_sensor_id()
{
	reset_fakes();
	ImuTestFakes::sensor.id = 0x00;

	TEST_ASSERT_TRUE(imu_setup());
	TEST_ASSERT_EQUAL_INT(1, ImuTestFakes::sensor.enable_x_calls);
}

void test_get_sample_rejects_null_output()
{
	reset_fakes();
	TEST_ASSERT_EQUAL_INT(-1, imu_get_sample(NULL));
	TEST_ASSERT_EQUAL_INT(0, ImuTestFakes::sensor.get_x_calls);
	TEST_ASSERT_EQUAL_INT(0, ImuTestFakes::sensor.get_g_calls);
}

void test_get_sample_reads_accelerometer_and_gyroscope()
{
	reset_fakes();
	ImuTestFakes::sensor.accelerometer = {1000, -200, 0};
	ImuTestFakes::sensor.gyroscope = {10, -20, 30};
	FIFO_Sample sample = {};

	TEST_ASSERT_EQUAL_INT(0, imu_get_sample(&sample));
	TEST_ASSERT_EQUAL_INT32(1000, sample.accelerometer[0]);
	TEST_ASSERT_EQUAL_INT32(-200, sample.accelerometer[1]);
	TEST_ASSERT_EQUAL_INT32(0, sample.accelerometer[2]);
	TEST_ASSERT_EQUAL_INT32(10, sample.gyroscope[0]);
	TEST_ASSERT_EQUAL_INT32(-20, sample.gyroscope[1]);
	TEST_ASSERT_EQUAL_INT32(30, sample.gyroscope[2]);
}

void test_get_sample_preserves_sensor_errors()
{
	reset_fakes();
	ImuTestFakes::sensor.get_g_result = 7;
	FIFO_Sample sample = {};

	TEST_ASSERT_EQUAL_INT(-1, imu_get_sample(&sample));
	TEST_ASSERT_EQUAL_INT(1, ImuTestFakes::sensor.get_x_calls);
	TEST_ASSERT_EQUAL_INT(1, ImuTestFakes::sensor.get_g_calls);
}

void test_calibration_rejects_null_outputs()
{
	reset_fakes();
	float g = 0.0f;

	TEST_ASSERT_FALSE(imu_calibrate(NULL, &g, &g, &g, 100));
	TEST_ASSERT_FALSE(imu_calibrate(&g, NULL, &g, &g, 100));
}

void test_calibration_uses_scripted_stationary_sample()
{
	reset_fakes();
	ImuTestFakes::sensor.accelerometer = {1000, 0, 0};
	ImuTestFakes::sensor.gyroscope = {100, -200, 50};
	float g = 0.0f;
	float gx = 0.0f, gy = 0.0f, gz = 0.0f;

	TEST_ASSERT_TRUE(imu_calibrate(&g, &gx, &gy, &gz, 30));
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 1.0f, g);
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 100.0f, gx);
	TEST_ASSERT_FLOAT_WITHIN(0.001f, -200.0f, gy);
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 50.0f, gz);
}

void test_calibration_rejects_large_gyro_bias()
{
	reset_fakes();
	ImuTestFakes::sensor.accelerometer = {1000, 0, 0};
	ImuTestFakes::sensor.gyroscope = {6000, 0, 0};
	float g = 0.0f;
	float gx = 0.0f, gy = 0.0f, gz = 0.0f;

	TEST_ASSERT_TRUE(imu_calibrate(&g, &gx, &gy, &gz, 30));
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, gx);
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, gy);
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, gz);
}

void test_health_rejects_ten_bad_readings()
{
	imu_reset_health_state();
	for (int i = 0; i < 9; i++) {
		TEST_ASSERT_TRUE(is_imu_healthy_ground(2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f));
	}
	TEST_ASSERT_FALSE(is_imu_healthy_ground(2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f));
}

void test_health_accepts_stationary_healthy_readings()
{
	imu_reset_health_state();
	const float axes[10] = {
		1.000f, 1.002f, 0.998f, 1.001f, 0.999f,
		1.000f, 1.003f, 0.997f, 1.001f, 0.999f
	};

	for (int i = 0; i < 10; i++) {
		TEST_ASSERT_TRUE(is_imu_healthy_ground(
		    axes[i], 0.001f * (i % 2), 0.001f * ((i + 1) % 2),
		    0.001f * i, -0.001f * i, 0.001f * (i % 3)));
	}
}

int main(int, char**)
{
	UNITY_BEGIN();
	RUN_TEST(test_setup_succeeds_with_valid_sensor);
	RUN_TEST(test_setup_stops_when_begin_fails);
	RUN_TEST(test_setup_rejects_wrong_sensor_id);
	RUN_TEST(test_get_sample_rejects_null_output);
	RUN_TEST(test_get_sample_reads_accelerometer_and_gyroscope);
	RUN_TEST(test_get_sample_preserves_sensor_errors);
	RUN_TEST(test_calibration_rejects_null_outputs);
	RUN_TEST(test_calibration_uses_scripted_stationary_sample);
	RUN_TEST(test_calibration_rejects_large_gyro_bias);
	RUN_TEST(test_health_rejects_ten_bad_readings);
	RUN_TEST(test_health_accepts_stationary_healthy_readings);
	return UNITY_END();
}
