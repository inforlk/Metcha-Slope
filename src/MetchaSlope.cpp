// Metcha Slope: generador de funciones dual analógico-style para VCV Rack 2.
//
// Canales 1 y 4: generadores de función (rise/fall, curva log-lin-exp, cycle,
//                trigger, slew de la entrada Signal, EOR / EOC).
// Canales 2 y 3: atenuverters con entrada normalizada a +10 V y +5 V.
// Bus:           SUM, INV y OR de las cuatro salidas variables. Al conectar una
//                salida variable, ese canal sale del bus.

#include "plugin.hpp"
#include "layout.hpp"
#include "FunctionGenerator.hpp"

using namespace metcha;

// ================================================================ módulo
struct MetchaSlope : Module {
	enum ParamId {
		RISE1_PARAM, FALL1_PARAM, CURVE1_PARAM, CYCLE1_PARAM,
		RISE4_PARAM, FALL4_PARAM, CURVE4_PARAM, CYCLE4_PARAM,
		ATT1_PARAM, ATT2_PARAM, ATT3_PARAM, ATT4_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		TRIG1_INPUT, SIG1_INPUT, RISE1_INPUT, BOTH1_INPUT, FALL1_INPUT, CYCLE1_INPUT,
		TRIG4_INPUT, SIG4_INPUT, RISE4_INPUT, BOTH4_INPUT, FALL4_INPUT, CYCLE4_INPUT,
		SIG2_INPUT, SIG3_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		UNITY1_OUTPUT, EOR_OUTPUT,
		UNITY4_OUTPUT, EOC_OUTPUT,
		OUT1_OUTPUT, OUT2_OUTPUT, OUT3_OUTPUT, OUT4_OUTPUT,
		SUM_OUTPUT, INV_OUTPUT, OR_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		ENUMS(OUT1_LIGHT, 2), ENUMS(OUT2_LIGHT, 2), ENUMS(OUT3_LIGHT, 2), ENUMS(OUT4_LIGHT, 2),
		ENUMS(SUM_LIGHT, 2),
		ENUMS(UNITY1_LIGHT, 2), ENUMS(UNITY4_LIGHT, 2),
		EOR_LIGHT, EOC_LIGHT,
		CYCLE1_LIGHT, CYCLE4_LIGHT,
		LIGHTS_LEN
	};

	FunctionGenerator fg[2];
	Curve curve[2];
	dsp::ClockDivider lightDivider;
	dsp::ClockDivider curveDivider;

	// Indices por canal de función (0 = canal 1, 1 = canal 4)
	struct ChannelIds {
		int rise, fall, curve, cycle;
		int trigIn, sigIn, riseIn, bothIn, fallIn, cycleIn;
		int unityOut, gateOut, varOut, gateLight, cycleLight;
	};
	const ChannelIds ids[2] = {
		{RISE1_PARAM, FALL1_PARAM, CURVE1_PARAM, CYCLE1_PARAM,
		 TRIG1_INPUT, SIG1_INPUT, RISE1_INPUT, BOTH1_INPUT, FALL1_INPUT, CYCLE1_INPUT,
		 UNITY1_OUTPUT, EOR_OUTPUT, OUT1_OUTPUT, EOR_LIGHT, CYCLE1_LIGHT},
		{RISE4_PARAM, FALL4_PARAM, CURVE4_PARAM, CYCLE4_PARAM,
		 TRIG4_INPUT, SIG4_INPUT, RISE4_INPUT, BOTH4_INPUT, FALL4_INPUT, CYCLE4_INPUT,
		 UNITY4_OUTPUT, EOC_OUTPUT, OUT4_OUTPUT, EOC_LIGHT, CYCLE4_LIGHT},
	};

	MetchaSlope() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		for (int c = 0; c < 2; c++) {
			std::string n = (c == 0) ? "1" : "4";
			// Display: segundos = 0.001 * 2^(14·v) = 0.001 * 16384^v
			configParam(ids[c].rise, 0.f, 1.f, 0.5f, "Rise " + n, " s", std::pow(2.f, TIME_OCTAVES), TIME_MIN);
			configParam(ids[c].fall, 0.f, 1.f, 0.5f, "Fall " + n, " s", std::pow(2.f, TIME_OCTAVES), TIME_MIN);
			configParam(ids[c].curve, -1.f, 1.f, 0.f, "Curve " + n + " (log / lin / exp)", "%", 0.f, 100.f);
			configSwitch(ids[c].cycle, 0.f, 1.f, 0.f, "Cycle " + n, {"Off", "On"});

			configInput(ids[c].trigIn, "Trigger " + n);
			configInput(ids[c].sigIn, "Signal " + n + " (slew)");
			configInput(ids[c].riseIn, "Rise " + n + " CV (linear, + = longer)");
			configInput(ids[c].bothIn, "Both " + n + " CV (exponential, + = faster)");
			configInput(ids[c].fallIn, "Fall " + n + " CV (linear, + = longer)");
			configInput(ids[c].cycleIn, "Cycle " + n + " gate");
			configOutput(ids[c].unityOut, "Unity " + n);
		}
		configOutput(EOR_OUTPUT, "End of Rise (channel 1)");
		configOutput(EOC_OUTPUT, "End of Cycle (channel 4)");

		configParam(ATT1_PARAM, -1.f, 1.f, 0.f, "Attenuverter 1", "%", 0.f, 100.f);
		configParam(ATT2_PARAM, -2.f, 2.f, 0.f, "Attenuverter 2 (gain up to x2)", "%", 0.f, 100.f);
		configParam(ATT3_PARAM, -2.f, 2.f, 0.f, "Attenuverter 3 (gain up to x2)", "%", 0.f, 100.f);
		configParam(ATT4_PARAM, -1.f, 1.f, 0.f, "Attenuverter 4", "%", 0.f, 100.f);
		configInput(SIG2_INPUT, "Signal 2 (normalled to +10 V)");
		configInput(SIG3_INPUT, "Signal 3 (normalled to +5 V)");

		configOutput(OUT1_OUTPUT, "Variable 1 (patching removes it from the bus)");
		configOutput(OUT2_OUTPUT, "Variable 2 (patching removes it from the bus)");
		configOutput(OUT3_OUTPUT, "Variable 3 (patching removes it from the bus)");
		configOutput(OUT4_OUTPUT, "Variable 4 (patching removes it from the bus)");
		configOutput(SUM_OUTPUT, "SUM");
		configOutput(INV_OUTPUT, "INV (inverted SUM)");
		configOutput(OR_OUTPUT, "OR (maximum, 0-10 V)");

		configBypass(SIG1_INPUT, UNITY1_OUTPUT);
		configBypass(SIG4_INPUT, UNITY4_OUTPUT);

		lightDivider.setDivision(32);
		curveDivider.setDivision(16);
		for (int c = 0; c < 2; c++)
			curve[c].set(0.f);
	}

	void onReset() override {
		for (int c = 0; c < 2; c++)
			fg[c].reset();
	}

	void process(const ProcessArgs& args) override {
		const float dt = args.sampleTime;
		float var[4];

		if (curveDivider.process()) {
			for (int c = 0; c < 2; c++)
				curve[c].set(params[ids[c].curve].getValue());
		}

		// --- canales de función (1 y 4)
		float func[2];
		for (int c = 0; c < 2; c++) {
			const ChannelIds& id = ids[c];
			float both = inputs[id.bothIn].getVoltage();
			float riseT = computeTime(params[id.rise].getValue(), inputs[id.riseIn].getVoltage(), both);
			float fallT = computeTime(params[id.fall].getValue(), inputs[id.fallIn].getVoltage(), both);
			bool cycle = params[id.cycle].getValue() > 0.5f || inputs[id.cycleIn].getVoltage() >= 2.5f;

			func[c] = fg[c].process(dt,
			                        inputs[id.trigIn].getVoltage(),
			                        inputs[id.sigIn].isConnected(), inputs[id.sigIn].getVoltage(),
			                        riseT, fallT, curve[c], cycle);
			outputs[id.unityOut].setVoltage(func[c]);
		}
		bool eor = fg[0].eor;
		bool eoc = fg[1].eocOut(dt);
		outputs[EOR_OUTPUT].setVoltage(eor ? 10.f : 0.f);
		outputs[EOC_OUTPUT].setVoltage(eoc ? 10.f : 0.f);

		// --- atenuverters
		float in2 = inputs[SIG2_INPUT].getNormalVoltage(10.f);
		float in3 = inputs[SIG3_INPUT].getNormalVoltage(5.f);
		var[0] = func[0] * params[ATT1_PARAM].getValue();
		var[1] = in2 * params[ATT2_PARAM].getValue();
		var[2] = in3 * params[ATT3_PARAM].getValue();
		var[3] = func[1] * params[ATT4_PARAM].getValue();

		// --- salidas variables y bus SUM / OR
		const int varOut[4] = {OUT1_OUTPUT, OUT2_OUTPUT, OUT3_OUTPUT, OUT4_OUTPUT};
		bool patched[4];
		for (int i = 0; i < 4; i++) {
			var[i] = math::clamp(var[i], -10.f, 10.f);
			outputs[varOut[i]].setVoltage(var[i]);
			patched[i] = outputs[varOut[i]].isConnected();
		}
		BusOut bus = mixBus(var, patched);
		float sum = bus.sum;
		outputs[SUM_OUTPUT].setVoltage(bus.sum);
		outputs[INV_OUTPUT].setVoltage(bus.inv);
		outputs[OR_OUTPUT].setVoltage(bus.orV);

		// --- luces
		if (lightDivider.process()) {
			float ldt = dt * lightDivider.getDivision();
			const int varLight[4] = {OUT1_LIGHT, OUT2_LIGHT, OUT3_LIGHT, OUT4_LIGHT};
			for (int i = 0; i < 4; i++) {
				lights[varLight[i] + 0].setBrightnessSmooth(std::max(var[i] / 8.f, 0.f), ldt);
				lights[varLight[i] + 1].setBrightnessSmooth(std::max(-var[i] / 8.f, 0.f), ldt);
			}
			lights[SUM_LIGHT + 0].setBrightnessSmooth(std::max(sum / 8.f, 0.f), ldt);
			lights[SUM_LIGHT + 1].setBrightnessSmooth(std::max(-sum / 8.f, 0.f), ldt);
			lights[UNITY1_LIGHT + 0].setBrightnessSmooth(std::max(func[0] / 8.f, 0.f), ldt);
			lights[UNITY1_LIGHT + 1].setBrightnessSmooth(std::max(-func[0] / 8.f, 0.f), ldt);
			lights[UNITY4_LIGHT + 0].setBrightnessSmooth(std::max(func[1] / 8.f, 0.f), ldt);
			lights[UNITY4_LIGHT + 1].setBrightnessSmooth(std::max(-func[1] / 8.f, 0.f), ldt);
			lights[EOR_LIGHT].setBrightnessSmooth(eor ? 1.f : 0.f, ldt);
			lights[EOC_LIGHT].setBrightnessSmooth(eoc ? 1.f : 0.f, ldt);
			for (int c = 0; c < 2; c++) {
				bool cyc = params[ids[c].cycle].getValue() > 0.5f || inputs[ids[c].cycleIn].getVoltage() >= 2.5f;
				lights[ids[c].cycleLight].setBrightness(cyc ? 1.f : 0.f);
			}
		}
	}
};

// ================================================================ panel
struct SlopeKnobLarge : RoundKnob {
	SlopeKnobLarge() {
		setSvg(Svg::load(asset::plugin(pluginInstance, "res/knobs/SlopeKnobLarge.svg")));
	}
};
struct SlopeKnobSmall : RoundKnob {
	SlopeKnobSmall() {
		setSvg(Svg::load(asset::plugin(pluginInstance, "res/knobs/SlopeKnobSmall.svg")));
	}
};
struct SlopeButton : SvgSwitch {
	SlopeButton() {
		addFrame(Svg::load(asset::plugin(pluginInstance, "res/knobs/SlopeButton_0.svg")));
		addFrame(Svg::load(asset::plugin(pluginInstance, "res/knobs/SlopeButton_1.svg")));
		shadow->opacity = 0.f;
	}
};

struct MetchaSlopeWidget : ModuleWidget {
	MetchaSlopeWidget(MetchaSlope* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/MetchaSlope.svg")));

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		using M = MetchaSlope;
		// Canal 1
		addParam(createParamCentered<SlopeKnobLarge>(layout::RISE1_PARAM, module, M::RISE1_PARAM));
		addParam(createParamCentered<SlopeKnobLarge>(layout::FALL1_PARAM, module, M::FALL1_PARAM));
		addParam(createParamCentered<SlopeKnobLarge>(layout::CURVE1_PARAM, module, M::CURVE1_PARAM));
		addParam(createParamCentered<SlopeButton>(layout::CYCLE1_PARAM, module, M::CYCLE1_PARAM));
		addChild(createLightCentered<MediumLight<RedLight>>(layout::CYCLE1_LIGHT, module, M::CYCLE1_LIGHT));
		addInput(createInputCentered<PJ301MPort>(layout::TRIG1_INPUT, module, M::TRIG1_INPUT));
		addInput(createInputCentered<PJ301MPort>(layout::SIG1_INPUT, module, M::SIG1_INPUT));
		addInput(createInputCentered<PJ301MPort>(layout::RISE1_INPUT, module, M::RISE1_INPUT));
		addInput(createInputCentered<PJ301MPort>(layout::BOTH1_INPUT, module, M::BOTH1_INPUT));
		addInput(createInputCentered<PJ301MPort>(layout::FALL1_INPUT, module, M::FALL1_INPUT));
		addInput(createInputCentered<PJ301MPort>(layout::CYCLE1_INPUT, module, M::CYCLE1_INPUT));
		addOutput(createOutputCentered<PJ301MPort>(layout::EOR_OUTPUT, module, M::EOR_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(layout::UNITY1_OUTPUT, module, M::UNITY1_OUTPUT));

		// Canal 4
		addParam(createParamCentered<SlopeKnobLarge>(layout::RISE4_PARAM, module, M::RISE4_PARAM));
		addParam(createParamCentered<SlopeKnobLarge>(layout::FALL4_PARAM, module, M::FALL4_PARAM));
		addParam(createParamCentered<SlopeKnobLarge>(layout::CURVE4_PARAM, module, M::CURVE4_PARAM));
		addParam(createParamCentered<SlopeButton>(layout::CYCLE4_PARAM, module, M::CYCLE4_PARAM));
		addChild(createLightCentered<MediumLight<RedLight>>(layout::CYCLE4_LIGHT, module, M::CYCLE4_LIGHT));
		addInput(createInputCentered<PJ301MPort>(layout::TRIG4_INPUT, module, M::TRIG4_INPUT));
		addInput(createInputCentered<PJ301MPort>(layout::SIG4_INPUT, module, M::SIG4_INPUT));
		addInput(createInputCentered<PJ301MPort>(layout::RISE4_INPUT, module, M::RISE4_INPUT));
		addInput(createInputCentered<PJ301MPort>(layout::BOTH4_INPUT, module, M::BOTH4_INPUT));
		addInput(createInputCentered<PJ301MPort>(layout::FALL4_INPUT, module, M::FALL4_INPUT));
		addInput(createInputCentered<PJ301MPort>(layout::CYCLE4_INPUT, module, M::CYCLE4_INPUT));
		addOutput(createOutputCentered<PJ301MPort>(layout::EOC_OUTPUT, module, M::EOC_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(layout::UNITY4_OUTPUT, module, M::UNITY4_OUTPUT));

		// Canales 2 y 3 + atenuverters
		addInput(createInputCentered<PJ301MPort>(layout::SIG2_INPUT, module, M::SIG2_INPUT));
		addInput(createInputCentered<PJ301MPort>(layout::SIG3_INPUT, module, M::SIG3_INPUT));
		addParam(createParamCentered<SlopeKnobSmall>(layout::ATT1_PARAM, module, M::ATT1_PARAM));
		addParam(createParamCentered<SlopeKnobSmall>(layout::ATT2_PARAM, module, M::ATT2_PARAM));
		addParam(createParamCentered<SlopeKnobSmall>(layout::ATT3_PARAM, module, M::ATT3_PARAM));
		addParam(createParamCentered<SlopeKnobSmall>(layout::ATT4_PARAM, module, M::ATT4_PARAM));

		// Salidas
		addOutput(createOutputCentered<PJ301MPort>(layout::OUT1_OUTPUT, module, M::OUT1_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(layout::OUT2_OUTPUT, module, M::OUT2_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(layout::OUT3_OUTPUT, module, M::OUT3_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(layout::OUT4_OUTPUT, module, M::OUT4_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(layout::OR_OUTPUT, module, M::OR_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(layout::SUM_OUTPUT, module, M::SUM_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(layout::INV_OUTPUT, module, M::INV_OUTPUT));

		// Luces: SUM con LED rojo (negativo) y verde (positivo) separados, como en el original
		addChild(createLightCentered<MediumLight<RedLight>>(layout::SUMNEG_LIGHT, module, M::SUM_LIGHT + 1));
		addChild(createLightCentered<MediumLight<GreenLight>>(layout::SUMPOS_LIGHT, module, M::SUM_LIGHT + 0));
		addChild(createLightCentered<MediumLight<GreenRedLight>>(layout::UNITY1_LIGHT, module, M::UNITY1_LIGHT));
		addChild(createLightCentered<MediumLight<GreenRedLight>>(layout::UNITY4_LIGHT, module, M::UNITY4_LIGHT));
		addChild(createLightCentered<MediumLight<YellowLight>>(layout::EOR_LIGHT, module, M::EOR_LIGHT));
		addChild(createLightCentered<MediumLight<YellowLight>>(layout::EOC_LIGHT, module, M::EOC_LIGHT));
	}
};

Model* modelMetchaSlope = createModel<MetchaSlope, MetchaSlopeWidget>("MetchaSlope");
