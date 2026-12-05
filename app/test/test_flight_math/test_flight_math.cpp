#include <unity.h>

#include "flight_math.h"

void test_reference_pressure_is_zero_altitude()
{
	TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, standard_atmosphere_altitude_m(101250.0f));
}

void test_pressure_decreases_at_higher_altitude()
{
	const float ground_pressure_pa = 101250.0f;
	const float pressure_at_1000m_pa = pressure_for_altitude_above_ground_m(1000.0f, ground_pressure_pa);

	TEST_ASSERT_LESS_THAN_FLOAT(ground_pressure_pa, pressure_at_1000m_pa);
}

void test_altitude_pressure_conversion_round_trip()
{
	const float ground_pressure_pa = 100000.0f;
	const float target_altitude_m = 3000.0f;
	const float target_pressure_pa = pressure_for_altitude_above_ground_m(target_altitude_m, ground_pressure_pa);
	const float ground_altitude_m = standard_atmosphere_altitude_m(ground_pressure_pa);

	TEST_ASSERT_FLOAT_WITHIN(0.1f, target_altitude_m,
	                         standard_atmosphere_altitude_m(target_pressure_pa) - ground_altitude_m);
}

int main(int, char**)
{
	UNITY_BEGIN();
	RUN_TEST(test_reference_pressure_is_zero_altitude);
	RUN_TEST(test_pressure_decreases_at_higher_altitude);
	RUN_TEST(test_altitude_pressure_conversion_round_trip);
	return UNITY_END();
}
