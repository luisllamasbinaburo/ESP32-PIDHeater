/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License along with this program.  If not, see <http://www.gnu.org/licenses
****************************************************/

#pragma once

// Lumped thermal model of 100 g of water, heated or cooled by an actuator
// and losing heat to the air around it:
//
//   C dT/dt = q - G (T - T_ambient)
//
// In the lagged heater the heat goes first into a hotplate, and the plate warms the water
// through a conductance K. The sensor is in the water, so it sees the heater late:
// that delay is what makes a PID overshoot or oscillate.

enum class PlantType
{
	Heater,         // immersion heater: the water gets the heat directly
	LaggedHeater,   // hotplate under the water: heater -> plate -> water
	Cooler,         // Peltier cell: the actuator removes heat
	Count
};

class ThermalPlant
{
public:
	static constexpr float AMBIENT_C = 25;               // air temperature, also the initial temperature
	static constexpr float WATER_CAPACITY = 0.1f * 4180; // J/K: 100 g of water
	static constexpr float WATER_LOSSES = 10;            // W/K, water to air
	static constexpr float PLATE_CAPACITY = 100;         // J/K: about 200 g of steel
	static constexpr float PLATE_LOSSES = 2;             // W/K, plate to air
	static constexpr float PLATE_TO_WATER = 10;          // W/K, plate to water

	void Begin(PlantType type);

	// Advance dt seconds with the actuator at 'power' watts (always >= 0: heating or cooling power)
	void Step(float power, float dt);

	PlantType Type() const { return _type; }
	bool IsCooler() const { return _type == PlantType::Cooler; }
	bool HasLag() const { return _type == PlantType::LaggedHeater; }

	float WaterTemperature() const { return _waterC; }   // what the sensor, and the PID, measure
	float PlateTemperature() const { return _plateC; }   // only meaningful in the lagged heater

private:
	PlantType _type = PlantType::Heater;
	float _waterC = AMBIENT_C;
	float _plateC = AMBIENT_C;
};
