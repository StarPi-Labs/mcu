#include <unity.h>

#include "gps_test.h"
#include "gps.h"

TwoWire I2C1;

namespace {
void reset_fakes()
{
	GpsTestFakes::reset();
	parser.satellites.set(0, false, false);
	parser.date.set(0, 0, 0, false, false);
	parser.time.set(0, 0, 0, false, false);
	parser.location.set(0.0, 0.0, false, false);
	parser.altitude.set(0.0, false, false);
	parser.speed.set(0.0, false, false);
}

void feed_one_byte()
{
	GpsTestFakes::serial_data = "x";
}
}

void setUp() {}
void tearDown() {}

void test_gps_setup_configures_serial2()
{
	reset_fakes();

	gps_setup();

	TEST_ASSERT_EQUAL_INT(1, GpsTestFakes::begin_calls);
	TEST_ASSERT_EQUAL_INT(1024, GpsTestFakes::tx_buffer_size);
	TEST_ASSERT_EQUAL_INT(9600, GpsTestFakes::baud);
	TEST_ASSERT_EQUAL_INT(SERIAL_8N1, GpsTestFakes::mode);
	TEST_ASSERT_EQUAL_INT(18, GpsTestFakes::rx_pin);
	TEST_ASSERT_EQUAL_INT(17, GpsTestFakes::tx_pin);
}

void test_gps_update_preserves_data_without_serial_data()
{
	reset_fakes();
	GPSData data = {123, 10.0, 20.0, 30.0f, 40.0f, 4};

	gps_update(&data);

	TEST_ASSERT_EQUAL_UINT64(123, data.unix_time);
	TEST_ASSERT_FLOAT_WITHIN(0.000001f, 10.0f, static_cast<float>(data.lat));
	TEST_ASSERT_FLOAT_WITHIN(0.000001f, 20.0f, static_cast<float>(data.lon));
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 30.0f, data.alt);
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 40.0f, data.kmh);
	TEST_ASSERT_EQUAL_UINT8(4, data.num_sat);
}

void test_gps_update_accepts_null_data_after_read()
{
	reset_fakes();
	feed_one_byte();
	gps_update(NULL);
	TEST_ASSERT_TRUE(GpsTestFakes::serial_data.empty());
}

void test_gps_update_tracks_satellites_below_lock()
{
	reset_fakes();
	feed_one_byte();
	parser.satellites.set(2);
	parser.location.set(-33.1, 151.2);
	parser.altitude.set(100.5);
	parser.speed.set(80.25);
	GPSData data = {};

	gps_update(&data);

	TEST_ASSERT_EQUAL_UINT8(2, data.num_sat);
	TEST_ASSERT_FLOAT_WITHIN(0.000001f, 0.0f, static_cast<float>(data.lat));
	TEST_ASSERT_FLOAT_WITHIN(0.000001f, 0.0f, static_cast<float>(data.lon));
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, data.alt);
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 0.0f, data.kmh);
}

void test_gps_update_updates_locked_position_values()
{
	reset_fakes();
	feed_one_byte();
	parser.satellites.set(8);
	parser.location.set(-33.8688, 151.2093);
	parser.altitude.set(12.75);
	parser.speed.set(72.5);
	GPSData data = {};

	gps_update(&data);

	TEST_ASSERT_EQUAL_UINT8(8, data.num_sat);
	TEST_ASSERT_FLOAT_WITHIN(0.000001f, -33.8688f, static_cast<float>(data.lat));
	TEST_ASSERT_FLOAT_WITHIN(0.000001f, 151.2093f, static_cast<float>(data.lon));
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 12.75f, data.alt);
	TEST_ASSERT_FLOAT_WITHIN(0.001f, 72.5f, data.kmh);
}

void test_gps_update_updates_valid_unix_time()
{
	reset_fakes();
	feed_one_byte();
	parser.date.set(2024, 3, 14);
	parser.time.set(12, 30, 45);
	GpsTestFakes::now_us =
	    static_cast<int64_t>(1700000000) * 1000000LL + 500000LL;
	GPSData data = {};

	gps_update(&data);

	struct tm expected = {};
	expected.tm_sec = 45;
	expected.tm_min = 30;
	expected.tm_hour = 12;
	expected.tm_mday = 14;
	expected.tm_mon = 2;
	expected.tm_year = 2024 - 1900;
	const time_t expected_time = mktime(&expected);

	TEST_ASSERT_EQUAL_UINT64(static_cast<uint64_t>(expected_time), data.unix_time);
	TEST_ASSERT_EQUAL_INT(1, GpsTestFakes::set_time_calls);
}

int main(int, char**)
{
	UNITY_BEGIN();
	RUN_TEST(test_gps_setup_configures_serial2);
	RUN_TEST(test_gps_update_preserves_data_without_serial_data);
	RUN_TEST(test_gps_update_accepts_null_data_after_read);
	RUN_TEST(test_gps_update_tracks_satellites_below_lock);
	RUN_TEST(test_gps_update_updates_locked_position_values);
	RUN_TEST(test_gps_update_updates_valid_unix_time);
	return UNITY_END();
}
