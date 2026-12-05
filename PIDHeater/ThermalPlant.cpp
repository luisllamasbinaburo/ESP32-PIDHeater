/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License along with this program.  If not, see <http://www.gnu.org/licenses
****************************************************/

#include "ThermalPlant.h"

void ThermalPlant::Begin(PlantType type)
{
	_type = type;
	_waterC = AMBIENT_C;
	_plateC = AMBIENT_C;
}

// Explicit Euler. Stable while dt is much smaller than the fastest time constant
// (the plate: PLATE_CAPACITY / (PLATE_TO_WATER + PLATE_LOSSES) = 8 s), so a 10 ms step is plenty.
void ThermalPlant::Step(float power, float dt)
{
	const float waterLosses = WATER_LOSSES * (_waterC - AMBIENT_C);

	if (!HasLag())
	{
		const float heat = IsCooler() ? -power : power;
		_waterC += (heat - waterLosses) * dt / WATER_CAPACITY;
		_plateC = _waterC;
		return;
	}

	const float toWater = PLATE_TO_WATER * (_plateC - _waterC);
	const float plateLosses = PLATE_LOSSES * (_plateC - AMBIENT_C);

	_plateC += (power - toWater - plateLosses) * dt / PLATE_CAPACITY;
	_waterC += (toWater - waterLosses) * dt / WATER_CAPACITY;
}
