#pragma once
#include <array>
#include <string>

namespace MortonRig
{

struct PresetData
{
    const char* name;
    const char* album;
    const char* tuning;

    // Gate & Wah
    bool gateOn;
    float gateThreshDb;   // -80 to -10
    float gateDecayMs;    // 10 to 300
    bool wahOn;
    float wahPos;         // 0 to 1

    // Overdrive (0 = Maxon OD808, 1 = MXR GT-OD)
    bool odOn;
    int odModel;
    float odDrive;        // 0 to 10
    float odTone;         // 0 to 10
    float odLevel;        // 0 to 10

    // Amp (0 = Mark IV Lead, 1 = Mark V Ch.3, 2 = Dual Rec)
    int ampModel;
    float ampBlend;       // 0 to 1 (blend into Mesa Badlander 100)
    bool pullBright;
    bool harmonicsMode;   // true = Harmonics, false = Mid Gain
    float gain;           // 0 to 10
    float drive;          // 0 to 10
    float bass;           // 0 to 10
    float mid;            // 0 to 10
    float treble;         // 0 to 10
    float presence;       // 0 to 10
    float master;         // 0 to 10

    // 5-Band Graphic EQ (-12 to +12 dB)
    bool eqOn;
    float eq80;
    float eq240;
    float eq750;
    float eq2200;
    float eq6600;

    // Cabinet Sim (Mesa 4x12 V30)
    bool cabOn;
    float micBlend;       // 0 = SM57 On-Axis, 1 = Off-Axis/Room
    float cabLowCut;      // 60 to 140 Hz
    float cabHighCut;     // 5000 to 12000 Hz

    // Post-FX Rack
    bool phaserOn;
    float phaserSpeed;    // 0.1 to 4.0 Hz
    bool phaserScript;    // true = Script, false = Block

    bool chorusOn;
    float chorusRate;     // 0.1 to 5.0 Hz
    float chorusDepth;    // 0 to 1
    float chorusMix;      // 0 to 1

    bool delayOn;
    float delayTimeMs;    // 40 to 1000 ms
    float delayFeedback;  // 0 to 0.85
    float delayMix;       // 0 to 0.8
    bool delayMod;
};

inline const std::array<PresetData, 12>& getFactoryPresets()
{
    static const std::array<PresetData, 12> presets = {{
        {
            "Laid to Rest", "Ashes of the Wake (2004)", "Drop D",
            true, -42.0f, 65.0f, false, 0.50f,
            true, 0, 0.5f, 6.5f, 8.5f,
            0, 0.0f, true, true, 7.8f, 6.5f, 2.0f, 4.5f, 7.5f, 7.0f, 6.8f,
            true, 4.5f, 1.5f, -5.5f, 2.5f, 4.0f,
            true, 0.25f, 85.0f, 8800.0f,
            false, 0.6f, true,
            false, 0.8f, 0.3f, 0.2f,
            false, 340.0f, 0.28f, 0.18f, false
        },
        {
            "Now You've Got Something to Die For", "Ashes of the Wake (2004)", "Drop D",
            true, -40.0f, 60.0f, false, 0.50f,
            true, 0, 0.8f, 6.8f, 8.8f,
            0, 0.15f, true, true, 8.2f, 7.0f, 2.5f, 4.0f, 7.5f, 7.5f, 6.6f,
            true, 5.0f, 1.5f, -6.0f, 3.0f, 4.5f,
            true, 0.22f, 90.0f, 9200.0f,
            false, 0.6f, true,
            false, 0.8f, 0.3f, 0.2f,
            false, 320.0f, 0.25f, 0.15f, false
        },
        {
            "Omerta", "Ashes of the Wake (2004)", "Drop D",
            true, -44.0f, 80.0f, false, 0.45f,
            true, 1, 1.0f, 6.0f, 8.0f,
            2, 0.25f, false, false, 8.5f, 6.0f, 4.0f, 5.0f, 7.0f, 6.8f, 6.9f,
            true, 5.5f, 2.0f, -4.5f, 2.0f, 3.5f,
            true, 0.35f, 78.0f, 8200.0f,
            false, 0.5f, true,
            false, 0.7f, 0.25f, 0.15f,
            false, 360.0f, 0.30f, 0.20f, false
        },
        {
            "Hourglass", "Ashes of the Wake (2004)", "Drop D",
            true, -43.0f, 70.0f, false, 0.50f,
            true, 0, 0.6f, 6.2f, 8.4f,
            0, 0.20f, true, true, 8.0f, 6.5f, 2.2f, 4.5f, 7.2f, 6.8f, 6.7f,
            true, 4.0f, 1.5f, -5.0f, 2.5f, 3.5f,
            true, 0.28f, 85.0f, 8600.0f,
            false, 0.6f, true,
            false, 0.8f, 0.3f, 0.2f,
            false, 350.0f, 0.26f, 0.18f, false
        },
        {
            "Walk with Me in Hell", "Sacrament (2006)", "Drop D",
            true, -41.0f, 72.0f, false, 0.50f,
            true, 0, 0.8f, 6.5f, 8.5f,
            2, 0.0f, true, true, 7.6f, 6.2f, 3.8f, 4.5f, 7.0f, 6.5f, 7.0f,
            true, 4.5f, 1.0f, -4.0f, 2.8f, 4.0f,
            true, 0.30f, 82.0f, 8900.0f,
            false, 0.5f, true,
            false, 0.9f, 0.25f, 0.15f,
            true, 380.0f, 0.28f, 0.14f, true
        },
        {
            "Redneck", "Sacrament (2006)", "Drop D",
            true, -40.0f, 60.0f, false, 0.52f,
            true, 1, 1.2f, 6.6f, 8.6f,
            0, 0.15f, true, true, 7.8f, 6.5f, 2.5f, 5.5f, 7.5f, 7.2f, 6.8f,
            true, 4.0f, 2.0f, -3.0f, 3.0f, 4.0f,
            true, 0.24f, 88.0f, 9100.0f,
            false, 0.7f, false,
            false, 0.8f, 0.25f, 0.15f,
            false, 310.0f, 0.24f, 0.15f, false
        },
        {
            "Set to Fail", "Wrath (2009)", "Drop D",
            true, -38.0f, 52.0f, false, 0.50f,
            true, 0, 0.4f, 6.0f, 8.8f,
            0, 0.0f, true, true, 8.5f, 7.2f, 2.0f, 6.0f, 6.8f, 6.5f, 6.7f,
            true, 4.5f, 2.0f, -4.5f, 2.5f, 3.0f,
            true, 0.18f, 92.0f, 8400.0f,
            false, 0.6f, true,
            false, 0.8f, 0.2f, 0.12f,
            false, 300.0f, 0.22f, 0.12f, false
        },
        {
            "Contractor", "Wrath (2009)", "Drop D",
            true, -37.0f, 48.0f, false, 0.50f,
            true, 1, 0.9f, 6.8f, 9.0f,
            0, 0.0f, true, true, 8.6f, 7.4f, 1.8f, 5.5f, 7.2f, 7.0f, 6.6f,
            true, 5.0f, 1.5f, -5.0f, 3.2f, 3.8f,
            true, 0.20f, 95.0f, 8600.0f,
            false, 0.6f, true,
            false, 0.8f, 0.2f, 0.12f,
            false, 290.0f, 0.20f, 0.10f, false
        },
        {
            "512", "VII: Sturm und Drang (2015)", "Drop D",
            true, -40.0f, 62.0f, false, 0.50f,
            true, 0, 0.7f, 6.4f, 8.5f,
            0, 0.20f, true, true, 8.0f, 6.8f, 2.2f, 5.2f, 7.4f, 7.0f, 6.8f,
            true, 4.5f, 2.0f, -4.0f, 2.8f, 3.8f,
            true, 0.26f, 86.0f, 8900.0f,
            false, 0.6f, true,
            false, 0.8f, 0.25f, 0.15f,
            false, 340.0f, 0.28f, 0.18f, false
        },
        {
            "Memento Mori", "Lamb of God (2020)", "Drop C#",
            true, -41.0f, 65.0f, false, 0.48f,
            true, 0, 0.5f, 6.6f, 8.6f,
            1, 0.30f, true, true, 8.4f, 6.6f, 2.0f, 4.8f, 7.2f, 7.0f, 6.7f,
            true, 4.0f, 2.0f, -4.5f, 2.5f, 3.5f,
            true, 0.25f, 90.0f, 8700.0f,
            false, 0.5f, true,
            false, 0.7f, 0.25f, 0.15f,
            false, 360.0f, 0.28f, 0.16f, false
        },
        {
            "2026 Touring Blend", "Mark V + Badlander Rig (2026)", "Drop D / C#",
            true, -42.0f, 68.0f, false, 0.50f,
            true, 0, 0.4f, 6.5f, 8.4f,
            1, 0.45f, true, true, 7.8f, 6.2f, 2.4f, 5.5f, 7.2f, 6.8f, 6.9f,
            true, 4.0f, 2.5f, -3.5f, 2.8f, 3.5f,
            true, 0.28f, 84.0f, 9000.0f,
            false, 0.5f, true,
            true, 0.65f, 0.28f, 0.16f,
            true, 390.0f, 0.26f, 0.16f, true
        },
        {
            "Omerta / Clean Intro", "Clean Rack Channel", "Drop D",
            true, -58.0f, 140.0f, false, 0.50f,
            false, 0, 0.0f, 5.5f, 5.0f,
            1, 0.0f, true, false, 1.8f, 1.2f, 5.0f, 5.2f, 6.2f, 5.0f, 7.5f,
            true, 1.5f, 0.5f, -1.5f, 2.0f, 2.5f,
            true, 0.45f, 75.0f, 10500.0f,
            false, 0.4f, true,
            true, 0.85f, 0.55f, 0.36f,
            true, 420.0f, 0.38f, 0.28f, true
        }
    }};
    return presets;
}

} // namespace MortonRig
