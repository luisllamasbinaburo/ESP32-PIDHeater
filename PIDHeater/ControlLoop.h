/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License along with this program.  If not, see <http://www.gnu.org/licenses
****************************************************/

#pragma once

#include <stdint.h>

#include "Pid.h"
#include "ThermalPlant.h"

// Everything the demo needs to know about each plant
struct PlantSettings
{
	const char* name;
	float maxPower;       // W
	PidGains gains;
	float setpoints[3];   // cycled with a long press, the first one is the default
	float chartMin;       // temperature range of the chart, C
	float chartMax;
};

// A plant, its PID and the selected setpoint. No hardware: the sketch and the simulator share it.
class ControlLoop
{
public:
	static constexpr uint32_t PHYSICS_STEP_MS = 10;   // plant integration step
	static constexpr uint32_t PID_STEP_MS = 100;      // PID sample time
	static constexpr int SETPOINT_COUNT = 3;

	static const PlantSettings& Settings(PlantType type);

	void Begin(PlantType type);

	// Advance one PHYSICS_STEP_MS. The PID runs every PID_STEP_MS.
	void Step();

	void TogglePid();
	void NextSetpoint();
	void NextPlant();

	const ThermalPlant& Plant() const { return _plant; }
	const PlantSettings& Settings() const { return Settings(_plant.Type()); }
	bool IsPidOn() const { return _pid.IsOn(); }
	float Setpoint() const { return _pid.setpoint; }
	float Power() const { return _pid.output; }
	float PowerFraction() const { return _pid.output / Settings().maxPower; }

private:
	ThermalPlant _plant;
	Pid _pid;
	int _setpointIndex = 0;
	uint32_t _stepCount = 0;
};
