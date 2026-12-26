#pragma once
#include <JuceHeader.h>
#include <cmath>
#include <vector>

namespace MortonRig
{

struct ChainParams
{
    bool gateOn = true;
    float gateThreshDb = -42.0f;
    float gateDecayMs = 65.0f;

    bool wahOn = false;
    float wahPos = 0.5f;

    bool odOn = true;
    int odModel = 0; // 0 = Maxon OD808, 1 = MXR GT-OD
    float odDrive = 0.5f;
    float odTone = 6.5f;
    float odLevel = 8.5f;

    int ampModel = 0; // 0 = Mark IV Lead, 1 = Mark V Ch.3, 2 = Dual Rec
    float ampBlend = 0.0f; // Blend with Mesa Badlander 100
    bool pullBright = true;
    bool harmonicsMode = true;
    float gain = 7.8f;
    float drive = 6.5f;
    float bass = 2.0f;
    float mid = 4.5f;
    float treble = 7.5f;
    float presence = 7.0f;
    float master = 6.8f;

    bool eqOn = true;
    float eq80 = 4.5f;
    float eq240 = 1.5f;
    float eq750 = -5.5f;
    float eq2200 = 2.5f;
    float eq6600 = 4.0f;

    bool cabOn = true;
    float micBlend = 0.25f;
    float cabLowCut = 85.0f;
    float cabHighCut = 8800.0f;

    bool phaserOn = false;
    float phaserSpeed = 0.6f;
    bool phaserScript = true;

    bool chorusOn = false;
    float chorusRate = 0.8f;
    float chorusDepth = 0.3f;
    float chorusMix = 0.2f;

    bool delayOn = false;
    float delayTimeMs = 340.0f;
    float delayFeedback = 0.28f;
    float delayMix = 0.18f;
    bool delayMod = false;

    float inputGainDb = 0.0f;
    float outputGainDb = 0.0f;
};

class SignalChain
{
public:
    void prepare(double sampleRate, int samplesPerBlock, int numChannels)
    {
        fs = (sampleRate > 1000.0) ? sampleRate : 44100.0;
        channels = juce::jmax(1, numChannels);
        juce::dsp::ProcessSpec spec { fs, static_cast<juce::uint32>(samplesPerBlock), static_cast<juce::uint32>(channels) };

        wahFilter.prepare(spec);
        odHighPass.prepare(spec);
        odToneFilter.prepare(spec);

        preBass.prepare(spec);
        preMid.prepare(spec);
        preTreble.prepare(spec);
        pullBrightFilter.prepare(spec);
        presenceFilter.prepare(spec);

        for (auto& f : eqBands)
            f.prepare(spec);

        cabLowPass.prepare(spec);
        cabHighPass.prepare(spec);
        cabV30Peak1.prepare(spec);
        cabV30Peak2.prepare(spec);
        cabV30Notch.prepare(spec);

        delayLine.resize(static_cast<size_t>(fs * 1.5), 0.0f);
        delayWriteIdx = 0;

        chorusLineL.resize(static_cast<size_t>(fs * 0.08), 0.0f);
        chorusLineR.resize(static_cast<size_t>(fs * 0.08), 0.0f);
        chorusWriteIdx = 0;

        gateEnv = 0.0f;
        phaserPhase = 0.0f;
        chorusPhase = 0.0f;
        delayModPhase = 0.0f;
        for (int i = 0; i < 4; ++i)
            apState[i] = 0.0f;

        lastParamsValid = false;
    }

    void reset()
    {
        wahFilter.reset();
        odHighPass.reset();
        odToneFilter.reset();
        preBass.reset();
        preMid.reset();
        preTreble.reset();
        pullBrightFilter.reset();
        presenceFilter.reset();
        for (auto& f : eqBands) f.reset();
        cabLowPass.reset();
        cabHighPass.reset();
        cabV30Peak1.reset();
        cabV30Peak2.reset();
        cabV30Notch.reset();
        std::fill(delayLine.begin(), delayLine.end(), 0.0f);
        std::fill(chorusLineL.begin(), chorusLineL.end(), 0.0f);
        std::fill(chorusLineR.begin(), chorusLineR.end(), 0.0f);
        gateEnv = 0.0f;
    }

    void process(juce::AudioBuffer<float>& buffer, const ChainParams& p, float& outInputPeak, float& outOutputPeak)
    {
        updateFilters(p);

        const int numSamples = buffer.getNumSamples();
        const int numCh = buffer.getNumChannels();
        const float inGain = juce::Decibels::decibelsToGain(p.inputGainDb);
        const float outGain = juce::Decibels::decibelsToGain(p.outputGainDb) * juce::jmap(p.master, 0.0f, 10.0f, 0.0f, 1.35f);

        const float gateThresh = juce::Decibels::decibelsToGain(p.gateThreshDb);
        const float gateAttack = std::exp(-1.0f / static_cast<float>(fs * 0.002));
        const float gateRelease = std::exp(-1.0f / static_cast<float>(fs * (p.gateDecayMs * 0.001f)));

        float inPeak = 0.0f;
        float outPeak = 0.0f;

        for (int n = 0; n < numSamples; ++n)
        {
            // Sum input to mono for the guitar amp/pedal front end
            float mono = 0.0f;
            for (int ch = 0; ch < numCh; ++ch)
                mono += buffer.getReadPointer(ch)[n];
            mono = (mono / static_cast<float>(juce::jmax(1, numCh))) * inGain;
            inPeak = juce::jmax(inPeak, std::abs(mono));

            // 1. Boss NS-2 Noise Gate
            if (p.gateOn)
            {
                const float absIn = std::abs(mono);
                const float target = (absIn > gateThresh) ? 1.0f : 0.0f;
                const float coeff = (target > gateEnv) ? gateAttack : gateRelease;
                gateEnv = coeff * gateEnv + (1.0f - coeff) * target;
                mono *= gateEnv;
            }

            // 2. Dunlop Cry Baby Wah
            if (p.wahOn)
                mono = wahFilter.processSample(0, mono);

            // 3. Overdrive Boost (Maxon OD808 or MXR GT-OD)
            if (p.odOn)
            {
                mono = odHighPass.processSample(0, mono);
                const float odDriveGain = (p.odModel == 0)
                    ? juce::jmap(p.odDrive, 0.0f, 10.0f, 1.15f, 4.8f)
                    : juce::jmap(p.odDrive, 0.0f, 10.0f, 1.35f, 6.2f);
                const float odLevelGain = juce::jmap(p.odLevel, 0.0f, 10.0f, 0.25f, 2.8f);
                mono = std::tanh(mono * odDriveGain);
                mono = odToneFilter.processSample(0, mono) * odLevelGain;
            }

            // 4. Dual-Amp Stage (Mark IV / Mark V / Dual Rec blended with Badlander 100)
            mono = preBass.processSample(0, mono);
            mono = preMid.processSample(0, mono);
            mono = preTreble.processSample(0, mono);
            if (p.pullBright)
                mono = pullBrightFilter.processSample(0, mono);

            const float primaryDrive = juce::jmap(p.gain, 0.0f, 10.0f, 0.6f, 9.5f)
                                     * juce::jmap(p.drive, 0.0f, 10.0f, 0.7f, 2.6f);
            float primary = processPrimaryAmp(mono, primaryDrive, p.ampModel, p.harmonicsMode);

            // Badlander 100 low-end punch branch (Mark Morton 2026 touring rig blend)
            const float badlanderDrive = primaryDrive * 0.92f;
            float badlander = std::tanh(mono * badlanderDrive * 1.15f);
            badlander = 0.65f * std::tanh(badlander * 2.2f) + 0.35f * badlander;

            mono = primary * (1.0f - p.ampBlend) + badlander * p.ampBlend;
            mono = presenceFilter.processSample(0, mono);

            // 5. Mesa 5-Band Graphic EQ
            if (p.eqOn)
            {
                for (auto& band : eqBands)
                    mono = band.processSample(0, mono);
            }

            // 6. Mesa Rectifier 4x12 V30 Cabinet Simulation
            if (p.cabOn)
            {
                mono = cabHighPass.processSample(0, mono);
                mono = cabV30Peak1.processSample(0, mono);
                mono = cabV30Notch.processSample(0, mono);
                mono = cabV30Peak2.processSample(0, mono);
                mono = cabLowPass.processSample(0, mono);
            }

            // 7a. MXR EVH Phase 90 (4-stage all-pass)
            if (p.phaserOn)
            {
                phaserPhase += static_cast<float>(p.phaserSpeed / fs);
                if (phaserPhase >= 1.0f) phaserPhase -= 1.0f;
                const float lfo = 0.5f * (1.0f + std::sin(juce::MathConstants<float>::twoPi * phaserPhase));
                const float minF = 350.0f;
                const float maxF = 2400.0f;
                const float f = minF + lfo * (maxF - minF);
                const float a = (1.0f - static_cast<float>(std::tan(juce::MathConstants<double>::pi * f / fs))) /
                                (1.0f + static_cast<float>(std::tan(juce::MathConstants<double>::pi * f / fs)));
                float x = mono;
                const float fb = p.phaserScript ? 0.25f : 0.60f;
                x += apState[3] * fb;
                for (int s = 0; s < 4; ++s)
                {
                    const float y = a * x + apState[s];
                    apState[s] = x - a * y;
                    x = y;
                }
                mono = mono * 0.62f + x * (p.phaserScript ? 0.42f : 0.55f);
            }

            // Split to stereo for Chorus & Delay
            float outL = mono;
            float outR = mono;

            // 7b. MXR Stereo Chorus
            if (p.chorusOn && !chorusLineL.empty())
            {
                chorusPhase += static_cast<float>(p.chorusRate / fs);
                if (chorusPhase >= 1.0f) chorusPhase -= 1.0f;
                const float modL = 0.5f * (1.0f + std::sin(juce::MathConstants<float>::twoPi * chorusPhase));
                const float modR = 0.5f * (1.0f + std::cos(juce::MathConstants<float>::twoPi * chorusPhase));

                chorusLineL[chorusWriteIdx] = outL;
                chorusLineR[chorusWriteIdx] = outR;

                const float dL = static_cast<float>(fs * (0.008 + 0.012 * p.chorusDepth * modL));
                const float dR = static_cast<float>(fs * (0.008 + 0.012 * p.chorusDepth * modR));
                const float wetL = readInterpolated(chorusLineL, chorusWriteIdx, dL);
                const float wetR = readInterpolated(chorusLineR, chorusWriteIdx, dR);

                outL = outL * (1.0f - p.chorusMix) + wetL * p.chorusMix;
                outR = outR * (1.0f - p.chorusMix) + wetR * p.chorusMix;

                chorusWriteIdx = (chorusWriteIdx + 1) % chorusLineL.size();
            }

            // 7c. MXR Carbon Copy Deluxe Analog Delay
            if (p.delayOn && !delayLine.empty())
            {
                delayModPhase += static_cast<float>(1.2 / fs);
                if (delayModPhase >= 1.0f) delayModPhase -= 1.0f;
                const float modMs = p.delayMod ? (3.5f * std::sin(juce::MathConstants<float>::twoPi * delayModPhase)) : 0.0f;
                const float delaySamples = juce::jlimit(1.0f, static_cast<float>(delayLine.size() - 2),
                    static_cast<float>(fs * (p.delayTimeMs + modMs) * 0.001f));

                const float delayed = readInterpolated(delayLine, delayWriteIdx, delaySamples);
                // Dark BBD analog coloration via simple 1-pole soft saturation
                const float filtered = std::tanh(delayed * 0.92f) * 0.88f;
                delayLine[delayWriteIdx] = (outL + outR) * 0.5f + filtered * p.delayFeedback;
                delayWriteIdx = (delayWriteIdx + 1) % delayLine.size();

                outL += filtered * p.delayMix;
                outR += filtered * p.delayMix * 0.96f;
            }

            // Output gain + gentle safety limiter
            outL = std::tanh(outL * outGain * 0.78f);
            outR = std::tanh(outR * outGain * 0.78f);

            outPeak = juce::jmax(outPeak, std::max(std::abs(outL), std::abs(outR)));

            if (numCh >= 1) buffer.getWritePointer(0)[n] = outL;
            if (numCh >= 2) buffer.getWritePointer(1)[n] = outR;
            for (int ch = 2; ch < numCh; ++ch)
                buffer.getWritePointer(ch)[n] = 0.5f * (outL + outR);
        }

        outInputPeak = inPeak;
        outOutputPeak = outPeak;
    }

private:
    static float processPrimaryAmp(float x, float drive, int model, bool harmonics)
    {
        // Multi-stage asymmetric tube waveshaper approximating Mesa cascaded triodes
        float s = std::tanh(x * drive * (model == 2 ? 1.12f : 1.0f));
        if (model == 0) // Mark IV Lead
        {
            s = std::tanh(s * (harmonics ? 2.45f : 1.95f) + 0.09f * s * s);
            s = std::tanh(s * 1.45f);
        }
        else if (model == 1) // Mark V Ch.3
        {
            s = std::tanh(s * (harmonics ? 2.7f : 2.1f) + 0.05f * s * s);
            s = std::tanh(s * 1.38f);
        }
        else // Dual Rectifier
        {
            s = std::tanh(s * 2.15f - 0.12f * std::abs(s) * s);
            s = std::tanh(s * 1.55f);
        }
        return s * 0.72f;
    }

    static float readInterpolated(const std::vector<float>& buf, size_t writeIdx, float delaySamples)
    {
        const float sizeF = static_cast<float>(buf.size());
        float readPos = static_cast<float>(writeIdx) - delaySamples;
        while (readPos < 0.0f) readPos += sizeF;
        const size_t i0 = static_cast<size_t>(readPos) % buf.size();
        const size_t i1 = (i0 + 1) % buf.size();
        const float frac = readPos - std::floor(readPos);
        return buf[i0] * (1.0f - frac) + buf[i1] * frac;
    }

    void updateFilters(const ChainParams& p)
    {
        using Coeffs = juce::dsp::IIR::Coefficients<float>;

        // Wah filter sweep (380 Hz to 2150 Hz)
        const float wahFreq = juce::jmap(p.wahPos, 0.0f, 1.0f, 380.0f, 2150.0f);
        *wahFilter.state = *Coeffs::makeBandPass(fs, wahFreq, 4.2f);

        // OD tight high-pass & tone tilt
        const float odHp = (p.odModel == 0) ? 720.0f : 580.0f;
        *odHighPass.state = *Coeffs::makeHighPass(fs, odHp * 0.45f, 0.707f);
        const float odToneDb = juce::jmap(p.odTone, 0.0f, 10.0f, -6.0f, 7.0f);
        *odToneFilter.state = *Coeffs::makeHighShelf(fs, 1800.0f, 0.707f, juce::Decibels::decibelsToGain(odToneDb));

        // Pre-distortion tone stack (Mark series keeps bass low to stay tight!)
        const float bassDb = juce::jmap(p.bass, 0.0f, 10.0f, -9.0f, 7.5f);
        const float midDb = juce::jmap(p.mid, 0.0f, 10.0f, -7.0f, 6.5f);
        const float trebDb = juce::jmap(p.treble, 0.0f, 10.0f, -6.0f, 8.5f);
        const float presDb = juce::jmap(p.presence, 0.0f, 10.0f, -6.0f, 8.0f);

        *preBass.state = *Coeffs::makeLowShelf(fs, 130.0f, 0.707f, juce::Decibels::decibelsToGain(bassDb));
        *preMid.state = *Coeffs::makePeakFilter(fs, 650.0f, 1.1f, juce::Decibels::decibelsToGain(midDb));
        *preTreble.state = *Coeffs::makeHighShelf(fs, 2100.0f, 0.707f, juce::Decibels::decibelsToGain(trebDb));
        *pullBrightFilter.state = *Coeffs::makeHighShelf(fs, 3600.0f, 0.8f, juce::Decibels::decibelsToGain(3.2f));
        *presenceFilter.state = *Coeffs::makeHighShelf(fs, 4200.0f, 0.707f, juce::Decibels::decibelsToGain(presDb));

        // Mesa 5-Band Graphic EQ
        static constexpr float freqs[5] = { 80.0f, 240.0f, 750.0f, 2200.0f, 6600.0f };
        const float gains[5] = { p.eq80, p.eq240, p.eq750, p.eq2200, p.eq6600 };
        for (int i = 0; i < 5; ++i)
            *eqBands[i].state = *Coeffs::makePeakFilter(fs, freqs[i], 1.45f, juce::Decibels::decibelsToGain(gains[i]));

        // Mesa Rectifier 4x12 Celestion V30 Voicing
        *cabHighPass.state = *Coeffs::makeHighPass(fs, p.cabLowCut, 0.75f);
        *cabLowPass.state = *Coeffs::makeLowPass(fs, p.cabHighCut, 0.85f);
        const float micShift = juce::jmap(p.micBlend, 0.0f, 1.0f, 1.0f, 0.86f);
        *cabV30Peak1.state = *Coeffs::makePeakFilter(fs, 118.0f, 1.5f, juce::Decibels::decibelsToGain(3.8f));
        *cabV30Notch.state = *Coeffs::makePeakFilter(fs, 480.0f, 2.2f, juce::Decibels::decibelsToGain(-3.5f));
        *cabV30Peak2.state = *Coeffs::makePeakFilter(fs, 2650.0f * micShift, 2.1f, juce::Decibels::decibelsToGain(4.5f - p.micBlend * 1.8f));

        lastParamsValid = true;
    }

    double fs = 44100.0;
    int channels = 2;
    bool lastParamsValid = false;

    using Filter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;
    Filter wahFilter, odHighPass, odToneFilter;
    Filter preBass, preMid, preTreble, pullBrightFilter, presenceFilter;
    std::array<Filter, 5> eqBands;
    Filter cabHighPass, cabLowPass, cabV30Peak1, cabV30Peak2, cabV30Notch;

    std::vector<float> delayLine;
    size_t delayWriteIdx = 0;
    std::vector<float> chorusLineL, chorusLineR;
    size_t chorusWriteIdx = 0;

    float gateEnv = 0.0f;
    float phaserPhase = 0.0f;
    float chorusPhase = 0.0f;
    float delayModPhase = 0.0f;
    float apState[4] { 0.0f, 0.0f, 0.0f, 0.0f };
};

} // namespace MortonRig
