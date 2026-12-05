/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License along with this program.  If not, see <http://www.gnu.org/licenses
****************************************************/

// A PID controller holding the temperature of a simulated cup of water, plotted live.
// The plant is simulated on the ESP32, so no external hardware is needed.
//   Button A click: PID on / off
//   Button A hold:  next setpoint
//   Button B click: next plant (heater, lagged heater, cooler)

#include <M5Unified.h>
#include <stdio.h>

#include "ControlLoop.h"

// ---- Configuration ----
constexpr uint32_t MAX_CATCH_UP_MS = 200;   // do not try to catch up after a long stall
constexpr int HISTORY_SIZE = 320;           // samples, one per PID step: enough for the widest screen
constexpr int AXIS_CHARS = 3;               // width of the temperature labels
constexpr int POWER_STRIP_HEIGHT = 10;      // power history under the chart (text size 1 units)

static uint16_t Rgb565(uint8_t r, uint8_t g, uint8_t b)
{
	return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

const uint16_t COLOR_GRID = Rgb565(40, 40, 40);
const uint16_t COLOR_LABEL = Rgb565(140, 140, 140);
const uint16_t COLOR_AMBIENT = Rgb565(0, 120, 0);
const uint16_t COLOR_SETPOINT = Rgb565(255, 60, 60);
const uint16_t COLOR_SETPOINT_OFF = Rgb565(90, 90, 90);
const uint16_t COLOR_WATER = Rgb565(0, 220, 255);
const uint16_t COLOR_PLATE = Rgb565(255, 210, 0);
const uint16_t COLOR_POWER = Rgb565(255, 130, 0);
const uint16_t COLOR_PID_ON = Rgb565(0, 220, 80);

struct Sample
{
	float setpoint;
	float water;
	float plate;
	float power;   // 0..1
	bool pidOn;
};

// Ring buffer with the last HISTORY_SIZE samples
class History
{
public:
	void Clear() { _count = 0; }

	void Add(const Sample& s)
	{
		_samples[_head] = s;
		_head = (_head + 1) % HISTORY_SIZE;
		if (_count < HISTORY_SIZE) _count++;
	}

	int Count() const { return _count; }

	// age 0 = newest
	const Sample& Get(int age) const { return _samples[(_head - 1 - age + HISTORY_SIZE) % HISTORY_SIZE]; }

private:
	Sample _samples[HISTORY_SIZE];
	int _head = 0;
	int _count = 0;
};

M5Canvas canvas(&M5.Display);
ControlLoop control;
History history;

uint32_t pendingMs = 0;
uint32_t lastMillis = 0;
uint32_t stepCount = 0;

void AddSample()
{
	const ThermalPlant& plant = control.Plant();
	history.Add({ control.Setpoint(), plant.WaterTemperature(), plant.PlateTemperature(), control.PowerFraction(), control.IsPidOn() });
}

void UpdatePhysics()
{
	const uint32_t now = millis();
	uint32_t elapsed = now - lastMillis;
	lastMillis = now;
	if (elapsed > MAX_CATCH_UP_MS) elapsed = MAX_CATCH_UP_MS;

	pendingMs += elapsed;
	while (pendingMs >= ControlLoop::PHYSICS_STEP_MS)
	{
		control.Step();
		pendingMs -= ControlLoop::PHYSICS_STEP_MS;

		// One chart sample per PID step
		if (++stepCount % (ControlLoop::PID_STEP_MS / ControlLoop::PHYSICS_STEP_MS) == 0) AddSample();
	}
}

void ResetChart()
{
	history.Clear();
	stepCount = 0;
	AddSample();
}

void DrawText(const char* text, int x, int y, uint16_t color)
{
	canvas.setTextColor(color);
	canvas.drawString(text, x, y);
}

void DrawTextRight(const char* text, int right, int y, uint16_t color)
{
	DrawText(text, right - canvas.textWidth(text), y, color);
}

void Draw()
{
	const int w = canvas.width();
	const int h = canvas.height();
	const int textSize = w >= 320 ? 2 : 1;   // bigger text on Core-sized screens
	const int lineHeight = 10 * textSize;
	const int charWidth = 6 * textSize;

	const PlantSettings& settings = control.Settings();
	const ThermalPlant& plant = control.Plant();
	char text[24];

	canvas.fillScreen(TFT_BLACK);
	canvas.setTextSize(textSize);

	// Header: plant and PID state, then setpoint, temperature and power
	DrawText(settings.name, 0, 1, TFT_WHITE);
	DrawTextRight(control.IsPidOn() ? "PID ON" : "PID OFF", w, 1, control.IsPidOn() ? COLOR_PID_ON : COLOR_SETPOINT_OFF);

	snprintf(text, sizeof(text), "SP %.0fC", control.Setpoint());
	DrawText(text, 0, 1 + lineHeight, control.IsPidOn() ? COLOR_SETPOINT : COLOR_SETPOINT_OFF);
	snprintf(text, sizeof(text), "T %.1fC", plant.WaterTemperature());
	DrawText(text, w * 2 / 5 - 3 * charWidth, 1 + lineHeight, COLOR_WATER);
	snprintf(text, sizeof(text), "P %3d%%", (int)(control.PowerFraction() * 100 + 0.5f));
	DrawTextRight(text, w, 1 + lineHeight, COLOR_POWER);

	// Chart area
	const int left = AXIS_CHARS * charWidth + 2;
	const int top = 2 * lineHeight + 4 * textSize + 2;
	const int stripHeight = POWER_STRIP_HEIGHT * textSize;
	const int bottom = h - stripHeight - 4 * textSize - 2;
	const int plotWidth = w - left;

	const float range = settings.chartMax - settings.chartMin;
	auto Y = [&](float c) { return bottom - (int)((c - settings.chartMin) / range * (bottom - top) + 0.5f); };

	// Grid and labels
	const float gridStep = range > 60 ? 25 : 10;
	for (float c = settings.chartMin; c <= settings.chartMax + 0.01f; c += gridStep)
	{
		canvas.drawFastHLine(left, Y(c), plotWidth, COLOR_GRID);
		snprintf(text, sizeof(text), "%.0f", c);
		DrawTextRight(text, left - 3, Y(c) - 4 * textSize, COLOR_LABEL);
	}

	// Ambient temperature, dashed
	const int ambientY = Y(ThermalPlant::AMBIENT_C);
	for (int x = left; x < w; x += 6) canvas.drawFastHLine(x, ambientY, 3, COLOR_AMBIENT);

	// History, newest sample on the right edge
	const int count = history.Count() < plotWidth ? history.Count() : plotWidth;
	for (int age = 0; age < count; age++)
	{
		const Sample& s = history.Get(age);
		const int x = w - 1 - age;

		const int powerHeight = (int)(s.power * stripHeight + 0.5f);
		if (powerHeight > 0) canvas.drawFastVLine(x, h - powerHeight, powerHeight, COLOR_POWER);

		if (age + 1 >= count) break;
		const Sample& prev = history.Get(age + 1);
		canvas.drawLine(x - 1, Y(prev.setpoint), x, Y(s.setpoint), s.pidOn ? COLOR_SETPOINT : COLOR_SETPOINT_OFF);
		if (plant.HasLag()) canvas.drawLine(x - 1, Y(prev.plate), x, Y(s.plate), COLOR_PLATE);
		canvas.drawLine(x - 1, Y(prev.water), x, Y(s.water), COLOR_WATER);
	}

	canvas.drawFastHLine(left, h - stripHeight - 1, plotWidth, COLOR_GRID);

	canvas.pushSprite(0, 0);
}

void setup()
{
	auto cfg = M5.config();
	M5.begin(cfg);
	M5.Display.setRotation(1);   // landscape

	canvas.setColorDepth(16);
	canvas.createSprite(M5.Display.width(), M5.Display.height());

	control.Begin(PlantType::Heater);
	ResetChart();
	lastMillis = millis();
}

void loop()
{
	M5.update();

	if (M5.BtnA.wasClicked()) control.TogglePid();
	if (M5.BtnA.wasHold()) control.NextSetpoint();
	if (M5.BtnB.wasClicked())
	{
		control.NextPlant();
		ResetChart();
	}

	UpdatePhysics();
	Draw();
}
