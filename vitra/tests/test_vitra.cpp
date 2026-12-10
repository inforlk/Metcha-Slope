// Verificación del núcleo DSP de Metcha Vitra (sin Rack).
// Uso: make test-vitra
#include "../src/VitraDSP.hpp"
#include <cstdio>
#include <cmath>
#include <vector>
using namespace metcha::vitra;

static int fails = 0;
#define CHECK(cond, ...) do { bool _ok = (cond); if (!_ok) fails++; printf(_ok ? "  ok     " : "  FALLO  "); printf(__VA_ARGS__); printf("\n"); } while (0)

static const float SR = 48000.f;

struct Result { std::vector<float> l, r; float peak = 0.f; bool finite = true; };

// Impulso en L (y opcionalmente R), n muestras.
static Result impulse(Params P, float seconds, bool stereoIn = false, int warm = 6000) {
	Plexus px;
	px.setSampleRate(SR);
	Result res;
	float in[2], out[2];
	// dejar que los parámetros suavizados lleguen a su valor
	for (int i = 0; i < warm; i++) { in[0] = in[1] = 0.f; px.process(in, out, P); }
	int n = (int) (seconds * SR);
	for (int i = 0; i < n; i++) {
		in[0] = (i == 0) ? 1.f : 0.f;
		in[1] = (stereoIn && i == 0) ? 1.f : 0.f;
		px.process(in, out, P);
		if (!std::isfinite(out[0]) || !std::isfinite(out[1])) res.finite = false;
		res.l.push_back(out[0]); res.r.push_back(out[1]);
		res.peak = std::max(res.peak, std::max(std::fabs(out[0]), std::fabs(out[1])));
	}
	return res;
}

static float rms(const std::vector<float>& v, float t0, float t1) {
	int a = (int) (t0 * SR), b = std::min((int) (t1 * SR), (int) v.size());
	double s = 0; for (int i = a; i < b; i++) s += v[i] * v[i];
	return (float) std::sqrt(s / std::max(b - a, 1));
}

static int firstPeakAfter(const std::vector<float>& v, int from, float thr) {
	for (size_t i = from; i < v.size(); i++) if (std::fabs(v[i]) > thr) return (int) i;
	return -1;
}

static Params base() {
	Params P;
	for (int c = 0; c < 2; c++) { P.ch[c].plexus = 0.2f; P.ch[c].size = 0.5f; P.ch[c].color = COLOR_NEUTRAL; }
	P.decay = 0.6f; P.diffuse = 0.3f; P.couple = 0.3f;
	return P;
}

int main() {
	printf("Reverb (PLEXUS bajo)\n");
	{
		Params P = base();
		Result r = impulse(P, 4.f);
		CHECK(r.finite, "salida finita");
		CHECK(r.peak < 2.5f, "pico acotado (%.3f)", r.peak);
		float e1 = rms(r.l, 0.2f, 0.5f), e2 = rms(r.l, 2.5f, 3.f);
		CHECK(e1 > 1e-4f && e2 < e1, "cola que decae (%.2e -> %.2e)", e1, e2);
		// densidad: muchas muestras no nulas en 300 ms
		int nz = 0; for (int i = (int) (0.1f * SR); i < (int) (0.4f * SR); i++) if (std::fabs(r.l[i]) > 1e-5f) nz++;
		CHECK(nz > 0.8f * 0.3f * SR, "cola densa (%d muestras activas)", nz);
	}
	printf("Eco (PLEXUS al máximo)\n");
	{
		Params P = base();
		for (int c = 0; c < 2; c++) { P.ch[c].plexus = 1.f; P.ch[c].size = 0.7f; }
		P.diffuse = 0.f; P.couple = 0.f; P.decay = 0.5f;
		float T = Plexus::sizeSeconds(0.7f);
		Result r = impulse(P, 3.f * T + 0.2f, false, 48000);
		int p1 = firstPeakAfter(r.l, 10, 0.05f);
		CHECK(std::abs(p1 - (int) (T * SR)) < 0.01f * SR, "primer eco a SIZE (%.3f s, esperado %.3f s)", p1 / SR, T);
		int p2 = firstPeakAfter(r.l, p1 + (int) (0.05f * SR), 0.02f);
		CHECK(std::abs(p2 - (int) (2 * T * SR)) < 0.02f * SR, "segunda repetición a 2xSIZE (%.3f s)", p2 / SR);
		float between = rms(r.l, T * 1.2f, T * 1.8f);
		CHECK(between < 1e-3f, "silencio entre repeticiones (rms %.2e)", between);
	}
	printf("Multi-tap (PLEXUS medio-alto)\n");
	{
		Params P = base();
		for (int c = 0; c < 2; c++) { P.ch[c].plexus = 0.8f; P.ch[c].size = 0.55f; }
		P.diffuse = 0.f; P.couple = 0.f;
		float T = Plexus::sizeSeconds(0.55f);
		Result r = impulse(P, 2.5f * T, false, 48000);
		int taps = 0;
		for (int k = 1; k <= 2; k++) {
			int a = (int) ((k - 0.05f) * T * SR), b = (int) ((k + 0.05f) * T * SR);
			float m = 0; for (int i = a; i < b && i < (int) r.l.size(); i++) m = std::max(m, std::fabs(r.l[i]));
			if (m > 0.05f) taps++;
		}
		CHECK(taps == 2, "taps en T y 2T (%d)", taps);
	}
	printf("Couple\n");
	{
		Params P = base(); P.couple = 0.f;
		Result r = impulse(P, 1.f);
		CHECK(rms(r.r, 0.f, 1.f) < 1e-6f, "couple=0: L no pasa a R (%.2e)", rms(r.r, 0.f, 1.f));
		P.couple = 1.f;
		Result r2 = impulse(P, 1.f);
		CHECK(rms(r2.r, 0.f, 1.f) > 0.2f * rms(r2.l, 0.f, 1.f), "couple=1: L se mezcla en R");
	}
	printf("Decay\n");
	{
		Params P = base(); P.decay = 0.2f;
		float s = rms(impulse(P, 3.f).l, 1.5f, 2.f);
		P.decay = 0.85f;
		float l = rms(impulse(P, 3.f).l, 1.5f, 2.f);
		CHECK(l > 10.f * s, "más decay = cola más larga (%.2e vs %.2e)", l, s);
		P.decay = 1.f;
		Result r = impulse(P, 12.f);
		float late = rms(r.l, 10.f, 12.f);
		CHECK(r.finite && r.peak < 2.5f, "super-infinito acotado (pico %.2f)", r.peak);
		CHECK(late > 1e-3f, "super-infinito se mantiene (rms %.2e a 10 s)", late);
	}
	printf("Color\n");
	{
		// energía de agudos (diferencia entre muestras) relativa a la total, tarde en la cola
		auto bright = [](const std::vector<float>& v) {
			double hf = 0, all = 0; int a = (int) (1.0f * SR), b = (int) (1.5f * SR);
			for (int i = a; i < b; i++) { double d = v[i] - v[i - 1]; hf += d * d; all += (double) v[i] * v[i]; }
			return (float) (hf / std::max(all, 1e-20));
		};
		Params P = base(); P.decay = 0.8f;
		for (int c = 0; c < 2; c++) P.ch[c].color = 0.1f;
		float dark = bright(impulse(P, 1.6f).l);
		for (int c = 0; c < 2; c++) P.ch[c].color = COLOR_NEUTRAL;
		float mid = bright(impulse(P, 1.6f).l);
		for (int c = 0; c < 2; c++) P.ch[c].color = 1.f;
		Result rb = impulse(P, 1.6f);
		float br = bright(rb.l);
		CHECK(dark < mid && mid < br, "oscuro < neutro < brillante (%.3f / %.3f / %.3f)", dark, mid, br);
		CHECK(rb.finite && rb.peak < 2.5f, "brillante sigue acotado (%.2f)", rb.peak);
	}
	printf("Barrido de todos los parámetros (estabilidad)\n");
	{
		bool ok = true; float worst = 0;
		for (float pl : {0.f, 0.5f, 1.f}) for (float sz : {0.f, 0.5f, 1.f}) for (float dc : {0.f, 0.9f, 1.f})
		for (float co : {0.f, 1.f}) for (float cp : {0.f, 1.f}) for (float df : {0.f, 1.f}) {
			Params P;
			P.ch[0].plexus = pl; P.ch[0].size = sz; P.ch[0].color = co; P.ch[1].plexus = 1.f - pl; P.ch[1].size = 1.f - sz; P.ch[1].color = 1.f - co;
			P.decay = dc; P.couple = cp; P.diffuse = df;
			Result r = impulse(P, 0.6f, true, 100);
			if (!r.finite) ok = false;
			worst = std::max(worst, r.peak);
		}
		CHECK(ok && worst < 5.f, "216 combinaciones finitas y acotadas (peor pico %.2f)", worst);
	}

	printf(fails ? "\n%d FALLOS\n" : "\nTodo OK\n", fails);
	return fails ? 1 : 0;
}
