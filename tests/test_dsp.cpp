// Verificación del núcleo DSP de Metcha Slope: tiempos, curvas, umbrales,
// EOR/EOC, ciclo a 1 kHz y bus SUM/INV/OR.
// Uso: make test RACK_DIR=<ruta al Rack SDK>
#include "../src/FunctionGenerator.hpp"
#include <cstdio>
#include <vector>
using namespace metcha;

static int fails = 0;
#define CHECK(cond, ...) do { bool _ok = (cond); if (!_ok) fails++; printf(_ok ? "  ok     " : "  FALLO  "); printf(__VA_ARGS__); printf("\n"); } while (0)

static const float SR = 48000.f, DT = 1.f / SR;

struct Run {
	std::vector<float> v;
	std::vector<bool> eor, eoc;
};
template <typename F>
static Run sim(FunctionGenerator& f, int n, F inputs) {
	Run r;
	for (int i = 0; i < n; i++) {
		float trig, sig, rise, fall; bool sigCon, cycle; Curve c;
		inputs(i, trig, sigCon, sig, rise, fall, c, cycle);
		r.v.push_back(f.process(DT, trig, sigCon, sig, rise, fall, c, cycle));
		r.eor.push_back(f.eor);
		r.eoc.push_back(f.eocOut(DT));
	}
	return r;
}
static Curve lin() { Curve c; c.set(0.f); return c; }

// Frecuencia por cruces ascendentes del punto medio (con interpolación).
static float measureFreq(const std::vector<float>& v, float mid, int skip) {
	double first = -1, last = -1; int n = 0;
	for (size_t i = skip + 1; i < v.size(); i++) {
		if (v[i - 1] < mid && v[i] >= mid) {
			double t = (i - 1) + (mid - v[i - 1]) / (v[i] - v[i - 1]);
			if (first < 0) first = t; else n++;
			last = t;
		}
	}
	return n > 0 ? (float)(n / ((last - first) / SR)) : 0.f;
}

int main() {
	printf("\n1. TRIGGER\n");
	{
		FunctionGenerator f;
		// Gate de 100 ms (más largo que la envolvente): no debe haber sustain.
		Run r = sim(f, (int)(0.1f * SR), [](int i, float& t, bool& sc, float& s, float& ri, float& fa, Curve& c, bool& cy) {
			t = (i >= 1) ? 10.f : 0.f; sc = false; s = 0; ri = 0.010f; fa = 0.020f; c = lin(); cy = false; });
		float peak = 0; int tPeak = 0;
		for (int i = 0; i < (int)r.v.size(); i++) if (r.v[i] > peak) { peak = r.v[i]; tPeak = i; }
		int tEnd = tPeak; while (tEnd < (int)r.v.size() && r.v[tEnd] > 0.f) tEnd++;
		CHECK(std::fabs(peak - 8.f) < 1e-3f, "pico de la función = %.3f V (manual: 8 V pico a pico en la salida unity)", peak);
		CHECK(std::abs(tPeak - 480) <= 2, "subida = %.2f ms (knob a 10 ms)", tPeak * 1000 / SR);
		CHECK(std::abs(tEnd - tPeak - 960) <= 2, "bajada = %.2f ms (knob a 20 ms)", (tEnd - tPeak) * 1000 / SR);
		CHECK(r.v.back() == 0.f, "sin sustain: con el gate aún alto vuelve a 0 V (%.3f V)", r.v.back());
	}
	{
		FunctionGenerator f; float v = 0, mx = 0;
		for (int i = 0; i < 200; i++) { v = f.process(DT, (i >= 1 && i < 5) ? 2.0f : 0.f, false, 0, 0.01f, 0.01f, lin(), false); mx = std::max(mx, v); }
		CHECK(mx == 0.f, "un pulso de 2,0 V no dispara (umbral 2,5 V, el mismo que la entrada CYCLE del manual)");
		for (int i = 0; i < 200; i++) { v = f.process(DT, (i >= 1 && i < 5) ? 3.0f : 0.f, false, 0, 0.01f, 0.01f, lin(), false); mx = std::max(mx, v); }
		CHECK(mx > 0.f, "un pulso de 3,0 V dispara");
	}
	{
		FunctionGenerator f;
		// Pulsos cada 2 ms con subida de 10 ms: deben ignorarse durante la subida.
		Run r = sim(f, 480 + 200, [](int i, float& t, bool& sc, float& s, float& ri, float& fa, Curve& c, bool& cy) {
			t = (i >= 1 && (i % 96) < 10) ? 10.f : 0.f; sc = false; s = 0; ri = 0.010f; fa = 0.010f; c = lin(); cy = false; });
		bool mono = true;
		for (int i = 2; i < 480; i++) if (r.v[i] < r.v[i - 1]) mono = false;
		CHECK(mono, "no se redispara durante la subida (la subida es continua)");
		FunctionGenerator g; float prev = 0, v = 0; bool reRise = false;
		for (int i = 0; i < 1200; i++) {
			v = g.process(DT, ((i >= 1 && i < 10) || (i >= 700 && i < 710)) ? 10.f : 0.f, false, 0, 0.01f, 0.01f, lin(), false);
			if (i > 700 && i < 720 && v > prev) reRise = true;
			prev = v;
		}
		CHECK(reRise, "se redispara durante la bajada");
	}

	printf("\n2. SIGNAL IN (slew / lag)\n");
	{
		FunctionGenerator f; float v = 0;
		for (int i = 0; i < (int)SR; i++) v = f.process(DT, 0, true, 10.f, 0.01f, 0.01f, lin(), false);
		CHECK(std::fabs(v - 10.f) < 1e-3f, "sigue +10 V (%.3f V)", v);
		for (int i = 0; i < (int)SR; i++) v = f.process(DT, 0, true, -10.f, 0.01f, 0.01f, lin(), false);
		CHECK(std::fabs(v + 10.f) < 1e-3f, "sigue -10 V (%.3f V)", v);
		f.reset(); int n = 0;
		for (; n < (int)SR; n++) if (f.process(DT, 0, true, 4.f, 0.1f, 0.1f, lin(), false) >= 4.f - 1e-4f) break;
		CHECK(std::abs(n - 2400) <= 3, "escalón 0->4 V con rise 100 ms tarda %.1f ms (velocidad = 8 V por tiempo de rise)", n * 1000 / SR);
	}

	printf("\n3. TIEMPOS Y CV\n");
	{
		CHECK(std::fabs(computeTime(0, 0, 0) - 0.0005f) < 1e-7f, "knob al mínimo: %.2f ms por etapa", computeTime(0, 0, 0) * 1000);
		CHECK(computeTime(1, 0, 0) > 200.f, "knob al máximo: %.0f s por etapa", computeTime(1, 0, 0));
		CHECK(std::fabs(computeTime(1, 8, 0) - 1500.f) < 1e-3f && std::fabs(computeTime(1, 0, -8) - 1500.f) < 1e-3f,
		      "con CV llega a %.0f min (manual: funciones de hasta 25 min)", computeTime(1, 8, 0) / 60);
		float t0 = computeTime(0.5f, 0, 0);
		CHECK(computeTime(0.5f, 2, 0) > t0 && computeTime(0.5f, -2, 0) < t0, "CV RISE/FALL: positivo alarga y negativo acorta");
		CHECK(std::fabs(computeTime(0.f, 8, 0) / computeTime(1.f, 0, 0) - 1.f) < 1e-4f, "+8 V de CV RISE/FALL recorren todo el knob (manual: rango ±8 V)");
		CHECK(std::fabs(computeTime(0.5f, 0, 1) / t0 - 0.5f) < 1e-4f && std::fabs(computeTime(0.5f, 0, -1) / t0 - 2.f) < 1e-4f,
		      "CV BOTH exponencial: +1 V divide el tiempo por 2, -1 V lo multiplica por 2");
	}

	printf("\n4. CURVA (Vari-Response)\n");
	{
		Curve lg, li, ex, hx; lg.set(-1); li.set(0); ex.set(0.5f); hx.set(1);
		CHECK(lg.shape(0.5f) > 0.5f && li.shape(0.5f) == 0.5f && ex.shape(0.5f) < 0.5f && hx.shape(0.5f) < ex.shape(0.5f),
		      "LOG > LIN > EXP > HIPER-EXP a mitad de recorrido (%.2f / %.2f / %.2f / %.2f)",
		      lg.shape(0.5f), li.shape(0.5f), ex.shape(0.5f), hx.shape(0.5f));
		bool ok = true;
		for (float c = -1; c <= 1.001f; c += 0.1f) {
			Curve k; k.set(c); float prev = -1;
			for (int i = 0; i <= 200; i++) { float y = k.shape(i / 200.f); if (y < prev) ok = false; prev = y; if (std::fabs(k.inverse(y) - i / 200.f) > 2e-3f) ok = false; }
		}
		CHECK(ok, "todas las posiciones del knob son monótonas e invertibles (necesario para el slew)");
		FunctionGenerator f; Curve c; c.set(0.5f); int n = 0;
		for (; n < 2000; n++) if (f.process(DT, n >= 1 ? 10.f : 0.f, false, 0, 0.01f, 0.01f, c, false) >= 8.f) break;
		CHECK(std::abs(n - 480) <= 2, "la curva no cambia el tiempo total de la subida (%.2f ms)", n * 1000 / SR);
	}

	printf("\n5. CYCLE\n");
	{
		FunctionGenerator f;
		Run r = sim(f, (int)SR, [](int, float& t, bool& sc, float& s, float& ri, float& fa, Curve& c, bool& cy) {
			t = 0; sc = false; s = 0; ri = computeTime(0, 0, 0); fa = computeTime(0, 0, 0); c = lin(); cy = true; });
		float hz = measureFreq(r.v, 4.f, 100);
		float mn = 1e9, mx = -1e9; for (size_t i = 1000; i < r.v.size(); i++) { mn = std::min(mn, r.v[i]); mx = std::max(mx, r.v[i]); }
		CHECK(std::fabs(hz - 1000.f) < 2.f, "RISE y FALL al mínimo: %.1f Hz (manual: hasta 1 kHz)", hz);
		CHECK(mx - mn > 7.5f, "amplitud del ciclo a 1 kHz: %.2f V pp (8 V pp; a audio el muestreo puede saltarse el pico exacto)", mx - mn);
		FunctionGenerator g;
		Run r2 = sim(g, (int)SR, [](int, float& t, bool& sc, float& s, float& ri, float& fa, Curve& c, bool& cy) {
			t = 0; sc = false; s = 0; ri = computeTime(0.3f, 0, 2); fa = computeTime(0.3f, 0, 2); c = lin(); cy = true; });
		float expect = 1.f / (2 * computeTime(0.3f, 0, 2));
		float hz2 = measureFreq(r2.v, 4.f, 100);
		CHECK(std::fabs(hz2 / expect - 1.f) < 0.002f, "afinación a audio: %.2f Hz medidos, %.2f Hz esperados", hz2, expect);
		FunctionGenerator h;
		Run r3 = sim(h, (int)(2 * SR), [](int, float& t, bool& sc, float& s, float& ri, float& fa, Curve& c, bool& cy) {
			t = 0; sc = false; s = 0; ri = 0.25f; fa = 0.25f; c = lin(); cy = true; });
		CHECK(std::fabs(measureFreq(r3.v, 4.f, 0) - 2.f) < 0.01f, "LFO lento: rise 250 ms + fall 250 ms = %.3f Hz", measureFreq(r3.v, 4.f, 0));
	}

	printf("\n6. EOR / EOC\n");
	{
		FunctionGenerator f;
		CHECK(!f.eor, "EOR en reposo: 0 V (manual: bajo sin actividad)");
		CHECK(f.eocOut(DT), "EOC en reposo: 10 V (manual: alto sin actividad)");
		Run r = sim(f, (int)(0.05f * SR), [](int i, float& t, bool& sc, float& s, float& ri, float& fa, Curve& c, bool& cy) {
			t = (i >= 1 && i < 10) ? 10.f : 0.f; sc = false; s = 0; ri = 0.010f; fa = 0.010f; c = lin(); cy = false; });
		int peak = 0; for (int i = 0; i < (int)r.v.size(); i++) if (r.v[i] > r.v[peak]) peak = i;
		int end = peak; while (r.v[end] > 0) end++;
		bool eorOk = true, eocOk = true;
		for (int i = 0; i < (int)r.v.size(); i++) {
			bool rising = i >= 1 && i <= peak, falling = i > peak && i <= end;
			if (r.eor[i] != falling) eorOk = false;
			if (rising && r.eoc[i]) eocOk = false;
			if (falling && i < end && r.eoc[i]) eocOk = false;
			if (i > end && !r.eoc[i]) eocOk = false;
		}
		CHECK(eorOk, "EOR sube al final de la subida y baja al final de la bajada");
		CHECK(eocOk, "EOC baja al empezar la subida y sube al final de la bajada");
		FunctionGenerator g;
		Run c = sim(g, (int)SR, [](int, float& t, bool& sc, float& s, float& ri, float& fa, Curve& cu, bool& cy) {
			t = 0; sc = false; s = 0; ri = 0.004f; fa = 0.006f; cu = lin(); cy = true; });
		int pulses = 0, eorPulses = 0;
		for (size_t i = 1; i < c.eoc.size(); i++) { if (c.eoc[i] && !c.eoc[i - 1]) pulses++; if (c.eor[i] && !c.eor[i - 1]) eorPulses++; }
		CHECK(std::abs(pulses - 100) <= 1 && std::abs(eorPulses - 100) <= 1, "en ciclo a 100 Hz: %d pulsos EOC y %d pulsos EOR por segundo", pulses, eorPulses);
	}

	printf("\n7. BUS SUM / INV / OR\n");
	{
		bool none[4] = {false, false, false, false};
		float a[4] = {3, -1, 2, -4};
		BusOut b = mixBus(a, none);
		CHECK(b.sum == 0.f && b.inv == 0.f, "SUM = 3 - 1 + 2 - 4 = %.1f V, INV = %.1f V", b.sum, b.inv);
		CHECK(b.orV == 3.f, "OR = el más alto = %.1f V", b.orV);
		float n[4] = {-3, -1, -2, -4};
		CHECK(mixBus(n, none).orV == 0.f, "OR ignora las tensiones negativas (todo negativo -> 0 V)");
		float big[4] = {8, 8, 8, 8};
		BusOut bb = mixBus(big, none);
		CHECK(bb.sum == 10.f && bb.inv == -10.f && bb.orV == 8.f, "SUM e INV se limitan a ±10 V (%.1f / %.1f)", bb.sum, bb.inv);
		bool p1[4] = {true, false, false, false};
		CHECK(mixBus(a, p1).sum == -3.f, "al conectar OUT 1, el canal 1 sale del bus (SUM = %.1f V)", mixBus(a, p1).sum);
		float ten[4] = {0, 10, 0, 0};
		CHECK(mixBus(ten, none).orV == 10.f, "OR llega a 10 V");
	}

	printf(fails ? "\n%d FALLOS\n" : "\nTodo OK\n", fails);
	return fails ? 1 : 0;
}
