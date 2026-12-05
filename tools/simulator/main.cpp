// PC simulator for the PIDHeater sketch.
// Runs the real sketch (PIDHeater.ino + ControlLoop.cpp + ThermalPlant.cpp) against a fake M5Unified,
// with scripted button presses, and writes the README images:
//   demo.gif             the screen inside a StickC Plus frame, held sideways
//   step-response.svg    heater vs lagged heater, from ambient to 60 C
//
// Usage: pid_sim <output folder>

#include "Arduino.h"
#include "M5Unified.h"

#include "../../PIDHeater/PIDHeater.ino"

#include "GifWriter.h"

#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

// ---------------------------------------------------------------- script

struct Press { float t; char button; char kind; };   // kind: 'c' click, 'h' hold
static const Press PRESSES[] = {
	{ 20.0f, 'A', 'h' },   // heater: setpoint 60 -> 80
	{ 34.0f, 'B', 'c' },   // lagged heater: the plate heats first, the water follows
	{ 78.0f, 'A', 'c' },   // PID off: the water cools down
	{ 86.0f, 'A', 'c' },   // PID on again
	{ 98.0f, 'B', 'c' },   // cooler, setpoint 10
};

static const float DURATION_S = 114.0f;
static const uint32_t STEP_MS = 100;         // one loop() per chart sample
static const int FRAME_EVERY = 2;            // one GIF frame every two samples
static const int GIF_DELAY_CS = 6;           // played ~3.3x faster than real time

// ---------------------------------------------------------------- device frame

static const int SCALE = 2;
static const int BEZEL = 12;
static const int BODY = 28;
static const int BODY_RIGHT = 110;   // room for button A
static const int RADIUS = 40;

static const uint32_t COLOR_BODY = 0xFF6A13;
static const uint32_t COLOR_BEZEL = 0x111111;
static const uint32_t COLOR_BUTTON = 0x2B2B2B;

struct Image
{
	int w, h;
	std::vector<uint32_t> px;   // 0xFFRRGGBB, 0 = transparent
	Image(int w, int h) : w(w), h(h), px(size_t(w) * h, 0) {}

	void FillRoundRect(int x, int y, int rw, int rh, int r, uint32_t c)
	{
		for (int j = 0; j < rh; j++)
			for (int i = 0; i < rw; i++)
			{
				const int dx = i < r ? r - i : (i >= rw - r ? i - (rw - r - 1) : 0);
				const int dy = j < r ? r - j : (j >= rh - r ? j - (rh - r - 1) : 0);
				if (dx * dx + dy * dy <= r * r) px[(y + j) * w + x + i] = 0xFF000000 | c;
			}
	}
};

static uint32_t Rgb565To888(uint16_t c)
{
	const uint32_t r = ((c >> 11) & 0x1F) * 255 / 31;
	const uint32_t g = ((c >> 5) & 0x3F) * 255 / 63;
	const uint32_t b = (c & 0x1F) * 255 / 31;
	return (r << 16) | (g << 8) | b;
}

// Landscape screen inside the body, button A on the right
static Image Compose(const SimDisplay& screen)
{
	const int sw = screen.width() * SCALE, sh = screen.height() * SCALE;
	Image img(BODY + BEZEL * 2 + sw + BODY_RIGHT, BODY * 2 + BEZEL * 2 + sh);

	img.FillRoundRect(0, 0, img.w, img.h, RADIUS, COLOR_BODY);
	img.FillRoundRect(BODY, BODY, sw + BEZEL * 2, sh + BEZEL * 2, 10, COLOR_BEZEL);
	const int bx = BODY + BEZEL * 2 + sw + (BODY_RIGHT - 40) / 2;
	img.FillRoundRect(bx, img.h / 2 - 60, 40, 120, 14, COLOR_BUTTON);

	const int ox = BODY + BEZEL, oy = BODY + BEZEL;
	for (int y = 0; y < sh; y++)
		for (int x = 0; x < sw; x++)
			img.px[(oy + y) * img.w + ox + x] = 0xFF000000 | Rgb565To888(screen.readPixel(x / SCALE, y / SCALE));
	return img;
}

// ---------------------------------------------------------------- SVG chart

struct Series
{
	std::string name, color;
	std::vector<std::pair<float, float>> points;
	bool dashed = false;
};

static void WriteChart(const std::string& path, const std::string& title, const std::string& xLabel,
                       const std::string& yLabel, float xMin, float xMax, float yMin, float yMax, float xStep,
                       float yStep, const std::vector<Series>& series)
{
	const float W = 720, H = 380, L = 70, R = 20, T = 70, B = 60;
	auto X = [&](float x) { return L + (x - xMin) / (xMax - xMin) * (W - L - R); };
	auto Y = [&](float y) { return H - B - (y - yMin) / (yMax - yMin) * (H - T - B); };

	FILE* f = fopen(path.c_str(), "w");
	if (!f) return;
	fprintf(f, "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 %g %g\" font-family=\"Segoe UI, Helvetica, Arial, sans-serif\" font-size=\"13\">\n", W, H);
	fprintf(f, "<rect width=\"%g\" height=\"%g\" rx=\"10\" fill=\"#ffffff\"/>\n", W, H);
	fprintf(f, "<text x=\"%g\" y=\"28\" font-size=\"16\" font-weight=\"600\" fill=\"#1f2328\">%s</text>\n", L, title.c_str());

	for (float y = yMin; y <= yMax + 1e-3f; y += yStep)
	{
		fprintf(f, "<line x1=\"%g\" y1=\"%g\" x2=\"%g\" y2=\"%g\" stroke=\"#e6e8eb\"/>\n", X(xMin), Y(y), X(xMax), Y(y));
		fprintf(f, "<text x=\"%g\" y=\"%g\" text-anchor=\"end\" fill=\"#59636e\">%g</text>\n", L - 8, Y(y) + 4, std::round(y * 100) / 100);
	}
	for (float x = xMin; x <= xMax + 1e-3f; x += xStep)
		fprintf(f, "<text x=\"%g\" y=\"%g\" text-anchor=\"middle\" fill=\"#59636e\">%g</text>\n", X(x), H - B + 20, std::round(x * 100) / 100);

	fprintf(f, "<text x=\"%g\" y=\"%g\" text-anchor=\"middle\" fill=\"#59636e\">%s</text>\n", (L + W - R) / 2, H - 14, xLabel.c_str());
	fprintf(f, "<text transform=\"translate(18 %g) rotate(-90)\" text-anchor=\"middle\" fill=\"#59636e\">%s</text>\n", (T + H - B) / 2, yLabel.c_str());

	float legendX = W - R;
	for (auto it = series.rbegin(); it != series.rend(); ++it)
	{
		legendX -= 14 + 7.5f * it->name.size() + 24;
		fprintf(f, "<rect x=\"%g\" y=\"44\" width=\"14\" height=\"4\" rx=\"2\" fill=\"%s\"/>\n", legendX, it->color.c_str());
		fprintf(f, "<text x=\"%g\" y=\"51\" fill=\"#1f2328\">%s</text>\n", legendX + 20, it->name.c_str());
	}

	for (const Series& s : series)
	{
		fprintf(f, "<polyline fill=\"none\" stroke=\"%s\" stroke-width=\"2.5\" stroke-linejoin=\"round\"%s points=\"", s.color.c_str(),
		        s.dashed ? " stroke-dasharray=\"6 5\"" : "");
		for (auto& p : s.points) fprintf(f, "%.1f,%.1f ", X(p.first), Y(p.second));
		fprintf(f, "\"/>\n");
	}
	fprintf(f, "</svg>\n");
	fclose(f);
}

// Step from ambient to the default setpoint. Same plant, PID and timing as ControlLoop::Step(),
// but with a choice of gains.
static Series StepResponse(PlantType type, const PidGains& gains, const std::string& name, const std::string& color,
                           float seconds)
{
	const PlantSettings& settings = ControlLoop::Settings(type);
	ThermalPlant plant;
	plant.Begin(type);
	Pid pid;
	pid.SetGains(gains);
	pid.SetOutputLimits(0, settings.maxPower);
	pid.SetSampleTime(ControlLoop::PID_STEP_MS / 1000.0f);
	pid.setpoint = settings.setpoints[0];
	pid.TurnOn(plant.WaterTemperature());

	Series s{ name, color, {} };
	float peak = 0;
	for (uint32_t t = 0; t <= seconds * 1000; t += ControlLoop::PHYSICS_STEP_MS)
	{
		if (t % ControlLoop::PID_STEP_MS == 0)
		{
			pid.Update(plant.WaterTemperature());
			s.points.push_back({ t / 1000.0f, plant.WaterTemperature() });
		}
		peak = std::max(peak, plant.WaterTemperature());
		plant.Step(pid.output, ControlLoop::PHYSICS_STEP_MS / 1000.0f);
	}
	printf("%-28s overshoot %.2f C, final %.2f C\n", name.c_str(), peak - pid.setpoint, plant.WaterTemperature());
	return s;
}

static void WriteStepChart(const std::string& path)
{
	const float SECONDS = 90;
	const PidGains heaterGains = ControlLoop::Settings(PlantType::Heater).gains;
	const PidGains laggedGains = ControlLoop::Settings(PlantType::LaggedHeater).gains;
	const float setpoint = ControlLoop::Settings(PlantType::Heater).setpoints[0];

	Series sp{ "Setpoint", "#d1242f", { { 0, setpoint }, { SECONDS, setpoint } }, true };
	Series heater = StepResponse(PlantType::Heater, heaterGains, "Heater", "#0969da", SECONDS);
	Series laggedFast = StepResponse(PlantType::LaggedHeater, heaterGains, "Lagged, heater gains", "#bc4c00", SECONDS);
	Series lagged = StepResponse(PlantType::LaggedHeater, laggedGains, "Lagged, own gains", "#1a7f37", SECONDS);

	WriteChart(path, "Water temperature after a step to 60 C", "time (s)", "water temperature (C)", 0, SECONDS, 20, 70, 10,
	           10, { sp, heater, laggedFast, lagged });
}

// ---------------------------------------------------------------- main

int main(int argc, char** argv)
{
	const std::string out = argc > 1 ? argv[1] : ".";

	setup();

	std::vector<Image> frames;
	const int stepCount = (int)(DURATION_S * 1000 / STEP_MS);
	for (int i = 0; i < stepCount; i++)
	{
		const float t = millis() / 1000.0f;
		for (const Press& p : PRESSES)
			if (std::fabs(p.t - t) < STEP_MS / 2000.0f) (p.button == 'A' ? M5.BtnA : M5.BtnB).pending = p.kind;

		loop();
		if (i % FRAME_EVERY == 0) frames.push_back(Compose(M5.Display));
		if (getenv("SIM_TRACE") && i % 10 == 0)
			printf("%5.1f %-14s sp %5.1f T %6.2f plate %6.2f P %5.1f%% pid %d\n", t, control.Settings().name, control.Setpoint(),
			       control.Plant().WaterTemperature(), control.Plant().PlateTemperature(), control.PowerFraction() * 100, control.IsPidOn());
		SimAdvance(STEP_MS);
	}
	printf("frames: %zu\n", frames.size());

	// Palette: index 0 is transparent, the rest are the colours actually used
	std::map<uint32_t, uint8_t> index;
	std::vector<uint32_t> palette = { 0 };
	for (const Image& img : frames)
		for (uint32_t c : img.px)
			if (c && !index.count(c))
			{
				if (palette.size() >= 256) { fprintf(stderr, "too many colours\n"); return 1; }
				index[c] = (uint8_t)palette.size();
				palette.push_back(c & 0xFFFFFF);
			}

	GifWriter gif;
	gif.transparentIndex = 0;
	if (!gif.Open((out + "/demo.gif").c_str(), frames[0].w, frames[0].h, 1, palette)) return 1;
	std::vector<uint8_t> indices(frames[0].px.size());
	for (const Image& img : frames)
	{
		for (size_t i = 0; i < img.px.size(); i++) indices[i] = img.px[i] ? index[img.px[i]] : 0;
		gif.AddFrame(indices, GIF_DELAY_CS);
	}
	gif.Close();

	WriteStepChart(out + "/step-response.svg");
	printf("written to %s\n", out.c_str());
	return 0;
}
