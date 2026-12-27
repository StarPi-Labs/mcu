#pragma once

#include "arduino_test.h"

#include <sys/time.h>
#include <time.h>
#include <cstring>
#include <string>
#include <vector>

typedef decltype(((struct timeval*)0)->tv_usec) suseconds_t;

#define SERIAL_8N1 1
#define GPS_MIN_SATELLITES 3
#define GPS_SERIAL_BUFFER_SIZE 1024
#define GPS_SERIAL_READ_TIMEOUT_MS 100
#define GPS_TX 17
#define GPS_RX 18

namespace GpsTestFakes {
inline int64_t now_us = 1700000000000000LL;
inline int tx_buffer_size = 0;
inline int baud = 0;
inline int mode = 0;
inline int rx_pin = 0;
inline int tx_pin = 0;
inline int begin_calls = 0;
inline int set_time_calls = 0;
inline std::string serial_data;

inline void reset()
{
	ArduinoTest::reset_clock();
	now_us = 1700000000000000LL;
	tx_buffer_size = 0;
	baud = 0;
	mode = 0;
	rx_pin = 0;
	tx_pin = 0;
	begin_calls = 0;
	set_time_calls = 0;
	serial_data.clear();
}
}

class HardwareSerial {
public:
	void setTxBufferSize(size_t size) { GpsTestFakes::tx_buffer_size = static_cast<int>(size); }
	void begin(int baud, int mode, int rx, int tx)
	{
		GpsTestFakes::begin_calls++;
		GpsTestFakes::baud = baud;
		GpsTestFakes::mode = mode;
		GpsTestFakes::rx_pin = rx;
		GpsTestFakes::tx_pin = tx;
	}
	int available() const { return static_cast<int>(GpsTestFakes::serial_data.size()); }
	char read()
	{
		if (GpsTestFakes::serial_data.empty()) return 0;
		char value = GpsTestFakes::serial_data.front();
		GpsTestFakes::serial_data.erase(0, 1);
		return value;
	}
};

inline HardwareSerial Serial2;

class TinyGPSInteger {
public:
	bool isUpdated() const { return updated_; }
	bool isValid() const { return valid_; }
	uint32_t value() const { return value_; }
	void set(uint32_t value, bool updated = true, bool valid = true)
	{
		value_ = value;
		updated_ = updated;
		valid_ = valid;
	}
private:
	uint32_t value_ = 0;
	bool updated_ = false;
	bool valid_ = false;
};

class TinyGPSDate {
public:
	bool isUpdated() const { return updated_; }
	bool isValid() const { return valid_; }
	int year() const { return year_; }
	int month() const { return month_; }
	int day() const { return day_; }
	void set(int year, int month, int day, bool updated = true, bool valid = true)
	{
		year_ = year;
		month_ = month;
		day_ = day;
		updated_ = updated;
		valid_ = valid;
	}
private:
	int year_ = 0;
	int month_ = 0;
	int day_ = 0;
	bool updated_ = false;
	bool valid_ = false;
};

class TinyGPSTime {
public:
	bool isUpdated() const { return updated_; }
	bool isValid() const { return valid_; }
	int hour() const { return hour_; }
	int minute() const { return minute_; }
	int second() const { return second_; }
	void set(int hour, int minute, int second, bool updated = true, bool valid = true)
	{
		hour_ = hour;
		minute_ = minute;
		second_ = second;
		updated_ = updated;
		valid_ = valid;
	}
private:
	int hour_ = 0;
	int minute_ = 0;
	int second_ = 0;
	bool updated_ = false;
	bool valid_ = false;
};

class TinyGPSLocation {
public:
	bool isUpdated() const { return updated_; }
	bool isValid() const { return valid_; }
	double lat() const { return lat_; }
	double lng() const { return lng_; }
	void set(double lat, double lng, bool updated = true, bool valid = true)
	{
		lat_ = lat;
		lng_ = lng;
		updated_ = updated;
		valid_ = valid;
	}
private:
	double lat_ = 0.0;
	double lng_ = 0.0;
	bool updated_ = false;
	bool valid_ = false;
};

class TinyGPSAltitude {
public:
	bool isUpdated() const { return updated_; }
	bool isValid() const { return valid_; }
	double meters() const { return meters_; }
	void set(double meters, bool updated = true, bool valid = true)
	{
		meters_ = meters;
		updated_ = updated;
		valid_ = valid;
	}
private:
	double meters_ = 0.0;
	bool updated_ = false;
	bool valid_ = false;
};

class TinyGPSSpeed {
public:
	bool isUpdated() const { return updated_; }
	bool isValid() const { return valid_; }
	double kmph() const { return kmph_; }
	void set(double kmph, bool updated = true, bool valid = true)
	{
		kmph_ = kmph;
		updated_ = updated;
		valid_ = valid;
	}
private:
	double kmph_ = 0.0;
	bool updated_ = false;
	bool valid_ = false;
};

class TinyGPSPlus {
public:
	TinyGPSInteger satellites;
	TinyGPSDate date;
	TinyGPSTime time;
	TinyGPSLocation location;
	TinyGPSAltitude altitude;
	TinyGPSSpeed speed;

	bool encode(char) { return true; }
};

extern TinyGPSPlus parser;

inline int gettimeofday(struct timeval* tv, void*)
{
	tv->tv_sec = static_cast<time_t>(GpsTestFakes::now_us / 1000000LL);
	tv->tv_usec = static_cast<decltype(tv->tv_usec)>(GpsTestFakes::now_us % 1000000LL);
	return 0;
}

inline int gps_test_settimeofday(const struct timeval* tv, const void*)
{
	GpsTestFakes::now_us =
	    static_cast<int64_t>(tv->tv_sec) * 1000000LL + tv->tv_usec;
	GpsTestFakes::set_time_calls++;
	return 0;
}

// Redirect calls made by gps.cpp in native tests without redeclaring the
// platform-provided settimeofday function, whose signature varies by host.
#define settimeofday gps_test_settimeofday

enum SourceSubsystem { S_GPS };
enum MessageType { T_SYSLOG };
inline void log(SourceSubsystem, MessageType, const char*) {}
