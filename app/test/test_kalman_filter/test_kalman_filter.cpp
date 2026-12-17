#include <unity.h>

#include "KalmanFilter.hpp"

TwoWire I2C1;

namespace {
void assert_vector3(float altitude, float velocity, float acceleration,
                    const Vector3f& state, float tolerance = 0.0001f)
{
	TEST_ASSERT_FLOAT_WITHIN(tolerance, altitude, state(0));
	TEST_ASSERT_FLOAT_WITHIN(tolerance, velocity, state(1));
	TEST_ASSERT_FLOAT_WITHIN(tolerance, acceleration, state(2));
}
}

void setUp() {}
void tearDown() {}

void test_initial_state_is_zero_and_sigma_constants_are_available()
{
	KalmanFilter filter;

	assert_vector3(0.0f, 0.0f, 0.0f, filter.getState());

	float sb, sc, sa, sf;
	filter.getSigmaConstants(sb, sc, sa, sf);
	TEST_ASSERT_FLOAT_WITHIN(0.0001f, 7.0f, sb);
	TEST_ASSERT_FLOAT_WITHIN(0.0001f, 7.0f, sc);
	TEST_ASSERT_FLOAT_WITHIN(0.0001f, 7.0f, sa);
	TEST_ASSERT_FLOAT_WITHIN(0.0001f, 7.0f, sf);

	float rb, rc, ra, rf;
	filter.getSigmaBarConstants(rb, rc, ra, rf);
	TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.5f, rb);
	TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.5f, rc);
	TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.5f, ra);
	TEST_ASSERT_FLOAT_WITHIN(0.0001f, 1.5f, rf);
}

void test_setG_changes_gravity_acceleration_input()
{
	KalmanFilter filter;
	filter.setG(9.80665f);

	filter.predict(9.80665f, 0.0f, false, true);
	assert_vector3(0.0f, 0.0f, 0.0f, filter.getState());

	filter.predict(13.80665f, 0.0f, false, true);
	Vector3f state = filter.getState();
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.392266f, state(1));
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.001961f, state(0));
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 2.22745f, state(2));
}

void test_update_moves_altitude_toward_measurement()
{
	KalmanFilter filter;

	filter.predict(1.0f, 0.0f, false, false);
	Vector3f before = filter.getState();
	filter.update(100.0f);
	Vector3f after = filter.getState();

	TEST_ASSERT_TRUE(after(0) > before(0));
	TEST_ASSERT_TRUE(after(0) < 100.0f);
}

void test_update_repeated_measurement_converges_toward_altitude()
{
	KalmanFilter filter;

	for (int i = 0; i < 100; i++) {
		filter.predict(9.80665f, 0.0f, false, true);
		filter.update(250.0f);
	}

	Vector3f state = filter.getState();
	TEST_ASSERT_FLOAT_WITHIN(30.0f, 250.0f, state(0));
}

void test_imu_failure_uses_constant_speed_model_and_still_updates()
{
	KalmanFilter filter;
	filter.setG(9.80665f);

	filter.predict(0.0f, 0.0f, false, false);
	filter.update(10.0f);

	Vector3f state = filter.getState();
	TEST_ASSERT_TRUE(state(0) >= 0.0f);
	TEST_ASSERT_FLOAT_WITHIN(0.0001f, 0.0f, state(2));
}

int main(int, char**)
{
	UNITY_BEGIN();
	RUN_TEST(test_initial_state_is_zero_and_sigma_constants_are_available);
	RUN_TEST(test_setG_changes_gravity_acceleration_input);
	RUN_TEST(test_update_moves_altitude_toward_measurement);
	RUN_TEST(test_update_repeated_measurement_converges_toward_altitude);
	RUN_TEST(test_imu_failure_uses_constant_speed_model_and_still_updates);
	return UNITY_END();
}
