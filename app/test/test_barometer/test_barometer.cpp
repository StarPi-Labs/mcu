#include <unity.h>

#include "barometer_test.h"
#include "barometer.h"

TwoWire I2C1;

extern float ground_pressure_pa_1;
extern float ground_pressure_pa_2;
extern float ground_temperature_k;
float isa_altitude(float air_pressure);

void setUp() {}
void tearDown() {}

namespace {
void reset_fakes()
{
	BarometerTestFakes::reset();
}
}

void test_setup_stops_when_first_sensor_is_missing()
{
	reset_fakes();
	BarometerTestFakes::sensor1.begin_result = false;

	TEST_ASSERT_FALSE(barometer_setup());
	TEST_ASSERT_EQUAL_INT(1, BarometerTestFakes::sensor1.begin_calls);
	TEST_ASSERT_EQUAL_INT(0, BarometerTestFakes::sensor2.begin_calls);
}

void test_reference_pressure_is_zero_altitude()
{
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, isa_altitude(101250.0f));
}

void test_pressure_decreases_at_higher_altitude()
{
	const float ground_pressure_pa = 101250.0f;
	const float pressure_at_1000m_pa = compute_pressure_vega(1000.0f, ground_pressure_pa);

	TEST_ASSERT_LESS_THAN_FLOAT(ground_pressure_pa, pressure_at_1000m_pa);
}

void test_altitude_pressure_conversion_round_trip()
{
	const float ground_pressure_pa = 100000.0f;
	const float target_altitude_m = 3000.0f;
	const float target_pressure_pa = compute_pressure_vega(target_altitude_m, ground_pressure_pa);

	TEST_ASSERT_FLOAT_WITHIN(0.1f, target_altitude_m,
	                         isa_altitude(target_pressure_pa) - isa_altitude(ground_pressure_pa));
}

void test_setup_resets_and_settles_both_real_source_sensors()
{
	reset_fakes();

	TEST_ASSERT_TRUE(barometer_setup());
	TEST_ASSERT_EQUAL_INT(1, BarometerTestFakes::sensor1.reset_calls);
	TEST_ASSERT_EQUAL_INT(1, BarometerTestFakes::sensor2.reset_calls);
	TEST_ASSERT_EQUAL_INT(200, BarometerTestFakes::sensor1.read_calls);
	TEST_ASSERT_EQUAL_INT(200, BarometerTestFakes::sensor2.read_calls);
}

void test_calibration_and_read_use_scripted_sensor_values()
{
	reset_fakes();
	BarometerTestFakes::sensor1.pressure_pa = 100000.0f;
	BarometerTestFakes::sensor1.temperature_c = 20.0f;
	BarometerTestFakes::sensor2.pressure_pa = 99900.0f;
	BarometerTestFakes::sensor2.temperature_c = 24.0f;

	TEST_ASSERT_TRUE(barometer_calibrate(20));
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 100000.0f, ground_pressure_pa_1);
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 99900.0f, ground_pressure_pa_2);
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 295.15f, ground_temperature_k);

	BaroData sample1 = {};
	BaroData sample2 = {};
	barometer_read(&sample1, &sample2);
	TEST_ASSERT_EQUAL_INT(0, sample1.error_status);
	TEST_ASSERT_EQUAL_INT(0, sample2.error_status);
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, sample1.altitude);
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, sample2.altitude);
}

void test_read_preserves_sensor_errors()
{
	reset_fakes();
	BarometerTestFakes::sensor1.read_status = 7;
	BarometerTestFakes::sensor2.pressure_pa = 100123.0f;
	BarometerTestFakes::sensor2.temperature_c = 25.0f;
	BaroData sample1 = {};
	BaroData sample2 = {};

	barometer_read(&sample1, &sample2);
	TEST_ASSERT_EQUAL_INT(7, sample1.error_status);
	TEST_ASSERT_EQUAL_INT(0, sample2.error_status);
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 100123.0f, sample2.pressure);
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 25.0f, sample2.temperature);
}

void test_health_rejects_ten_bad_readings()
{
	for (int i = 0; i < 9; i++) {
		TEST_ASSERT_TRUE(is_baro_healthy_ground(90000.0f, 90000.0f, 20.0f, 20.0f));
	}
	TEST_ASSERT_FALSE(is_baro_healthy_ground(90000.0f, 90000.0f, 20.0f, 20.0f));
}

int main(int, char**)
{
	UNITY_BEGIN();
	RUN_TEST(test_reference_pressure_is_zero_altitude);
	RUN_TEST(test_pressure_decreases_at_higher_altitude);
	RUN_TEST(test_altitude_pressure_conversion_round_trip);
	RUN_TEST(test_setup_stops_when_first_sensor_is_missing);
	RUN_TEST(test_setup_resets_and_settles_both_real_source_sensors);
	RUN_TEST(test_calibration_and_read_use_scripted_sensor_values);
	RUN_TEST(test_read_preserves_sensor_errors);
	RUN_TEST(test_health_rejects_ten_bad_readings);
	return UNITY_END();
}
