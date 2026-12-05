#pragma once

// Pure flight calculations: these must not depend on Arduino or hardware so
// they can be exercised by the host-native unit-test target.

/// Returns altitude above mean sea level, in metres, using the project's
/// standard-atmosphere model.
float standard_atmosphere_altitude_m(float pressure_pa);

/// Returns the pressure (Pa) that corresponds to target_altitude_m metres
/// above ground, given the measured ground pressure in Pa.
float pressure_for_altitude_above_ground_m(float target_altitude_m, float ground_pressure_pa);
