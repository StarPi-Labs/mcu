#include <cmath>

#include "flight_math.h"

float standard_atmosphere_altitude_m(float pressure_pa)
{
	constexpr float ground_reference_temperature_k = 15.0f + 273.15f;
	constexpr float ground_reference_pressure_pa = 101250.0f;
	constexpr float lapse_rate_k_per_m = -0.0065f;
	constexpr float molar_mass_kg_per_mol = 0.0289644f;
	constexpr float gas_constant = 8.31432f;
	constexpr float gravity_m_per_s2 = 9.80665f;

	const float exponent = -(gas_constant * lapse_rate_k_per_m) / (gravity_m_per_s2 * molar_mass_kg_per_mol);
	const float temperature_rise = ground_reference_temperature_k / lapse_rate_k_per_m;
	const float pressure_ratio = pressure_pa / ground_reference_pressure_pa;
	return temperature_rise * (std::pow(pressure_ratio, exponent) - 1.0f);
}

float pressure_for_altitude_above_ground_m(float target_altitude_m, float ground_pressure_pa)
{
	constexpr float ground_reference_temperature_k = 15.0f + 273.15f;
	constexpr float ground_reference_pressure_pa = 101250.0f;
	constexpr float lapse_rate_k_per_m = -0.0065f;
	constexpr float molar_mass_kg_per_mol = 0.0289644f;
	constexpr float gas_constant = 8.31432f;
	constexpr float gravity_m_per_s2 = 9.80665f;

	const float ground_altitude_m = standard_atmosphere_altitude_m(ground_pressure_pa);
	const float base = 1.0f + lapse_rate_k_per_m / ground_reference_temperature_k *
	                              (target_altitude_m + ground_altitude_m);
	return ground_reference_pressure_pa *
	       std::pow(1.0f / base, (gravity_m_per_s2 * molar_mass_kg_per_mol) / (gas_constant * lapse_rate_k_per_m));
}
