# Metcha Slope: User Manual

*Español: [MANUAL.es.md](MANUAL.es.md)*

![Metcha Slope panel themes](../res/preview.png)

## Contents

1. [Overview](#1-overview)
2. [Installation](#2-installation)
3. [Panel layout](#3-panel-layout)
4. [Function channels (1 and 4)](#4-function-channels-1-and-4)
5. [Attenuverters and offsets (channels 2 and 3)](#5-attenuverters-and-offsets-channels-2-and-3)
6. [Outputs and the mix bus](#6-outputs-and-the-mix-bus)
7. [Lights](#7-lights)
8. [Right-click menu](#8-right-click-menu)
9. [Patch ideas](#9-patch-ideas)
10. [Technical reference](#10-technical-reference)
11. [Troubleshooting](#11-troubleshooting)

---

## 1. Overview

Metcha Slope is a dual function generator for VCV Rack 2, in the style of the
"analog computer" modules of the Eurorack world. One module gives you:

- **Two function channels (1 and 4).** Each one is an envelope, an LFO, a slew
  limiter / portamento, a trigger delay or even an audio oscillator, depending
  on how you patch it.
- **Two signal/offset channels (2 and 3).** Inputs normalled to +10 V and
  +5 V, so their knobs work as fixed voltage sources when nothing is patched.
- **Four attenuverters**, one per channel.
- **A mix bus** with SUM, INV (inverted sum) and OR (maximum) outputs.
- **Gate outputs**: EOR (End of Rise) on channel 1 and EOC (End of Cycle) on
  channel 4.
- **Three panel themes**: Black (default), White and Gray.

The module is monophonic (one voice per cable).

## 2. Installation

1. Go to the [Releases page](https://github.com/inforlk/Metcha-Slope/releases/latest)
   and download the `.vcvplugin` file for your system:
   - `win-x64`: Windows
   - `lin-x64`: Linux
   - `mac-x64`: macOS on Intel
   - `mac-arm64`: macOS on Apple Silicon (M1, M2, M3…)
2. In Rack, open *Help → Open user folder*.
3. Copy the `.vcvplugin` file into the `plugins-<os>-<cpu>` folder
   (for example `plugins-win-x64`).
4. Restart Rack. The module appears in the browser as **Metcha Slope**,
   brand **Metcha**.

To update, copy the new `.vcvplugin` into the same folder and restart Rack.

## 3. Panel layout

The panel is symmetrical:

| Area | What's there |
|---|---|
| **Left column** | Channel 1: TRIG, IN, CYCLE button, RISE, FALL, CURVE, the RISE / BOTH / FALL CV inputs, the CYCLE gate input, EOR and UNITY. |
| **Right column** | Channel 4: the same controls as channel 1, but with EOC instead of EOR. |
| **Center** | IN 2 and IN 3, and the four attenuverter knobs, numbered 1 to 4 from top to bottom. |
| **Bottom row** | OUT 1, OUT 2, OUT 3 and OUT 4, then OR, SUM and INV. |

## 4. Function channels (1 and 4)

Channels 1 and 4 are identical, except for their gate output (EOR on channel 1,
EOC on channel 4).

### 4.1 How the function works

A function channel generates a voltage that **rises** to a target and then
**falls** back, at speeds set by the RISE and FALL controls. It runs in three
ways:

- **Triggered.** A trigger on TRIG fires one full cycle: it rises from the
  current level to 8 V and then falls back to rest (0 V, or the IN level).
  This gives an AR (Attack-Release) envelope.
- **Slew.** With a cable in IN, the output follows the input voltage, but
  can't move faster than RISE (going up) and FALL (going down) allow. This is
  portamento / lag / slew limiting.
- **Cycle.** With CYCLE on, the function retriggers itself at the end of each
  fall, so it becomes an LFO (or an oscillator at short times).

You can combine them. For example, with IN patched and a trigger on TRIG, the
output jumps up to 8 V and then falls back to whatever the input is doing.

### 4.2 Controls

| Control | Description |
|---|---|
| **TRIG** (input) | A rising edge above 2.5 V (it resets below 1 V) fires a full cycle. Triggers that arrive **during the rise are ignored**; a trigger **during the fall restarts the rise** from the current level. |
| **IN** (input) | Signal to follow (slew). With nothing patched, the rest level is 0 V. |
| **RISE** (knob) | Rise time, from 0.5 ms (fully left) to about 4.4 minutes (fully right). The scale is exponential, so the knob has fine control at short times. At 12 o'clock it's about 0.36 s. |
| **FALL** (knob) | Fall time, with the same range as RISE. |
| **CURVE** (knob) | Shape of the rise and fall. Left: **LOG** (fast start, slow end). Center: **LIN** (straight lines). Right: **EXP**, which becomes hyper-exponential at the far right (slow start, very fast end). |
| **CYCLE** (button) | Turns cycle mode on or off. The light next to it shows when cycling is active. |
| **RISE** (CV input) | Linear CV added to the RISE knob. Positive voltage makes the rise **longer**, negative makes it shorter. ±8 V sweep the knob's whole range. |
| **FALL** (CV input) | Same as RISE CV, for the fall. |
| **BOTH** (CV input) | Exponential CV for rise and fall together: **+1 V makes the whole function twice as fast**, −1 V twice as slow. Use it as a V/Oct-style pitch input when the channel works as an oscillator. |
| **CYCLE** (gate input) | A gate at or above 2.5 V turns cycle mode on. It works together with the button: cycling is on if either one is on. |
| **UNITY** (output) | The function's output, without the attenuverter. 0 to 8 V when triggered or cycling; with IN patched, it follows the input (±10 V). |
| **EOR** (output, channel 1 only) | End of Rise. 10 V from the moment the function reaches its peak until the end of the fall; 0 V during the rise and at rest. |
| **EOC** (output, channel 4 only) | End of Cycle. 10 V at rest; it drops to 0 V while the function rises or falls, and goes back to 10 V at the end of the fall. In cycle mode it gives a short pulse at the end of each cycle (up to 1 ms). |

### 4.3 Time range

| Setting | Time per stage |
|---|---|
| Knob fully left | 0.5 ms |
| Knob at 12 o'clock | about 0.36 s |
| Knob fully right | about 4.4 min |
| With positive RISE/FALL CV | up to 25 min |
| With positive BOTH CV | down to 0.05 ms |

With RISE and FALL both at minimum and CYCLE on, the channel cycles at about
1 kHz. BOTH CV can push it further into audio range.

### 4.4 Shaping the LFO

With CYCLE on, the RISE / FALL balance sets the waveform:

- RISE short, FALL long: a **falling sawtooth** (ramp down).
- RISE = FALL: a **triangle**.
- RISE long, FALL short: a **rising sawtooth** (ramp up).

Then CURVE rounds or sharpens it: towards LOG it becomes more "rounded",
like a sine; towards EXP it becomes spiky.

## 5. Attenuverters and offsets (channels 2 and 3)

The four center knobs are attenuverters: they scale and/or invert the
signal of their channel.

| Knob | Source | Range |
|---|---|---|
| **1** | Channel 1 function (the same signal as UNITY 1) | ×−1 … ×+1 |
| **2** | IN 2 (normalled to **+10 V**) | ×−2 … ×+2 |
| **3** | IN 3 (normalled to **+5 V**) | ×−2 … ×+2 |
| **4** | Channel 4 function (the same signal as UNITY 4) | ×−1 … ×+1 |

At 12 o'clock the gain is 0 (silence). Turning right gives positive gain,
turning left inverts the signal.

**Offsets.** With nothing patched into IN 2 or IN 3, knobs 2 and 3 become
fixed voltage sources:

- Knob 2: from −20 V to +20 V in theory, limited to ±10 V at the output.
- Knob 3: from −10 V to +10 V.

These offsets are useful to shift another signal on the SUM bus, or as manual
CV sources.

**Gain.** When something is patched into IN 2 or IN 3, the ×2 range lets you
amplify small signals, not only attenuate them.

## 6. Outputs and the mix bus

| Output | Description |
|---|---|
| **OUT 1 … OUT 4** | Each channel after its attenuverter, limited to ±10 V. |
| **SUM** | Sum of all channels on the bus, limited to ±10 V. |
| **INV** | SUM inverted (SUM × −1). |
| **OR** | The highest voltage among the channels on the bus (analog OR / maximum), from 0 to 10 V. Negative voltages never come out of OR. |

> **Important: patching an OUT removes that channel from the bus.**
> If you connect a cable to OUT 2, channel 2 stops feeding SUM, INV and OR.
> This lets you take a channel out on its own, or mix only the channels you
> want.

## 7. Lights

| Light | Meaning |
|---|---|
| UNITY 1 / UNITY 4 | Green for positive voltage, red for negative. Brightness follows the level. |
| OUT 1 … OUT 4 | Green / red for each channel's level after the attenuverter. |
| SUM | Green / red for the SUM level. |
| EOR / EOC | Yellow when the gate is high. |
| CYCLE | Lit when cycle mode is active (from the button or the gate input). |

## 8. Right-click menu

- **Panel theme**: choose **Black** (default), **White** or **Gray**. The
  theme is saved with the patch.
- **Bypass** (Ctrl+E): IN 1 goes straight to UNITY 1, and IN 4 to UNITY 4.

## 9. Patch ideas

**AR envelope.** Gate or trigger → TRIG 1, UNITY 1 → a VCA's CV input.
RISE is the attack, FALL is the release, CURVE sets the shape (EXP sounds
"snappy" and percussive).

**LFO with variable shape.** Turn CYCLE on. Move RISE and FALL to go from
ramp to triangle to sawtooth, and CURVE to round it off. Take it from UNITY
(0-8 V) or from OUT with the attenuverter to set depth and polarity.

**Portamento.** Sequencer pitch → IN 1, UNITY 1 → a VCO's V/OCT. RISE sets the
glide upwards and FALL downwards, so they can be different.

**Audio oscillator.** CYCLE on, RISE and FALL near minimum, BOTH CV as pitch
control (+1 V = one octave up). The RISE/FALL balance changes the timbre.

**Trigger delay.** Trigger → TRIG 4, EOC → the destination. The trigger
comes out delayed by the total RISE + FALL time of channel 4. Similar with
EOR on channel 1, which goes high after the RISE time.

**Clock divider / burst.** Clock → TRIG 1. Because triggers are ignored
during the rise, a long RISE skips incoming clocks: a simple divider.

**Chained channels.** EOC 4 → TRIG 1, and EOR → TRIG 4. Each channel fires the
other, building complex looping shapes or rhythms.

**Offset and mix.** Envelope on channel 1, LFO on channel 4, knob 3 with
nothing patched as an offset. Take the result from SUM: an envelope with
vibrato on top of a base voltage. INV gives you the same, inverted.

**Envelope follower (rough).** Audio → IN 1 with a short RISE and long FALL.
UNITY follows the peaks of the signal. Feed it from a rectified signal for
better results.

**Highest-voltage selector.** Two sequences or LFOs into channels 2 and 3, and
take OR: it always outputs the higher of the two (useful for "melodic
logic").

## 10. Technical reference

| Parameter | Value |
|---|---|
| Format | VCV Rack 2 module, 20 HP |
| Plugin / module slug | `Metcha` / `MetchaSlope` |
| Polyphony | Monophonic |
| Function peak level | 8 V |
| TRIG threshold | 2.5 V rising, 1 V reset (Schmitt trigger) |
| CYCLE gate threshold | 2.5 V |
| Time per stage | 0.5 ms … ~4.4 min with the knob; 0.05 ms … 25 min with CV |
| Maximum cycle rate (knobs) | about 1 kHz |
| RISE / FALL CV | Linear, ±8 V = full range, + = longer |
| BOTH CV | Exponential, 1 V/octave, + = faster |
| Gate outputs (EOR / EOC) | 0 V / 10 V |
| OUT, SUM, INV | Limited to ±10 V |
| OR | 0 … 10 V |
| IN 2 / IN 3 normal | +10 V / +5 V |
| Attenuverter range | ×±1 (ch. 1 and 4), ×±2 (ch. 2 and 3) |
| License | GPL-3.0-or-later |

## 11. Troubleshooting

**The module doesn't show up in Rack.** Check that you downloaded the file for
your system (on a Mac with Apple Silicon use `mac-arm64`) and that it's in the
right `plugins-…` folder. Restart Rack completely.

**macOS blocks the plugin.** The Mac builds aren't signed. If Rack can't load
it, check *System Settings → Privacy & Security*. Please report the problem on
GitHub.

**TRIG doesn't respond.** Triggers are ignored while the function is rising.
Shorten RISE, or check that your trigger goes above 2.5 V.

**SUM / OR output nothing from a channel.** That channel's OUT is probably
patched: patched OUTs leave the bus.

**Channels 2 or 3 output a constant voltage.** That's the normalled offset
(+10 V / +5 V). Set the knob to 12 o'clock for 0 V, or patch a signal into
IN 2 / IN 3.

**Report a bug:** [GitHub Issues](https://github.com/inforlk/Metcha-Slope/issues).
