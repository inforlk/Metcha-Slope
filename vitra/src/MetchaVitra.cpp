// Metcha Vitra: texturizador espacial estéreo (entre reverb y eco multi-tap).
//
// Controles:
//   LEVEL   ganancia de entrada (unidad a las 2:30, más allá satura)
//   MIX     seco / húmedo (+ CV)
//   SIZE    tamaño de sala / tiempo de eco (+ atenuverter y CV)
//   DIFFUSE filtro + primeras reflexiones (+ CV)
//   COUPLE  de dual mono a L/R entrelazados (+ CV)
//   PLEXUS  número de rutas de realimentación y cuánto se enredan (+ atenuverter y CV)
//   DECAY   realimentación, super-infinito al máximo (+ atenuverter y CV)
//   COLOR   oscurece a la izquierda de la 1:00, aclara a la derecha (+ atenuverter y CV)
//   SEND    gate: con gate bajo la entrada no entra en la red (normalizado a alto)
//   CV OUT  seguidor de envolvente de las salidas
//   SKEW    pulsar y mantener + girar PLEXUS / SIZE / COLOR = cantidad de skew.
//           Pulsación corta: amarillo (L y R en sentido inverso) <-> verde (mismo sentido).
//           Mantener 1 s sin girar nada: borra el skew (luz apagada).
//
// Entradas y salidas: L[M] = mono. Sin R conectado, la entrada L alimenta ambos
// lados; sin la salida R conectada, la salida L da la suma mono.

#include "plugin.hpp"
#include "VitraLayout.hpp"
#include "VitraDSP.hpp"

using namespace metcha::vitra;

struct MetchaVitra : Module {
	enum ParamId {
		LEVEL_PARAM, MIX_PARAM, SIZE_PARAM, SIZE_ATT_PARAM, DIFFUSE_PARAM, COUPLE_PARAM,
		PLEXUS_PARAM, PLEXUS_ATT_PARAM, DECAY_PARAM, DECAY_ATT_PARAM, COLOR_PARAM, COLOR_ATT_PARAM,
		SKEW_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		IN_L_INPUT, IN_R_INPUT, MIX_INPUT, SIZE_INPUT, DIFFUSE_INPUT, COUPLE_INPUT,
		PLEXUS_INPUT, DECAY_INPUT, COLOR_INPUT, SEND_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		OUT_L_OUTPUT, OUT_R_OUTPUT, CV_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		ENUMS(SIZE_LIGHTS, 4 * 3),
		ENV_LIGHT,
		ENUMS(SKEW_LIGHT, 2),   // amarillo, verde
		LIGHTS_LEN
	};

	enum SkewMode { SKEW_OFF, SKEW_INVERSE, SKEW_TANDEM };
	enum SkewTarget { SK_PLEXUS, SK_SIZE, SK_COLOR, SK_LEN };

	Plexus net;
	Envelope env;
	float sendGain = 1.f;
	float envOut = 0.f;

	// Skew
	int skewMode = SKEW_OFF;
	float skew[SK_LEN] = {};
	bool skewHeld = false, skewTurned = false;
	float skewHoldTime = 0.f;
	float skewAtPress[SK_LEN] = {}, knobAtPress[SK_LEN] = {};
	const int skewParam[SK_LEN] = {PLEXUS_PARAM, SIZE_PARAM, COLOR_PARAM};

	dsp::ClockDivider lightDivider, uiDivider;

	MetchaVitra() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		configParam(LEVEL_PARAM, 0.f, 1.f, 0.6f, "Input level (unity at 75%, above = boost / clipping)", "%", 0.f, 100.f);
		configParam(MIX_PARAM, 0.f, 1.f, 0.5f, "Mix (dry / wet)", "% wet", 0.f, 100.f);
		configParam(SIZE_PARAM, 0.f, 1.f, 0.5f, "Size", " ms", VSIZE_MAX / VSIZE_MIN, VSIZE_MIN * 1000.f);
		configParam(SIZE_ATT_PARAM, -1.f, 1.f, 0.f, "Size CV attenuverter", "%", 0.f, 100.f);
		configParam(DIFFUSE_PARAM, 0.f, 1.f, 0.3f, "Diffuse (sharp / soft)", "%", 0.f, 100.f);
		configParam(COUPLE_PARAM, 0.f, 1.f, 0.3f, "Couple (dual mono / interlaced)", "%", 0.f, 100.f);
		configParam(PLEXUS_PARAM, 0.f, 1.f, 0.3f, "Plexus (reverb / echo)", "%", 0.f, 100.f);
		configParam(PLEXUS_ATT_PARAM, -1.f, 1.f, 0.f, "Plexus CV attenuverter", "%", 0.f, 100.f);
		configParam(DECAY_PARAM, 0.f, 1.f, 0.5f, "Decay (max = super-infinite)", "%", 0.f, 100.f);
		configParam(DECAY_ATT_PARAM, -1.f, 1.f, 0.f, "Decay CV attenuverter", "%", 0.f, 100.f);
		configParam(COLOR_PARAM, 0.f, 1.f, COLOR_NEUTRAL, "Color (dark / bright, neutral at 1:00)", "%", 0.f, 100.f);
		configParam(COLOR_ATT_PARAM, -1.f, 1.f, 0.f, "Color CV attenuverter", "%", 0.f, 100.f);
		configButton(SKEW_PARAM, "Skew (tap: inverse / tandem, hold + turn Plexus/Size/Color: amount, hold 1 s: clear)");

		configInput(IN_L_INPUT, "Left / mono");
		configInput(IN_R_INPUT, "Right");
		configInput(MIX_INPUT, "Mix CV");
		configInput(SIZE_INPUT, "Size CV");
		configInput(DIFFUSE_INPUT, "Diffuse CV");
		configInput(COUPLE_INPUT, "Couple CV");
		configInput(PLEXUS_INPUT, "Plexus CV");
		configInput(DECAY_INPUT, "Decay CV");
		configInput(COLOR_INPUT, "Color CV");
		configInput(SEND_INPUT, "Send gate (normalled high)");
		configOutput(OUT_L_OUTPUT, "Left / mono sum");
		configOutput(OUT_R_OUTPUT, "Right");
		configOutput(CV_OUTPUT, "Envelope follower");

		configLight(ENV_LIGHT, "Envelope");
		configLight(SKEW_LIGHT, "Skew (yellow = inverse, green = tandem)");

		configBypass(IN_L_INPUT, OUT_L_OUTPUT);
		configBypass(IN_R_INPUT, OUT_R_OUTPUT);

		lightDivider.setDivision(64);
		uiDivider.setDivision(32);
		net.setSampleRate(48000.f);
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		net.setSampleRate(e.sampleRate);
	}

	void onReset() override {
		net.clear();
		skewMode = SKEW_OFF;
		for (int k = 0; k < SK_LEN; k++) skew[k] = 0.f;
	}

	json_t* dataToJson() override {
		json_t* root = json_object();
		json_object_set_new(root, "skewMode", json_integer(skewMode));
		json_t* a = json_array();
		for (int k = 0; k < SK_LEN; k++) json_array_append_new(a, json_real(skew[k]));
		json_object_set_new(root, "skew", a);
		return root;
	}

	void dataFromJson(json_t* root) override {
		json_t* m = json_object_get(root, "skewMode");
		if (m) skewMode = math::clamp((int) json_integer_value(m), 0, 2);
		json_t* a = json_object_get(root, "skew");
		if (a)
			for (int k = 0; k < SK_LEN; k++) {
				json_t* v = json_array_get(a, k);
				if (v) skew[k] = math::clamp((float) json_number_value(v), -0.5f, 0.5f);
			}
	}

	// Botón SKEW: mantener + girar = cantidad; corto = cambiar modo; largo = borrar.
	void updateSkew(float dt) {
		bool pressed = params[SKEW_PARAM].getValue() > 0.5f;
		if (pressed && !skewHeld) {
			skewHeld = true;
			skewTurned = false;
			skewHoldTime = 0.f;
			for (int k = 0; k < SK_LEN; k++) {
				knobAtPress[k] = params[skewParam[k]].getValue();
				skewAtPress[k] = skew[k];
			}
		}
		if (pressed) {
			skewHoldTime += dt;
			for (int k = 0; k < SK_LEN; k++) {
				float d = params[skewParam[k]].getValue() - knobAtPress[k];
				if (std::fabs(d) > 1e-4f) {
					skewTurned = true;
					skew[k] = math::clamp(skewAtPress[k] + d, -0.5f, 0.5f);
				}
			}
			if (skewTurned && skewMode == SKEW_OFF) skewMode = SKEW_INVERSE;
		}
		if (!pressed && skewHeld) {
			skewHeld = false;
			// el knob vuelve a donde estaba: mientras se mantiene el botón solo ajusta el skew
			for (int k = 0; k < SK_LEN; k++)
				params[skewParam[k]].setValue(knobAtPress[k]);
			if (!skewTurned) {
				if (skewHoldTime >= 1.f) {
					skewMode = SKEW_OFF;
					for (int k = 0; k < SK_LEN; k++) skew[k] = 0.f;
				}
				else if (skewMode == SKEW_INVERSE) skewMode = SKEW_TANDEM;
				else skewMode = SKEW_INVERSE;
			}
		}
	}

	// Valor de knob + CV atenuvertido (±5 V con atenuverter al máximo = todo el recorrido).
	float knobCv(int knob, int att, int in) {
		float v = skewHeld ? knobAtPress[knob == PLEXUS_PARAM ? SK_PLEXUS : knob == SIZE_PARAM ? SK_SIZE : SK_COLOR]
		                   : params[knob].getValue();
		if (att >= 0)
			v += params[att].getValue() * inputs[in].getVoltage() / 5.f;
		else
			v += inputs[in].getVoltage() / 10.f;
		return v;
	}

	void process(const ProcessArgs& args) override {
		if (uiDivider.process())
			updateSkew(args.sampleTime * uiDivider.getDivision());

		// --- parámetros
		Params P;
		float plexus = knobCv(PLEXUS_PARAM, PLEXUS_ATT_PARAM, PLEXUS_INPUT);
		float size = knobCv(SIZE_PARAM, SIZE_ATT_PARAM, SIZE_INPUT);
		float color = knobCv(COLOR_PARAM, COLOR_ATT_PARAM, COLOR_INPUT);
		float sgnL = (skewMode == SKEW_OFF) ? 0.f : (skewMode == SKEW_INVERSE ? -1.f : 1.f);
		float sgnR = (skewMode == SKEW_OFF) ? 0.f : 1.f;
		P.ch[0].plexus = clamp01(plexus + sgnL * skew[SK_PLEXUS]);
		P.ch[1].plexus = clamp01(plexus + sgnR * skew[SK_PLEXUS]);
		P.ch[0].size = clamp01(size + sgnL * skew[SK_SIZE]);
		P.ch[1].size = clamp01(size + sgnR * skew[SK_SIZE]);
		P.ch[0].color = clamp01(color + sgnL * skew[SK_COLOR]);
		P.ch[1].color = clamp01(color + sgnR * skew[SK_COLOR]);
		P.decay = clamp01(params[DECAY_PARAM].getValue() + params[DECAY_ATT_PARAM].getValue() * inputs[DECAY_INPUT].getVoltage() / 5.f);
		P.diffuse = clamp01(params[DIFFUSE_PARAM].getValue() + inputs[DIFFUSE_INPUT].getVoltage() / 10.f);
		P.couple = clamp01(params[COUPLE_PARAM].getValue() + inputs[COUPLE_INPUT].getVoltage() / 10.f);
		float mix = clamp01(params[MIX_PARAM].getValue() + inputs[MIX_INPUT].getVoltage() / 10.f);

		// --- entrada (L normalizada a R) con nivel y saturación suave
		float inL = inputs[IN_L_INPUT].getVoltage();
		float inR = inputs[IN_R_INPUT].isConnected() ? inputs[IN_R_INPUT].getVoltage() : inL;
		float lv = params[LEVEL_PARAM].getValue() / 0.75f;
		float gain = lv * lv;                       // unidad a las 2:30, hasta +5 dB
		float x[2] = {soft(inL * gain / 5.f), soft(inR * gain / 5.f)};

		// --- send gate (rampa de 2 ms para no hacer clics)
		bool send = inputs[SEND_INPUT].getNormalVoltage(10.f) >= 1.f;
		float aSend = 1.f - std::exp(-args.sampleTime / 0.002f);
		sendGain += aSend * ((send ? 1.f : 0.f) - sendGain);
		float toNet[2] = {x[0] * sendGain, x[1] * sendGain};

		float wet[2];
		net.process(toNet, wet, P);

		// --- mezcla de potencia constante
		float dryG = std::cos(mix * PI * 0.5f), wetG = std::sin(mix * PI * 0.5f);
		float outL = 5.f * (x[0] * dryG + wet[0] * wetG * 1.6f);
		float outR = 5.f * (x[1] * dryG + wet[1] * wetG * 1.6f);
		outL = 10.f * std::tanh(outL / 10.f);
		outR = 10.f * std::tanh(outR / 10.f);
		if (!outputs[OUT_R_OUTPUT].isConnected())
			outL = 0.5f * (outL + outR);
		outputs[OUT_L_OUTPUT].setVoltage(outL);
		outputs[OUT_R_OUTPUT].setVoltage(outR);

		// --- CV OUT: envolvente de las salidas, 0..10 V
		float e = env.process(std::max(std::fabs(outL), std::fabs(outR)), args.sampleRate);
		envOut = math::clamp(e * 1.6f, 0.f, 10.f);
		outputs[CV_OUTPUT].setVoltage(envOut);

		// --- luces
		if (lightDivider.process()) {
			float ldt = args.sampleTime * lightDivider.getDivision();
			lights[ENV_LIGHT].setBrightnessSmooth(envOut / 8.f, ldt);
			lights[SKEW_LIGHT + 0].setBrightness(skewMode == SKEW_INVERSE ? 1.f : 0.f);
			lights[SKEW_LIGHT + 1].setBrightness(skewMode == SKEW_TANDEM ? 1.f : 0.f);
			// Ventana de SIZE: las barras se encienden según el tamaño (de abajo a arriba)
			// y cambian de color: cian (sala pequeña) -> verde -> ámbar -> rojo (eco largo).
			float s = 0.5f * (P.ch[0].size + P.ch[1].size);
			float rgb[3];
			sizeColor(s, rgb);
			float act = 0.35f + 0.65f * math::clamp(envOut / 6.f, 0.f, 1.f);
			for (int i = 0; i < 4; i++) {
				int bar = 3 - i;    // la barra 3 es la de abajo
				float lit = math::clamp(s * 4.f - i + 0.25f, 0.f, 1.f);
				lit = std::max(lit, i == 0 ? 1.f : 0.f) * act;
				for (int c = 0; c < 3; c++)
					lights[SIZE_LIGHTS + bar * 3 + c].setBrightnessSmooth(rgb[c] * lit, ldt);
			}
		}
	}

	static void sizeColor(float s, float rgb[3]) {
		const float stops[4][3] = {{0.2f, 0.95f, 0.9f}, {0.4f, 1.f, 0.3f}, {1.f, 0.75f, 0.1f}, {1.f, 0.2f, 0.15f}};
		float t = clamp01(s) * 3.f;
		int i = std::min((int) t, 2);
		float f = t - i;
		for (int c = 0; c < 3; c++) rgb[c] = stops[i][c] + (stops[i + 1][c] - stops[i][c]) * f;
	}
};

// ================================================================ widgets
template <typename TBase>
struct RoundRectLight : TBase {
	void drawBackground(const widget::Widget::DrawArgs& args) override {
		nvgBeginPath(args.vg);
		float r = std::min(this->box.size.x, this->box.size.y) / 2.f;
		nvgRoundedRect(args.vg, 0, 0, this->box.size.x, this->box.size.y, r);
		if (this->bgColor.a > 0.f) { nvgFillColor(args.vg, this->bgColor); nvgFill(args.vg); }
	}
	void drawLight(const widget::Widget::DrawArgs& args) override {
		if (this->color.a > 0.f) {
			nvgBeginPath(args.vg);
			float r = std::min(this->box.size.x, this->box.size.y) / 2.f;
			nvgRoundedRect(args.vg, 0, 0, this->box.size.x, this->box.size.y, r);
			nvgFillColor(args.vg, this->color);
			nvgFill(args.vg);
		}
	}
};

template <typename TBase = GrayModuleLightWidget>
struct TYellowGreenLight : TBase {
	TYellowGreenLight() {
		this->addBaseColor(SCHEME_YELLOW);
		this->addBaseColor(SCHEME_GREEN);
	}
};

struct VitraKnob : app::SvgKnob {
	widget::SvgWidget* bg;
	VitraKnob() {
		minAngle = -0.83f * M_PI;
		maxAngle = 0.83f * M_PI;
		bg = new widget::SvgWidget;
		fb->addChildBelow(bg, tw);
	}
	void load(const std::string& name) {
		setSvg(Svg::load(asset::plugin(pluginInstance, "res/components/" + name + ".svg")));
		bg->setSvg(Svg::load(asset::plugin(pluginInstance, "res/components/" + name + "_bg.svg")));
	}
};
struct VitraKnobLarge : VitraKnob { VitraKnobLarge() { load("VitraKnobLarge"); } };
struct VitraKnobMedium : VitraKnob { VitraKnobMedium() { load("VitraKnobMedium"); } };
struct VitraKnobSmall : VitraKnob { VitraKnobSmall() { load("VitraKnobSmall"); } };

struct VitraPad : app::SvgSwitch {
	VitraPad() {
		momentary = true;
		addFrame(Svg::load(asset::plugin(pluginInstance, "res/components/VitraPad_0.svg")));
		addFrame(Svg::load(asset::plugin(pluginInstance, "res/components/VitraPad_1.svg")));
	}
};

struct MetchaVitraWidget : ModuleWidget {
	MetchaVitraWidget(MetchaVitra* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/MetchaVitra.svg")));

		addChild(createWidget<ScrewBlack>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewBlack>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewBlack>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewBlack>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		using M = MetchaVitra;
		namespace L = vitra_layout;

		addParam(createParamCentered<VitraKnobMedium>(L::LEVEL_PARAM, module, M::LEVEL_PARAM));
		addParam(createParamCentered<VitraKnobMedium>(L::MIX_PARAM, module, M::MIX_PARAM));
		addParam(createParamCentered<VitraKnobLarge>(L::SIZE_PARAM, module, M::SIZE_PARAM));
		addParam(createParamCentered<VitraKnobSmall>(L::SIZE_ATT_PARAM, module, M::SIZE_ATT_PARAM));
		addParam(createParamCentered<VitraKnobSmall>(L::DIFFUSE_PARAM, module, M::DIFFUSE_PARAM));
		addParam(createParamCentered<VitraKnobSmall>(L::COUPLE_PARAM, module, M::COUPLE_PARAM));
		addParam(createParamCentered<VitraKnobMedium>(L::PLEXUS_PARAM, module, M::PLEXUS_PARAM));
		addParam(createParamCentered<VitraKnobSmall>(L::PLEXUS_ATT_PARAM, module, M::PLEXUS_ATT_PARAM));
		addParam(createParamCentered<VitraKnobMedium>(L::DECAY_PARAM, module, M::DECAY_PARAM));
		addParam(createParamCentered<VitraKnobSmall>(L::DECAY_ATT_PARAM, module, M::DECAY_ATT_PARAM));
		addParam(createParamCentered<VitraKnobMedium>(L::COLOR_PARAM, module, M::COLOR_PARAM));
		addParam(createParamCentered<VitraKnobSmall>(L::COLOR_ATT_PARAM, module, M::COLOR_ATT_PARAM));
		addParam(createParamCentered<VitraPad>(L::SKEW_PARAM, module, M::SKEW_PARAM));

		addInput(createInputCentered<PJ301MPort>(L::IN_L_INPUT, module, M::IN_L_INPUT));
		addInput(createInputCentered<PJ301MPort>(L::IN_R_INPUT, module, M::IN_R_INPUT));
		addInput(createInputCentered<PJ301MPort>(L::MIX_INPUT, module, M::MIX_INPUT));
		addInput(createInputCentered<PJ301MPort>(L::SIZE_INPUT, module, M::SIZE_INPUT));
		addInput(createInputCentered<PJ301MPort>(L::DIFFUSE_INPUT, module, M::DIFFUSE_INPUT));
		addInput(createInputCentered<PJ301MPort>(L::COUPLE_INPUT, module, M::COUPLE_INPUT));
		addInput(createInputCentered<PJ301MPort>(L::PLEXUS_INPUT, module, M::PLEXUS_INPUT));
		addInput(createInputCentered<PJ301MPort>(L::DECAY_INPUT, module, M::DECAY_INPUT));
		addInput(createInputCentered<PJ301MPort>(L::COLOR_INPUT, module, M::COLOR_INPUT));
		addInput(createInputCentered<PJ301MPort>(L::SEND_INPUT, module, M::SEND_INPUT));
		addOutput(createOutputCentered<PJ301MPort>(L::OUT_L_OUTPUT, module, M::OUT_L_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(L::OUT_R_OUTPUT, module, M::OUT_R_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(L::CV_OUTPUT, module, M::CV_OUTPUT));

		const math::Vec bars[4] = {L::SIZE_LIGHT_0, L::SIZE_LIGHT_1, L::SIZE_LIGHT_2, L::SIZE_LIGHT_3};
		for (int i = 0; i < 4; i++) {
			auto* l = createLightCentered<RoundRectLight<RedGreenBlueLight>>(bars[i], module, M::SIZE_LIGHTS + 3 * i);
			l->box.size = L::BAR_SIZE;
			l->box.pos = bars[i].minus(L::BAR_SIZE.div(2));
			addChild(l);
		}
		auto* envL = createLightCentered<RoundRectLight<RedLight>>(L::ENV_LIGHT, module, M::ENV_LIGHT);
		envL->box.size = L::LED_SIZE;
		envL->box.pos = L::ENV_LIGHT.minus(L::LED_SIZE.div(2));
		addChild(envL);
		auto* skL = createLightCentered<RoundRectLight<TYellowGreenLight<>>>(L::SKEW_LIGHT, module, M::SKEW_LIGHT);
		skL->box.size = L::LED_SIZE;
		skL->box.pos = L::SKEW_LIGHT.minus(L::LED_SIZE.div(2));
		addChild(skL);
	}
};

Model* modelMetchaVitra = createModel<MetchaVitra, MetchaVitraWidget>("MetchaVitra");
