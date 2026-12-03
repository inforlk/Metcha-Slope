// Núcleo DSP de Metcha Slope (canal de función y curva). Sin dependencias de UI.
#pragma once
#include <cmath>
#include <math.hpp>
#include <dsp/digital.hpp>

namespace metcha {

using namespace rack;


// Nivel máximo de la función en modo disparado (como una salida unity de 0-8 V).
static constexpr float PEAK_V = 8.f;
// Rango del knob de tiempo: 0,5 ms ... 0,5 ms * 2^19 ≈ 4,4 min (con CV llega a 25 min).
// Con RISE y FALL al mínimo, el ciclo dura 1 ms: 1 kHz, como el original.
static constexpr float TIME_MIN = 0.0005f;
static constexpr float TIME_OCTAVES = 19.f;
// Límites absolutos de tiempo con CV aplicado.
static constexpr float TIME_CLAMP_MIN = 0.00005f; // con BOTH CV positivo pasa de 1 kHz
static constexpr float TIME_CLAMP_MAX = 1500.f; // 25 minutos

// ---------------------------------------------------------------- curva
// La función se calcula en un dominio lineal x ∈ [0,1] que avanza a velocidad
// constante. La salida es shape(x): c < 0 → logarítmica, c = 0 → lineal,
// c > 0 → exponencial (y en el extremo, "hiper-exponencial").
// Fuera de [0,1] se usa la identidad (la curva es continua en 0 y 1), así la
// entrada Signal puede llevar cualquier tensión.
struct Curve {
	float k = 0.f;    // curvatura (siempre ≥ 0)
	bool log = false; // true: rama logarítmica
	float ek1 = 0.f;  // e^k - 1

	void set(float c) {
		c = math::clamp(c, -1.f, 1.f);
		log = (c < 0.f);
		// Más curvatura en la zona exponencial para llegar a "hiper-exp".
		k = log ? (-c * 6.f) : (c * 9.f);
		ek1 = std::expm1(k);
	}

	float expShape(float x) const {
		return (k < 1e-4f) ? x : std::expm1(k * x) / ek1;
	}
	float expInv(float y) const {
		return (k < 1e-4f) ? y : std::log1p(y * ek1) / k;
	}

	float shape(float x) const {
		if (x <= 0.f || x >= 1.f)
			return x;
		return log ? 1.f - expShape(1.f - x) : expShape(x);
	}
	float inverse(float y) const {
		if (y <= 0.f || y >= 1.f)
			return y;
		return log ? 1.f - expInv(1.f - y) : expInv(y);
	}
};

// ---------------------------------------------------------------- canal de función
struct FunctionGenerator {
	float x = 0.f;           // estado en el dominio lineal (1.0 = PEAK_V)
	bool triggered = false;  // ciclo disparado en curso (subiendo hasta el pico)
	bool rising = false;
	bool falling = false;
	bool eor = false;        // End Of Rise: alto durante la bajada (del pico al final). En reposo: bajo.
	bool eoc = true;         // End Of Cycle: alto en reposo; sube al final de la bajada, baja al subir.
	float carry = 0.f;       // tiempo sobrante al llegar a un extremo (mantiene la afinación a audio)
	dsp::SchmittTrigger trigger;
	dsp::PulseGenerator eocPulse; // garantiza un pulso EOC audible al hacer ciclos

	void reset() {
		x = 0.f;
		triggered = rising = falling = eor = false;
		eoc = true;
		carry = 0.f;
	}

	// Devuelve la tensión de salida (unity).
	float process(float dtIn, float trigV, bool sigConnected, float sigV,
	              float riseTime, float fallTime, const Curve& curve, bool cycle) {
		float dt = dtIn + carry;
		carry = 0.f;

		// Disparo: se ignora durante la subida, se acepta durante la bajada o en reposo.
		bool trig = trigger.process(trigV, 1.f, 2.5f);
		if (trig && !rising)
			triggered = true;

		// Destino en el dominio lineal
		float target;
		if (triggered) {
			target = 1.f;
		}
		else {
			float s = sigConnected ? sigV : 0.f;
			target = curve.inverse(s / PEAK_V);
		}

		// Modo ciclo: cuando la función está en reposo, se redispara sola.
		if (cycle && !triggered && !rising && std::fabs(x - target) < 1e-6f) {
			// Si la entrada Signal está por encima del pico no hay nada que recorrer.
			if (target < 1.f) {
				triggered = true;
				target = 1.f;
			}
		}

		rising = falling = false;

		if (x < target) {
			x += dt / riseTime;
			rising = true;
			if (x >= target - 1e-6f) {
				// Fin de la subida: el tiempo sobrante pasa al siguiente sample
				carry = std::max(x - target, 0.f) * riseTime;
				x = target;
				triggered = false;
			}
		}
		else if (x > target) {
			x -= dt / fallTime;
			falling = true;
			if (x <= target + 1e-6f) {
				// Fin de la bajada
				carry = std::max(target - x, 0.f) * fallTime;
				x = target;
				eocPulse.trigger(std::min(1e-3f, 0.25f * (riseTime + fallTime)));
			}
		}
		if (!cycle && !triggered && !rising && !falling)
			carry = 0.f;

		eor = falling;
		eoc = !rising && !falling;

		return curve.shape(x) * PEAK_V;
	}

	bool eocOut(float dt) {
		bool pulse = eocPulse.process(dt);
		return eoc || pulse;
	}
};

// Tiempo de una etapa (s). knob ∈ [0,1]; linCv: CV RISE/FALL (V); bothCv: CV BOTH (V).
inline float computeTime(float knob, float linCv, float bothCv) {
	// CV lineal sumado al knob: ±8 V recorren el rango completo. + = más largo.
	float k = knob + linCv / 8.f;
	float t = TIME_MIN * std::exp2(k * TIME_OCTAVES);
	// BOTH: exponencial, 1 octava de tiempo por voltio. + = más rápido.
	t *= std::exp2(-bothCv);
	return math::clamp(t, TIME_CLAMP_MIN, TIME_CLAMP_MAX);
}

// Bus SUM / INV / OR. Un canal con su salida variable conectada sale del bus.
struct BusOut {
	float sum, inv, orV;
};
inline BusOut mixBus(const float var[4], const bool patched[4]) {
	float sum = 0.f, orV = 0.f;
	for (int i = 0; i < 4; i++) {
		if (patched[i])
			continue;
		sum += var[i];
		orV = std::max(orV, var[i]);
	}
	sum = math::clamp(sum, -10.f, 10.f);
	return {sum, -sum, math::clamp(orV, 0.f, 10.f)};
}

} // namespace metcha
