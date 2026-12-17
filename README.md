# Metcha Slope: Module for VCV Rack 2

A dual function generator inspired by the "Analog Computer" style of
Eurorack modules: Two function channels (Envelope / LFO / Slew), two
attenuverters with offsets, and a mix bus with SUM, INV and OR outputs.
Black panel with hand-drawn white and gold artwork.

![Panel](res/preview.png)

📖 **Full manual:** [English](docs/MANUAL.md) · [Español](docs/MANUAL.es.md)

## Controls

**Channels 1 and 4 (function)**

| Control | What it does |
|---|---|
| TRIG | A rising edge (>2.5 V) fires a full cycle: 0 → 8 V → rest. Ignored during the rise, retriggers during the fall. |
| IN | Signal input: the output follows it at the Rise/Fall rates (slew / portamento / lag). |
| RISE / FALL | Rise and fall time: from 0.5 ms to about 4 min with the knob (both at minimum cycle at 1 kHz), and up to 25 min with CV. |
| CURVE | Response: LOG (left), LIN (center), EXP / hyper-exponential (right). |
| CYCLE (button) | Makes the function retrigger itself: LFO. |
| CV RISE / FALL | Linear CV added to the knob; positive makes it longer (±8 V sweeps the whole knob range). |
| CV BOTH | Exponential CV for rise and fall together; +1 V makes the function twice as fast. |
| CYCLE (jack) | A high gate (≥2.5 V) turns cycle mode on. |
| UNITY | Unattenuated function output: 0-8 V when triggered or cycling; with IN patched it follows the input amplitude (±10 V). Green/red LED. |
| EOR (channel 1) | 10 V from the end of the rise to the end of the fall; 0 V at rest. |
| EOC (channel 4) | 0 V while the function rises or falls; 10 V at rest. In cycle mode it gives one pulse per cycle (up to 1 ms). |

**Center**

* IN 2 is normalled to +10 V and IN 3 to +5 V. With nothing patched, their attenuverters act as offset sources.
* Knobs 1-4 are the attenuverters for channels 1, 2, 3 and 4: ×−1…×+1 on channels 1 and 4, and ×−2…×+2 on channels 2 and 3 (they also amplify).

**Outputs**

* OUT 1-4: each channel after its attenuverter (±10 V). **Patching an OUT removes that channel from the bus.**
* SUM: sum of the channels on the bus (±10 V).
* INV: inverted SUM.
* OR: the highest voltage among the channels on the bus (0-10 V).

## Installing

1. Download the `.vcvplugin` for your system (Windows, Linux, or macOS Intel / Apple Silicon) from the [latest release](https://github.com/inforlk/Metcha-Slope/releases/latest).
2. Copy it into the `plugins-<os>-<cpu>` folder of your Rack user folder (in Rack: *Help → Open user folder*).
3. Restart Rack. The module shows up in the browser as **Metcha Slope** (brand *Metcha*).

## Building from source

1. Set up the build tools for your OS as described in the
   [VCV Rack plugin development guide](https://vcvrack.com/manual/Building#Building-Rack-plugins)
   (MSYS2 MINGW64 on Windows, Xcode command line tools on macOS, build-essential on Linux),
   and download the Rack SDK for your platform.
2. In the plugin folder:
   ```
   export RACK_DIR=/path/to/Rack-SDK
   make            # build the plugin
   make dist       # create dist/MetchaSlope-<version>-<os>-<cpu>.vcvplugin
   make install    # copy it to your Rack plugins folder
   ```
3. DSP tests without opening Rack: `make test` (checks times, curves, thresholds, EOR/EOC, 1 kHz cycling and the bus).

GitHub Actions (`.github/workflows/build-plugin.yml`) runs engine tests and builds all platforms on pushes to `main` and pull requests without changing any published release. For a test build, open **Actions → Build VCV Rack Plugin → Run workflow** and select `windows` (default) or `all`; the `.vcvplugin` files are available as workflow artifacts.

To publish an approved new version, update `plugin.json`, commit it to `main`, and push a new tag `v<plugin.json version>`. The workflow runs the tests, verifies all four packages, generates release notes from the commit history and publishes a new release. Existing releases are never overwritten.

## Files

| File | Contents |
|---|---|
| `src/FunctionGenerator.hpp` | DSP core: function channel, log/lin/exp curves, time mapping and mix bus. |
| `src/MetchaSlope.cpp` | Module: parameters, attenuverters, bus outputs, lights and panel. |
| `src/layout.hpp` | Component positions in mm. |
| `res/MetchaSlope.svg` | Panel (artwork as paths). |
| `res/knobs/*.svg` | Knobs and CYCLE button. |
| `tests/test_dsp.cpp` | DSP tests. |

## Patch ideas

* **AR envelope:** gate/trigger → TRIG 1, UNITY 1 → VCA.
* **Shape-shifting LFO:** turn CYCLE on, move RISE/FALL to go from ramp to triangle to saw, and CURVE to round it off.
* **Portamento:** sequencer → IN 1, UNITY 1 → VCO V/OCT.
* **Audio oscillator:** CYCLE with RISE and FALL near minimum, and CV BOTH as pitch control.
* **Trigger delay / divider:** EOC 4 → TRIG 1, or EOR → TRIG 4.
* **Offsets + mixing:** OUT 2 / OUT 3 as fixed voltage sources, and SUM to combine envelopes.

### Example patch

[`patches/Slope Basic.vcv`](https://github.com/inforlk/Metcha-Slope/raw/main/patches/Slope%20Basic.vcv) (click to download it, then open it with **File > Open**) is a basic voice using only Fundamental modules plus Metcha Slope: SEQ 3 at 120 BPM → VCO (saw) → VCF → VCA → Delay → Audio. SEQ 3 TRIG fires channel 1 as a short AR envelope on the VCA, while SUM mixes that envelope with channel 4 cycling as a slow LFO to sweep the filter cutoff. Pick your own audio device in the AUDIO module.

## License

Copyright © 2026 Pablo. Licensed under the GNU General Public License v3.0 or later; see [LICENSE](LICENSE).
