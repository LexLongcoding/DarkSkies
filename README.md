# Dark Skies — Digital Drum Synthesizer

A synthesized (sample-free) drum instrument for modern dark techno: enormous, controlled kicks, dense tonal
snares, shimmering six-operator FM cymbals and synthetic toms, through a drum bus with a glowing 12AX7.
VST3 + Standalone, Windows + Linux, built with JUCE 8. Free and open source (AGPL-3.0-or-later).

**[Download the latest release](https://github.com/LexLongcoding/DarkSkies/releases/latest)** -
**[User manual (PDF)](docs/DarkSkies-User-Manual.pdf)**

Built on the DECU6000 codebase: the same rack / pad / sequencer layout, MIDI learn, patches, pattern files
and multi-out.

![Rack view](docs/images/view_rack.png)

## Building
Same as DECU6000: CMake 3.22+, a C++17 compiler, internet for the first configure (fetches JUCE 8.0.4).

    cmake -B build -DCMAKE_BUILD_TYPE=Release        # Windows: cmake -B build -A x64
    cmake --build build --config Release --parallel

Output: `build/DarkSkies_artefacts/Release/VST3/Dark Skies.vst3` and `.../Standalone/`.
`.github/workflows/build.yml` builds Windows + Linux on GitHub (Actions tab), exactly like DECU6000.

## The 16 pads (General MIDI, laid out like Cubase)
Pad 1 = note 36 (C1, middle C = C3) at the bottom-left, counting up to pad 16 = 51 (D#2) at the top-right.
Every sound sits on its General MIDI note; the five sounds GM has no slot for take 43, 44, 45, 47 and 50.

| | | | |
|---|---|---|---|
| 48 **Hi Tom** | 49 **Crash** | 50 Zap | 51 **Ride** |
| 44 Shaker | 45 Phantom | 46 **Open Hat** | 47 Bell |
| 40 **Snare 2** | 41 **Lo Tom** | 42 **Closed Hat** | 43 **Kick 2** |
| 36 **Kick 1** | 37 Rim | 38 **Snare 1** | 39 Clap |

Other GM notes also land on the right pads: 35 kick 2, 52/55/57 crash, 53/59 ride, 54/69/70/82 shaker,
56/67/68/80/81 bell, 60-66 congas/bongos/timbales on the toms, 75-77 rim, 27-30 zap, 58/71-74/78/79 phantom.
The PAD LAYOUT menu also has "Pads only: 36-51" and keyboard layouts; MIDI learn remaps anything.

**Bold** = core instruments (four engines). The others are added percussion / FX.

## Engines
- **Kick** (Kick 1, Kick 2): sine fundamental with a two-stage pitch drop, a secondary harmonic oscillator
  for PUNCH, an independent CLICK (high sine + band-passed noise). WEIGHT is the macro: fundamental, a
  phase-locked sub-octave (only when still above ~28 Hz), body length and low harmonics up, click down.
  Saturation sits after the envelope: dense head, clean controlled tail.
  TUNE · WEIGHT · BODY · PUNCH · CLICK · DROP · DECAY · DRIVE · TONE
- **Snare** (Snare 1, Snare 2): head resonator + FM upper resonator (BALANCE between them), snare-wire noise
  coupled to the head's motion, independent SNAP transient.
  TUNE · BODY · NOISE · SNAP · DECAY · TONE · DRIVE · BALANCE
- **FM cymbal** (Closed Hat, Open Hat, Ride, Crash): six operators on inharmonic ratios (METAL morphs the
  set), six algorithms (PAIRS, TWIN STACK, CROSS RING, BELL TREE, SWARM, GONG), per-operator envelopes,
  frequency-dependent decay (upper partials die first; DAMP), noise excitation, stereo partial spread with
  the side high-passed at 350 Hz. Closed hat chokes open hat.
  TUNE · METAL · SHIMMER · BODY · BRIGHT · DECAY · MOD · WIDTH · DAMP · ALGO
- **Tom** (Lo Tom, Hi Tom): three interacting modes with pitch drop; HARM from round synthetic (2x, 3x) to
  membrane ratios; mode 1 FMs modes 2 and 3. Stable end pitch for melodic use.
  TUNE · DROP · BODY · FM · HARM · DECAY · DAMP · DRIVE
- **Rim** (CLICK, WOOD), **Clap** (SPREAD, GRIT), **Shaker** (GRAIN, SHAPE), **Bell** (RATIO, INDEX),
  **Zap** (SWEEP, BITE), **Phantom** (SWELL, DRIFT): each also TUNE, DECAY, LEVEL, SEND.

Every voice has LEVEL and a room SEND. Each instrument owns 2-4 voices, so hits overlap and cymbal tails
ring on; stolen voices fade out in a few ms (no clicks). Kicks step aside for the next kick in 6 ms.

## Drum bus (MASTER view)
room return → **TUBE 12AX7** → **TRANSIENT** → **COMPRESSOR** → **STEREO** → **OUTPUT**

- **Tube**: a 12AX7 common-cathode stage. The curve is solved from Koren's triode model on a 100 kΩ /
  300 V load line, with grid-current clamping and cathode sag, normalised to unity small-signal gain and
  oversampled 2x. DRIVE, BIAS (asymmetry / even harmonics), MIX, OUTPUT. Click the tube to switch it: its
  heater glows amber when engaged and brightens with drive and signal. On by default, subtle.
- **Transient**: ATTACK / SUSTAIN ±, both at 0 = bypass.
- **Compressor**: THRESH, RATIO, ATTACK, RELEASE, MIX, soft knee, side-chain high-passed at 90 Hz. Gentle
  default, switchable.
- **Room**: short, dark FDN (SIZE, DAMP, return level); the per-voice sends are all on the MASTER view.
- **Stereo**: WIDTH with everything below MONO < kept mono (kick and lows stay centred).
- **Output**: LEVEL + PROTECT (transparent soft limiter, not a loudness maximiser).

The bus reports 23 samples of latency (the tube's oversampling) to the host, constant whether the tube is
on or off.

## Multi-out
Besides the main stereo output, every pad has its own stereo output (16), off until you switch it on in
your DAW (Cubase: the *Activate Outputs* arrow in the VST Instruments rack). A pad on its own output plays
only there, dry (no room send, no bus), delayed to stay sample-aligned with the main mix; OUTPUT LEVEL and
PROTECT still apply. The MASTER view shows which pads are on their own outputs.

## Sequencer (SEQ VIEW)
DECU6000's sequencer (ported from Dzira): 16 pattern slots × 16 lines × **32 steps** (BAR 1-2). Each line
has its own **length 1-32**, so lines run against each other (polyrhythm: e.g. hats on 7, bell on 11,
kick on 16). Velocity, accent, probability, roll (x2-x8), shift, swing (per pattern, per line on/off),
mute / solo, live roll, song mode, trigger keys (84-99), REC, INT / MIDI / BOTH, pattern save / load.

## Presets
- **53 kits** (patch LCD): INIT plus 52 factory kits - from WAREHOUSE 4AM, BERLIN MINIMAL and DUB TECHNO SPACE to
  SCHRANZ ENGINE, BLACK SUN and WHITE NOISE CULT. Each picks a voice preset for every pad and a drum-bus
  character (CLEAN, WARM, HOT, CRUSH, HALL, TIGHT, WIDE), and is gain-staged so kits play at a similar loudness
  with peaks below the output protection. User kits are `.dspatch` files.
- **120 voice presets** in 12 categories: Deep Kicks, Hard Kicks, Dark Snares, Metallic Hats, Rides & Crashes,
  Synth Toms, Rims + Wood, Claps, Shakers, Bells, Zaps, Phantoms. Click a voice's title in RACK VIEW, or VOICE
  PRESETS in PAD VIEW. A voice preset never changes LEVEL or SEND, so your mix stays.

## Tests
    c++ -std=c++17 -O2 -I Source Tests/sequencer_test.cpp -o sequencer_test && ./sequencer_test
    c++ -std=c++17 -O2 -I Source Tests/voice_render_test.cpp -o voice_test && ./voice_test
    cmake -B build -DSYNTH_BUILD_BENCH=ON && cmake --build build --target SynthPaintBench   # screenshots + demo render + kit levels
    cmake --build build --target SynthHostTest && ./SynthHostTest "build/DarkSkies_artefacts/Release/VST3/Dark Skies.vst3"   # load / unload like a DAW

## The manual
`docs/DarkSkies-User-Manual.pdf` is built by `docs/manual/make_manual.py` (`pip install reportlab`); it reads the
control ranges, presets and kits straight from the source.

## Renaming
The name lives in `Source/Product.h` and the two lines at the top of `CMakeLists.txt`.

## License
AGPL-3.0-or-later (see `LICENSE`). JUCE is used under its AGPLv3 option. Fonts: SIL OFL 1.1
(`Resources/Fonts`).
