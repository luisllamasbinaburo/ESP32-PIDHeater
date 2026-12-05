// Just enough of M5Unified / M5GFX to run the sketch on a PC.
#pragma once

#include "Arduino.h"
#include "glcdfont.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <vector>

enum : uint16_t
{
	TFT_BLACK = 0x0000,
	TFT_WHITE = 0xFFFF,
};

class SimGfx
{
public:
	int32_t width() const { return _w; }
	int32_t height() const { return _h; }
	uint16_t readPixel(int32_t x, int32_t y) const { return Inside(x, y) ? _px[y * _w + x] : 0; }

	void resize(int32_t w, int32_t h)
	{
		_w = w;
		_h = h;
		_px.assign(size_t(w) * h, 0);
	}

	void drawPixel(int32_t x, int32_t y, uint16_t c)
	{
		if (Inside(x, y)) _px[y * _w + x] = c;
	}

	void fillScreen(uint16_t c) { std::fill(_px.begin(), _px.end(), c); }

	void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
	{
		for (int32_t j = y; j < y + h; j++)
			for (int32_t i = x; i < x + w; i++) drawPixel(i, j, c);
	}

	void drawFastHLine(int32_t x, int32_t y, int32_t w, uint16_t c) { fillRect(x, y, w, 1, c); }
	void drawFastVLine(int32_t x, int32_t y, int32_t h, uint16_t c) { fillRect(x, y, 1, h, c); }

	void drawLine(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)
	{
		int32_t dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
		int32_t dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
		int32_t err = dx + dy;
		for (;;)
		{
			drawPixel(x0, y0, c);
			if (x0 == x1 && y0 == y1) break;
			int32_t e2 = 2 * err;
			if (e2 >= dy) { err += dy; x0 += sx; }
			if (e2 <= dx) { err += dx; y0 += sy; }
		}
	}

	// Text with the default M5GFX font (Font0: 6x8 cells), transparent background
	void setTextSize(int size) { _textSize = size; }
	void setTextColor(uint16_t c) { _textColor = c; }
	int32_t textWidth(const char* text) const { return (int32_t)strlen(text) * 6 * _textSize; }

	void drawString(const char* text, int32_t x, int32_t y)
	{
		for (const char* p = text; *p; p++, x += 6 * _textSize)
			for (int col = 0; col < 5; col++)
			{
				const uint8_t bits = glcdfont[(uint8_t)*p * 5 + col];
				for (int row = 0; row < 8; row++)
					if (bits & (1 << row)) fillRect(x + col * _textSize, y + row * _textSize, _textSize, _textSize, _textColor);
			}
	}

protected:
	bool Inside(int32_t x, int32_t y) const { return x >= 0 && y >= 0 && x < _w && y < _h; }

	int32_t _w = 0;
	int32_t _h = 0;
	std::vector<uint16_t> _px;
	int _textSize = 1;
	uint16_t _textColor = TFT_WHITE;
};

class SimDisplay : public SimGfx
{
public:
	int nativeWidth = 135;   // M5StickC Plus
	int nativeHeight = 240;

	void setRotation(uint8_t r) { (r & 1) ? resize(nativeHeight, nativeWidth) : resize(nativeWidth, nativeHeight); }
};

class M5Canvas : public SimGfx
{
public:
	explicit M5Canvas(SimDisplay* parent) : _parent(parent) {}

	void setColorDepth(int) {}
	void* createSprite(int32_t w, int32_t h)
	{
		resize(w, h);
		return _px.data();
	}

	void pushSprite(int32_t x, int32_t y)
	{
		for (int32_t j = 0; j < _h; j++)
			for (int32_t i = 0; i < _w; i++) _parent->drawPixel(x + i, y + j, _px[j * _w + i]);
	}

private:
	SimDisplay* _parent;
};

// Each event is true for exactly one M5.update(), like the real Button_Class
struct SimButton
{
	char pending = 0;   // set by the simulator script: 'c' click, 'h' hold
	char event = 0;
	bool wasClicked() const { return event == 'c'; }
	bool wasHold() const { return event == 'h'; }
};

struct SimM5
{
	struct Config {};

	SimDisplay Display;
	SimButton BtnA;
	SimButton BtnB;

	Config config() { return {}; }
	void begin(Config = {}) { Display.setRotation(0); }

	void update()
	{
		for (SimButton* b : { &BtnA, &BtnB })
		{
			b->event = b->pending;
			b->pending = 0;
		}
	}
};

inline SimM5 M5;
