/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License along with this program.  If not, see <http://www.gnu.org/licenses
****************************************************/

#include "ControlLoop.h"

// Gains in W/K, W/(K s) and W s/K. The lagged heater needs gentler gains and some derivative:
// with the heater gains it oscillates (see the simulator's step-response.svg).
static const PlantSettings SETTINGS[] = {
	//  name             max W  kp    ki   kd     setpoints        chart
	{ "Heater",         1000, { 200, 20, 0 },   { 60, 80, 40 }, 0, 100 },
	{ "Lagged heater",  1000, { 150, 8, 200 },  { 60, 80, 40 }, 0, 150 },
	{ "Cooler",          800, { 200, 20, 0 },   { 10, 5, 15 }, -10, 40 },
};

const PlantSettings& ControlLoop::Settings(PlantType type)
{
	return SETTINGS[(int)type];
}

void ControlLoop::Begin(PlantType type)
{
	const PlantSettings& settings = Settings(type);

	_plant.Begin(type);

	_pid.TurnOff();
	_pid.SetGains(settings.gains);
	_pid.SetReverse(_plant.IsCooler());
	_pid.SetOutputLimits(0, settings.maxPower);
	_pid.SetSampleTime(PID_STEP_MS / 1000.0f);

	_setpointIndex = 0;
	_pid.setpoint = settings.setpoints[0];
	_pid.TurnOn(_plant.WaterTemperature());
	_stepCount = 0;
}

void ControlLoop::Step()
{
	if (_stepCount % (PID_STEP_MS / PHYSICS_STEP_MS) == 0) _pid.Update(_plant.WaterTemperature());
	_stepCount++;

	// With the PID off the output is 0: the actuator is switched off
	_plant.Step(_pid.output, PHYSICS_STEP_MS / 1000.0f);
}

void ControlLoop::TogglePid()
{
	if (_pid.IsOn()) _pid.TurnOff();
	else _pid.TurnOn(_plant.WaterTemperature());
}

void ControlLoop::NextSetpoint()
{
	_setpointIndex = (_setpointIndex + 1) % SETPOINT_COUNT;
	_pid.setpoint = Settings().setpoints[_setpointIndex];
}

void ControlLoop::NextPlant()
{
	Begin((PlantType)(((int)_plant.Type() + 1) % (int)PlantType::Count));
}
