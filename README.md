# Morton Rig — Mark Morton (Lamb of God) VST3 / AU / Standalone Guitar Plugin

A JUCE 8 / C++20 guitar rig plugin modeled after Mark Morton's studio and live signal chains (Mesa/Boogie Mark IV, Mark V, Dual Rectifier, Badlander 100 dual-amp blend, Maxon OD808 / MXR GT-OD boosts, classic 5-band Graphic EQ, 4x12 V30 cabinet simulation, and his post-FX rack).

## Signal Chain
1. **Boss NS-2 / ISP Decimator Noise Gate** — Threshold & Decay
2. **Dunlop Cry Baby Wah** — Swept bandpass filter
3. **Overdrive Boost** — Switchable between **Maxon OD808** and **MXR GT-OD**
4. **Mesa/Boogie Dual-Amp Engine** — Primary (`Mark IV Lead`, `Mark V Ch.3`, or `Dual Rectifier`) blended with a **Mesa Badlander 100** low-end head, complete with `Pull Bright` and `Harmonics / Mid Gain` voicing toggles
5. **Mesa 5-Band Graphic EQ** — `80 Hz`, `240 Hz`, `750 Hz`, `2.2 kHz`, `6.6 kHz`
6. **Mesa Rectifier 4x12 Vintage 30 Cab Sim** — Mic blend, Low Cut, High Cut
7. **Post-FX Rack Loop** — `MXR EVH Phase 90` (Script/Block), `MXR Stereo Chorus`, `MXR Carbon Copy Deluxe` analog delay with modulation

## Built-in Lamb of God Presets
- Laid to Rest (*Ashes of the Wake*, Drop D)
- Now You've Got Something to Die For (*Ashes of the Wake*, Drop D)
- Omerta (*Ashes of the Wake*, Drop D)
- Hourglass (*Ashes of the Wake*, Drop D)
- Walk with Me in Hell (*Sacrament*, Drop D)
- Redneck (*Sacrament*, Drop D)
- Set to Fail (*Wrath*, Drop D)
- Contractor (*Wrath*, Drop D)
- 512 (*VII: Sturm und Drang*, Drop D)
- Memento Mori (*Lamb of God*, Drop C#)
- 2026 Touring Blend (Mark V + Badlander live rig)
- Omerta / Clean Intro

## How to Build (Windows, macOS, Linux)

### Prerequisites
- CMake 3.22+
- Git (CMake automatically fetches JUCE 8.0.4 via `FetchContent`)
- Windows: Visual Studio 2022 (Desktop development with C++)
- macOS: Xcode Command Line Tools (`xcode-select --install`)

### Build Commands
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Because `COPY_PLUGIN_AFTER_BUILD TRUE` is enabled in `CMakeLists.txt`, the compiled `.vst3` plugin is automatically copied to your system VST3 folder:
- **Windows:** `C:\Program Files\Common Files\VST3\Morton Rig.vst3`
- **macOS:** `~/Library/Audio/Plug-Ins/VST3/Morton Rig.vst3` (and `.component` for AU)

## Guitar / Tone Tips
- Tune to **Drop D** (or **Drop C#** for *Memento Mori*) and use your **bridge humbucker**.
- Keep **Bass** low on the Mark IV/V pre-EQ (`1.5–2.5`) and add your low-end thump using the **80 Hz** slider on the 5-Band Graphic EQ — that is the core secret to avoiding flub on fast palm-muted Lamb of God riffs.
