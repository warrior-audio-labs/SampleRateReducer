#include "plugin.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

// Sample Rate Reducer (Warrior Audio Labs): polyphonic sample-rate
// reduction. Per channel: sample-and-hold or average-hold at a period of
// 1..65 samples set by Amount, then bit-depth quantisation, one-pole
// smoothing, mix with the dry signal and output level. Amount 0 is exact
// passthrough (period 1). Original implementation for RackAccess.
// Param/input/output enum order = panel creation (tab) order.

static float srrSan(float v) { return std::isfinite(v) ? v : 0.f; }
static int srrClampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float srrClampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float srrClamp01(float v) { return srrClampf(srrSan(v), 0.f, 1.f); }
static float parseFirstFloat(const std::string& s, bool* ok) {
	const char* c = s.c_str();
	while (*c && !((*c >= '0' && *c <= '9') || *c == '-' || *c == '+')) c++;
	if (!*c) { if (ok) *ok = false; return 0.f; }
	char* end = nullptr;
	float v = std::strtof(c, &end);
	if (ok) *ok = end != c && std::isfinite(v);
	return v;
}

struct SampleRateReducer : Module {
	enum ParamId {
		AMOUNT_PARAM, BITS_PARAM, SMOOTH_PARAM, MIX_PARAM, OUTPUT_LEVEL_PARAM,
		BYPASS_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		AUDIO_IN, AMOUNT_CV, MIX_CV, BITS_CV, SMOOTH_CV,
		INPUTS_LEN
	};
	enum OutputId { AUDIO_OUT, OUTPUTS_LEN };
	enum LightId { LIGHTS_LEN };

	int holdMode = 0; // 0 Sample and hold, 1 Average hold

	// Per-channel DSP state.
	float holdValue[16] = {};
	int countdown[16] = {};
	float avgSum[16] = {};
	int avgCount[16] = {};
	float smoothY[16] = {};

	static int holdPeriod(float a) {
		int p = (int) (1.f + srrClamp01(a) * 64.f);
		return p < 1 ? 1 : p;
	}

	struct AmountQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			auto* m = dynamic_cast<SampleRateReducer*>(module);
			float a = m ? m->effAmount(0) : srrClamp01(getValue());
			int pct = (int) std::round(a * 100.f);
			int period = SampleRateReducer::holdPeriod(a);
			float sr = 48000.f;
			if (APP && APP->engine) {
				float v = APP->engine->getSampleRate();
				if (std::isfinite(v) && v > 0.f) sr = v;
			}
			float hz = sr / (float) period;
			const char* word = period == 1 ? "sample" : "samples";
			if (hz >= 1000.f)
				return string::f("%d%%, hold %d %s (%.2f kHz)", pct, period, word, (double) (hz / 1000.f));
			return string::f("%d%%, hold %d %s (%.1f Hz)", pct, period, word, (double) hz);
		}
		void setDisplayValueString(std::string s) override {
			bool ok = false;
			float v = parseFirstFloat(s, &ok);
			if (ok) setValue(srrClamp01(v / 100.f));
		}
	};
	struct BitsQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			auto* m = dynamic_cast<SampleRateReducer*>(module);
			int b = m ? m->effBits(0) : srrClampi((int) std::round(getValue()), 2, 16);
			if (b >= 16) return "16 bits (off)";
			return string::f("%d bits", b);
		}
		void setDisplayValueString(std::string s) override {
			bool ok = false;
			float v = parseFirstFloat(s, &ok);
			if (ok) setValue(srrClampf(v, 2.f, 16.f));
		}
	};
	struct SmoothQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			auto* m = dynamic_cast<SampleRateReducer*>(module);
			float v = m ? m->effSmooth(0) : srrClamp01(getValue());
			return string::f("%d%%", (int) std::round(v * 100.f));
		}
		void setDisplayValueString(std::string s) override {
			bool ok = false;
			float v = parseFirstFloat(s, &ok);
			if (ok) setValue(srrClamp01(v / 100.f));
		}
	};
	struct MixQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			auto* m = dynamic_cast<SampleRateReducer*>(module);
			float v = m ? m->effMix(0) : srrClamp01(getValue());
			return string::f("%d%%", (int) std::round(v * 100.f));
		}
		void setDisplayValueString(std::string s) override {
			bool ok = false;
			float v = parseFirstFloat(s, &ok);
			if (ok) setValue(srrClamp01(v / 100.f));
		}
	};
	struct OutputQuantity : ParamQuantity {
		std::string getDisplayValueString() override {
			auto* m = dynamic_cast<SampleRateReducer*>(module);
			float v = m ? m->effOutput() : srrClamp01(getValue());
			if (v <= 0.f) return "0% (-inf dB)";
			int pct = (int) std::round(v * 100.f);
			double db = 20.0 * std::log10((double) v);
			return string::f("%d%% (%+.1f dB)", pct, db);
		}
		void setDisplayValueString(std::string s) override {
			bool ok = false;
			float v = parseFirstFloat(s, &ok);
			if (ok) setValue(srrClamp01(v / 100.f));
		}
	};

	SampleRateReducer() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configParam<AmountQuantity>(AMOUNT_PARAM, 0.f, 1.f, 0.f, "Amount");
		configParam<BitsQuantity>(BITS_PARAM, 2.f, 16.f, 16.f, "Bits");
		getParamQuantity(BITS_PARAM)->snapEnabled = true;
		configParam<SmoothQuantity>(SMOOTH_PARAM, 0.f, 1.f, 0.f, "Smooth");
		configParam<MixQuantity>(MIX_PARAM, 0.f, 1.f, 1.f, "Mix");
		configParam<OutputQuantity>(OUTPUT_LEVEL_PARAM, 0.f, 1.f, 1.f, "Output Level");
		configSwitch(BYPASS_PARAM, 0.f, 1.f, 0.f, "Bypass", {"Off", "On"});

		configInput(AUDIO_IN, "Audio Input");
		configInput(AMOUNT_CV, "Amount CV Input");
		configInput(MIX_CV, "Mix CV Input");
		configInput(BITS_CV, "Bits CV Input");
		configInput(SMOOTH_CV, "Smooth CV Input");
		configOutput(AUDIO_OUT, "Audio Output");
	}

	float paramVal(int pid) { return srrSan(params[pid].getValue()); }
	bool connected(int iid) { return inputs[iid].isConnected(); }
	// CV voltage for channel ch with channel-0 fallback (ch < n ? ch : 0).
	float cvVolts(int iid, int ch) {
		if (!connected(iid)) return 0.f;
		int n = std::max(1, inputs[iid].getChannels());
		int idx = (ch >= 0 && ch < n) ? ch : 0;
		return srrClampf(srrSan(inputs[iid].getVoltage(idx)), -10.f, 10.f);
	}

	float effAmount(int ch) { return srrClamp01(paramVal(AMOUNT_PARAM) + cvVolts(AMOUNT_CV, ch) / 10.f); }
	int effBits(int ch) {
		int b = (int) std::round(paramVal(BITS_PARAM) + cvVolts(BITS_CV, ch));
		return srrClampi(b, 2, 16);
	}
	float effSmooth(int ch) { return srrClamp01(paramVal(SMOOTH_PARAM) + cvVolts(SMOOTH_CV, ch) / 10.f); }
	float effMix(int ch) { return srrClamp01(paramVal(MIX_PARAM) + cvVolts(MIX_CV, ch) / 10.f); }
	float effOutput() { return srrClamp01(paramVal(OUTPUT_LEVEL_PARAM)); }

	void process(const ProcessArgs& args) override {
		(void) args;
		int inCh = 0;
		if (connected(AUDIO_IN)) inCh = srrClampi(inputs[AUDIO_IN].getChannels(), 0, 16);
		outputs[AUDIO_OUT].setChannels(std::max(1, inCh));
		float outLevel = effOutput();
		int mode = srrClampi(holdMode, 0, 1);
		bool bypass = paramVal(BYPASS_PARAM) > 0.5f;

		for (int ch = 0; ch < 16; ch++) {
			if (ch >= inCh) {
				if (ch == 0) outputs[AUDIO_OUT].setVoltage(0.f, 0);
				continue;
			}
			// Normalised domain: x = volts / 5, sanitised.
			float x = srrSan(inputs[AUDIO_IN].getVoltage(ch)) / 5.f;
			if (bypass) {
				holdValue[ch] = x;
				smoothY[ch] = x;
				avgSum[ch] = 0.f;
				avgCount[ch] = 0;
				countdown[ch] = 0;
				outputs[AUDIO_OUT].setVoltage(srrClampf(srrSan(x * 5.f), -10.f, 10.f), ch);
				continue;
			}

			int period = holdPeriod(effAmount(ch));
			float wet;
			if (mode == 1) {
				// Average hold: accumulate over the window, then hold the average.
				avgSum[ch] += x;
				avgCount[ch]++;
				if (avgCount[ch] >= period) {
					holdValue[ch] = avgSum[ch] / (float) avgCount[ch];
					avgSum[ch] = 0.f;
					avgCount[ch] = 0;
				}
				wet = holdValue[ch];
			} else {
				// Sample and hold: grab, then hold for exactly period samples.
				if (countdown[ch] <= 0) {
					holdValue[ch] = x;
					countdown[ch] = period - 1;
				} else {
					countdown[ch]--;
				}
				wet = holdValue[ch];
			}

			// Bit-depth quantise (16 = off).
			int b = effBits(ch);
			if (b < 16) {
				float levels = std::pow(2.f, (float) (b - 1));
				wet = std::round(wet * levels) / levels;
			}

			// One-pole smoothing (s = 0 gives c = 1, exact bypass).
			float s = effSmooth(ch);
			float c = 1.f - s * s * 0.99f;
			smoothY[ch] += c * (wet - smoothY[ch]);
			wet = smoothY[ch];

			// Mix with dry, then output level in volts, clamped to +/-10 V.
			float m = effMix(ch);
			float mixed = x * (1.f - m) + wet * m;
			float volts = srrClampf(srrSan(mixed * outLevel * 5.f), -10.f, 10.f);
			outputs[AUDIO_OUT].setVoltage(volts, ch);
		}
	}

	void onReset() override {
		Module::onReset();
		for (int ch = 0; ch < 16; ch++) {
			holdValue[ch] = 0.f;
			countdown[ch] = 0;
			avgSum[ch] = 0.f;
			avgCount[ch] = 0;
			smoothY[ch] = 0.f;
		}
		holdMode = 0;
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "holdMode", json_integer(holdMode));
		return rootJ;
	}
	void dataFromJson(json_t* rootJ) override {
		if (!rootJ) return;
		json_t* hm = json_object_get(rootJ, "holdMode");
		if (hm && json_is_integer(hm)) holdMode = srrClampi((int) json_integer_value(hm), 0, 1);
	}
};

struct SampleRateReducerWidget : ModuleWidget {
	SampleRateReducerWidget(SampleRateReducer* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/SampleRateReducer.svg")));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// Knobs (creation order = param/tab order, top-to-bottom).
		addParam(createParamCentered<RoundBlackKnob>(Vec(44.f, 44.f), module, SampleRateReducer::AMOUNT_PARAM));
		addParam(createParamCentered<RoundBlackSnapKnob>(Vec(133.f, 44.f), module, SampleRateReducer::BITS_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(44.f, 92.f), module, SampleRateReducer::SMOOTH_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(133.f, 92.f), module, SampleRateReducer::MIX_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(Vec(44.f, 140.f), module, SampleRateReducer::OUTPUT_LEVEL_PARAM));
		addParam(createParamCentered<CKSS>(Vec(44.f, 292.f), module, SampleRateReducer::BYPASS_PARAM));

		// Inputs.
		addInput(createInputCentered<PJ301MPort>(Vec(44.f, 196.f), module, SampleRateReducer::AUDIO_IN));
		addInput(createInputCentered<PJ301MPort>(Vec(89.f, 196.f), module, SampleRateReducer::AMOUNT_CV));
		addInput(createInputCentered<PJ301MPort>(Vec(133.f, 196.f), module, SampleRateReducer::MIX_CV));
		addInput(createInputCentered<PJ301MPort>(Vec(44.f, 244.f), module, SampleRateReducer::BITS_CV));
		addInput(createInputCentered<PJ301MPort>(Vec(89.f, 244.f), module, SampleRateReducer::SMOOTH_CV));

		// Output.
		addOutput(createOutputCentered<PJ301MPort>(Vec(133.f, 292.f), module, SampleRateReducer::AUDIO_OUT));
	}

	void appendContextMenu(Menu* menu) override {
		auto* m = dynamic_cast<SampleRateReducer*>(module);
		if (!m) return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("Hold mode", m->holdMode == 1 ? "Average hold" : "Sample and hold", [=](Menu* sub) {
			auto resetHoldState = [=]() {
				for (int ch = 0; ch < 16; ch++) { m->countdown[ch] = 0; m->avgSum[ch] = 0.f; m->avgCount[ch] = 0; }
			};
			sub->addChild(createMenuItem("Sample and hold", CHECKMARK(m->holdMode == 0), [=]() { m->holdMode = 0; resetHoldState(); }));
			sub->addChild(createMenuItem("Average hold", CHECKMARK(m->holdMode == 1), [=]() { m->holdMode = 1; resetHoldState(); }));
		}));
	}
};

Model* modelSampleRateReducer = createModel<SampleRateReducer, SampleRateReducerWidget>("SampleRateReducer");
