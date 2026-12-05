/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License along with this program.  If not, see <http://www.gnu.org/licenses
****************************************************/

#pragma once

struct PidGains
{
	float kp;
	float ki;
	float kd;
};

// Discrete PID with a fixed sample time, based on the Arduino-PIDController-Library
// (https://github.com/luisllamasbinaburo/Arduino-PIDController-Library):
//  - proportional on the error,
//  - derivative on the measurement, so a setpoint change does not produce a kick,
//  - trapezoidal integral with anti-windup,
//  - reverse action for plants where more output lowers the measurement (a cooler).
class Pid
{
public:
	float setpoint = 0;
	float output = 0;

	void SetGains(const PidGains& gains) { _gains = gains; }
	void SetReverse(bool reverse) { _sign = reverse ? -1.0f : 1.0f; }

	void SetOutputLimits(float min, float max)
	{
		_min = min;
		_max = max;
		_integral = Clamp(_integral);
		output = Clamp(output);
	}

	void SetSampleTime(float seconds) { _dt = seconds; }

	bool IsOn() const { return _isOn; }

	// Bumpless start: the integral takes over from the current output
	void TurnOn(float input)
	{
		if (_isOn) return;
		_isOn = true;
		_lastInput = input;
		_lastError = _sign * (setpoint - input);
		_integral = Clamp(output - _gains.kp * _lastError);
	}

	void TurnOff()
	{
		_isOn = false;
		output = 0;
	}

	// Call once per sample time
	void Update(float input)
	{
		if (!_isOn) return;

		const float error = _sign * (setpoint - input);
		const float dInput = _sign * (input - _lastInput);

		const float pd = _gains.kp * error - _gains.kd / _dt * dInput;
		const float increment = _gains.ki * _dt * (error + _lastError) / 2;

		// Anti-windup: stop integrating while the output is saturated in that direction
		const float unclamped = pd + _integral;
		const bool saturated = (unclamped >= _max && increment > 0) || (unclamped <= _min && increment < 0);
		if (!saturated) _integral = Clamp(_integral + increment);

		output = Clamp(pd + _integral);

		_lastError = error;
		_lastInput = input;
	}

private:
	float Clamp(float x) const { return x < _min ? _min : (x > _max ? _max : x); }

	PidGains _gains = { 0, 0, 0 };
	float _sign = 1;
	float _dt = 0.1f;
	float _min = 0;
	float _max = 1;
	float _integral = 0;
	float _lastInput = 0;
	float _lastError = 0;
	bool _isOn = false;
};
