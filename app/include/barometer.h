#pragma once

#ifdef BAROMETER_TEST
#include "arduino_test.h"
#else
#include <Arduino.h>
#endif


struct BaroData {
	uint32_t timestamp;
	float temperature; // degrees C
	float pressure;    // pascal
	float altitude;    // meters
	int error_status;
};


bool barometer_setup(void);
bool barometer_calibrate(unsigned int cal_time_ms);
void barometer_read(BaroData *sample1, BaroData *sample2);
bool is_baro_healthy_ground(float p1, float p2, float t1, float t2);
void barometer_set_ground_temp_c(float temp_c);
float compute_pressure_vega(float delta_altitude_vega, float ground_pressure);
