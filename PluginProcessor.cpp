#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

MortonRigAudioProcessor::MortonRigAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    applyPreset(0);
}

juce::AudioProcessorValueTreeState::ParameterLayout MortonRigAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto addBool = [&](const char* id, const char* name, bool def) {
        p.push_back(std::make_unique<juce::AudioParameterBool>(id, name, def));
    };
    auto addFloat = [&](const char* id, const char* name, float minV, float maxV, float step, float def) {
        p.push_back(std::make_unique<juce::AudioParameterFloat>(
            id, name, juce::NormalisableRange<float>(minV, maxV, step), def));
    };
    auto addChoice = [&](const char* id, const char* name, juce::StringArray choices, int def) {
        p.push_back(std::make_unique<juce::AudioParameterChoice>(id, name, choices, def));
    };

    // Gate & Wah
    addBool("gateOn", "Noise Gate On", true);
    addFloat("gateThresh", "Gate Threshold", -80.0f, -10.0f, 0.5f, -42.0f);
    addFloat("gateDecay", "Gate Decay", 10.0f, 300.0f, 1.0f, 65.0f);
    addBool("wahOn", "Wah On", false);
    addFloat("wahPos", "Wah Position", 0.0f, 1.0f, 0.01f, 0.5f);

    // Overdrive
    addBool("odOn", "Overdrive On", true);
    addChoice("odModel", "Overdrive Model", { "Maxon OD808", "MXR GT-OD" }, 0);
    addFloat("odDrive", "OD Drive", 0.0f, 10.0f, 0.1f, 0.5f);
    addFloat("odTone", "OD Tone", 0.0f, 10.0f, 0.1f, 6.5f);
    addFloat("odLevel", "OD Level", 0.0f, 10.0f, 0.1f, 8.5f);

    // Amp
    addChoice("ampModel", "Amp Model", { "Mark IV Lead", "Mark V Ch.3", "Dual Rectifier" }, 0);
    addFloat("ampBlend", "Badlander Blend", 0.0f, 1.0f, 0.01f, 0.0f);
    addBool("pullBright", "Pull Bright", true);
    addBool("harmonicsMode", "Harmonics Mode", true);
    addFloat("gain", "Amp Gain", 0.0f, 10.0f, 0.1f, 7.8f);
    addFloat("drive", "Lead Drive", 0.0f, 10.0f, 0.1f, 6.5f);
    addFloat("bass", "Bass", 0.0f, 10.0f, 0.1f, 2.0f);
    addFloat("mid", "Mid", 0.0f, 10.0f, 0.1f, 4.5f);
    addFloat("treble", "Treble", 0.0f, 10.0f, 0.1f, 7.5f);
    addFloat("presence", "Presence", 0.0f, 10.0f, 0.1f, 7.0f);
    addFloat("master", "Master", 0.0f, 10.0f, 0.1f, 6.8f);

    // 5-Band EQ
    addBool("eqOn", "5-Band EQ On", true);
    addFloat("eq80", "EQ 80 Hz", -12.0f, 12.0f, 0.1f, 4.5f);
    addFloat("eq240", "EQ 240 Hz", -12.0f, 12.0f, 0.1f, 1.5f);
    addFloat("eq750", "EQ 750 Hz", -12.0f, 12.0f, 0.1f, -5.5f);
    addFloat("eq2200", "EQ 2200 Hz", -12.0f, 12.0f, 0.1f, 2.5f);
    addFloat("eq6600", "EQ 6600 Hz", -12.0f, 12.0f, 0.1f, 4.0f);

    // Cab Sim
    addBool("cabOn", "Cab Sim On", true);
    addFloat("micBlend", "Mic Blend", 0.0f, 1.0f, 0.01f, 0.25f);
    addFloat("cabLowCut", "Cab Low Cut", 60.0f, 140.0f, 1.0f, 85.0f);
    addFloat("cabHighCut", "Cab High Cut", 5000.0f, 12000.0f, 50.0f, 8800.0f);

    // Post-FX Rack
    addBool("phaserOn", "Phase 90 On", false);
    addFloat("phaserSpeed", "Phase 90 Speed", 0.1f, 4.0f, 0.05f, 0.6f);
    addBool("phaserScript", "Phase 90 Script", true);

    addBool("chorusOn", "Chorus On", false);
    addFloat("chorusRate", "Chorus Rate", 0.1f, 5.0f, 0.05f, 0.8f);
    addFloat("chorusDepth", "Chorus Depth", 0.0f, 1.0f, 0.01f, 0.3f);
    addFloat("chorusMix", "Chorus Mix", 0.0f, 1.0f, 0.01f, 0.2f);

    addBool("delayOn", "Carbon Copy On", false);
    addFloat("delayTime", "Delay Time (ms)", 40.0f, 1000.0f, 1.0f, 340.0f);
    addFloat("delayFeedback", "Delay Regen", 0.0f, 0.85f, 0.01f, 0.28f);
    addFloat("delayMix", "Delay Mix", 0.0f, 0.8f, 0.01f, 0.18f);
    addBool("delayMod", "Delay Mod", false);

    // Global I/O
    addFloat("inputGain", "Input Gain (dB)", -18.0f, 18.0f, 0.1f, 0.0f);
    addFloat("outputGain", "Output Gain (dB)", -18.0f, 18.0f, 0.1f, 0.0f);

    return { p.begin(), p.end() };
}

void MortonRigAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = (sampleRate > 1000.0) ? sampleRate : 44100.0;
    signalChain.prepare(currentSampleRate, samplesPerBlock, getTotalNumOutputChannels());
    tunerBuffer.fill(0.0f);
    tunerWriteIdx = 0;
    tunerHopCounter = 0;
    metroSampleCounter = 0.0;
    metroBeatIndex = 0;
    clickEnv = 0.0f;
}

void MortonRigAudioProcessor::releaseResources()
{
    signalChain.reset();
}

bool MortonRigAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto outSet = layouts.getMainOutputChannelSet();
    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;
    return true;
}

float MortonRigAudioProcessor::estimatePitchAutocorr() const
{
    // Unwrap circular buffer into linear order for clean autocorrelation
    float rms = 0.0f;
    for (int i = 0; i < kTunerBufSize; ++i)
        rms += tunerBuffer[static_cast<size_t>(i)] * tunerBuffer[static_cast<size_t>(i)];
    rms = std::sqrt(rms / static_cast<float>(kTunerBufSize));
    if (rms < 0.008f)
        return 0.0f;

    // Guitar range: ~55 Hz (Drop A/B) to ~420 Hz (high E + harmonics)
    const int minLag = juce::jmax(16, static_cast<int>(currentSampleRate / 420.0));
    const int maxLag = juce::jmin(kTunerBufSize / 2, static_cast<int>(currentSampleRate / 55.0));

    float bestCorr = 0.0f;
    int bestLag = -1;
    const int win = kTunerBufSize / 2;

    for (int lag = minLag; lag <= maxLag; ++lag)
    {
        float sum = 0.0f;
        float e1 = 0.0f;
        float e2 = 0.0f;
        for (int i = 0; i < win; i += 2)
        {
            const int idx1 = (tunerWriteIdx + i) % kTunerBufSize;
            const int idx2 = (tunerWriteIdx + i + lag) % kTunerBufSize;
            const float x1 = tunerBuffer[static_cast<size_t>(idx1)];
            const float x2 = tunerBuffer[static_cast<size_t>(idx2)];
            sum += x1 * x2;
            e1 += x1 * x1;
            e2 += x2 * x2;
        }
        const float denom = std::sqrt(e1 * e2) + 1.0e-8f;
        const float corr = sum / denom;
        if (corr > bestCorr)
        {
            bestCorr = corr;
            bestLag = lag;
        }
    }

    if (bestLag > 0 && bestCorr > 0.62f)
        return static_cast<float>(currentSampleRate / static_cast<double>(bestLag));
    return 0.0f;
}

void MortonRigAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();

    // Feed clean DI input into tuner ring buffer BEFORE gate/amp processing
    if (tunerActive.load() && numCh > 0)
    {
        const float* ch0 = buffer.getReadPointer(0);
        for (int n = 0; n < numSamples; ++n)
        {
            tunerBuffer[static_cast<size_t>(tunerWriteIdx)] = ch0[n];
            tunerWriteIdx = (tunerWriteIdx + 1) % kTunerBufSize;
            if (++tunerHopCounter >= 512)
            {
                tunerHopCounter = 0;
                const float pitch = estimatePitchAutocorr();
                if (pitch > 0.0f)
                    detectedPitchHz.store(pitch);
            }
        }
    }

    MortonRig::ChainParams p;
    p.gateOn = apvts.getRawParameterValue("gateOn")->load() > 0.5f;
    p.gateThreshDb = apvts.getRawParameterValue("gateThresh")->load();
    p.gateDecayMs = apvts.getRawParameterValue("gateDecay")->load();
    p.wahOn = apvts.getRawParameterValue("wahOn")->load() > 0.5f;
    p.wahPos = apvts.getRawParameterValue("wahPos")->load();

    p.odOn = apvts.getRawParameterValue("odOn")->load() > 0.5f;
    p.odModel = static_cast<int>(apvts.getRawParameterValue("odModel")->load());
    p.odDrive = apvts.getRawParameterValue("odDrive")->load();
    p.odTone = apvts.getRawParameterValue("odTone")->load();
    p.odLevel = apvts.getRawParameterValue("odLevel")->load();

    p.ampModel = static_cast<int>(apvts.getRawParameterValue("ampModel")->load());
    p.ampBlend = apvts.getRawParameterValue("ampBlend")->load();
    p.pullBright = apvts.getRawParameterValue("pullBright")->load() > 0.5f;
    p.harmonicsMode = apvts.getRawParameterValue("harmonicsMode")->load() > 0.5f;
    p.gain = apvts.getRawParameterValue("gain")->load();
    p.drive = apvts.getRawParameterValue("drive")->load();
    p.bass = apvts.getRawParameterValue("bass")->load();
    p.mid = apvts.getRawParameterValue("mid")->load();
    p.treble = apvts.getRawParameterValue("treble")->load();
    p.presence = apvts.getRawParameterValue("presence")->load();
    p.master = apvts.getRawParameterValue("master")->load();

    p.eqOn = apvts.getRawParameterValue("eqOn")->load() > 0.5f;
    p.eq80 = apvts.getRawParameterValue("eq80")->load();
    p.eq240 = apvts.getRawParameterValue("eq240")->load();
    p.eq750 = apvts.getRawParameterValue("eq750")->load();
    p.eq2200 = apvts.getRawParameterValue("eq2200")->load();
    p.eq6600 = apvts.getRawParameterValue("eq6600")->load();

    p.cabOn = apvts.getRawParameterValue("cabOn")->load() > 0.5f;
    p.micBlend = apvts.getRawParameterValue("micBlend")->load();
    p.cabLowCut = apvts.getRawParameterValue("cabLowCut")->load();
    p.cabHighCut = apvts.getRawParameterValue("cabHighCut")->load();

    p.phaserOn = apvts.getRawParameterValue("phaserOn")->load() > 0.5f;
    p.phaserSpeed = apvts.getRawParameterValue("phaserSpeed")->load();
    p.phaserScript = apvts.getRawParameterValue("phaserScript")->load() > 0.5f;

    p.chorusOn = apvts.getRawParameterValue("chorusOn")->load() > 0.5f;
    p.chorusRate = apvts.getRawParameterValue("chorusRate")->load();
    p.chorusDepth = apvts.getRawParameterValue("chorusDepth")->load();
    p.chorusMix = apvts.getRawParameterValue("chorusMix")->load();

    p.delayOn = apvts.getRawParameterValue("delayOn")->load() > 0.5f;
    p.delayTimeMs = apvts.getRawParameterValue("delayTime")->load();
    p.delayFeedback = apvts.getRawParameterValue("delayFeedback")->load();
    p.delayMix = apvts.getRawParameterValue("delayMix")->load();
    p.delayMod = apvts.getRawParameterValue("delayMod")->load() > 0.5f;

    p.inputGainDb = apvts.getRawParameterValue("inputGain")->load();
    p.outputGainDb = apvts.getRawParameterValue("outputGain")->load();

    float inPk = 0.0f, outPk = 0.0f;
    signalChain.process(buffer, p, inPk, outPk);
    inputPeak.store(inPk);

    // Silent tuning mute
    if (tunerActive.load() && tunerMute.load())
    {
        buffer.clear();
        outPk = 0.0f;
    }

    // Built-in Adjustable Metronome click mix (added cleanly after amp/cab so it never distorts)
    if (metroOn.load())
    {
        const double bpm = juce::jlimit(40.0, 240.0, static_cast<double>(metroBpm.load()));
        const double samplesPerBeat = currentSampleRate * 60.0 / bpm;
        const int beatsPerBar = juce::jmax(1, metroBeatsPerBar.load());
        const float vol = juce::jlimit(0.0f, 1.0f, metroVolume.load()) * 0.55f;
        const float decayCoeff = std::exp(-1.0f / static_cast<float>(currentSampleRate * 0.014));

        for (int n = 0; n < numSamples; ++n)
        {
            if (metroSampleCounter <= 0.0)
            {
                const bool isDownbeat = (metroBeatIndex == 0);
                clickFreq = isDownbeat ? 1240.0f : 840.0f;
                clickEnv = isDownbeat ? 1.0f : 0.68f;
                clickPhase = 0.0f;
                metroCurrentBeat.store(metroBeatIndex);
                metroBeatIndex = (metroBeatIndex + 1) % beatsPerBar;
                metroSampleCounter += samplesPerBeat;
            }
            metroSampleCounter -= 1.0;

            if (clickEnv > 0.0005f)
            {
                const float click = std::sin(clickPhase) * clickEnv * vol;
                clickPhase += static_cast<float>(juce::MathConstants<double>::twoPi * static_cast<double>(clickFreq) / currentSampleRate);
                clickEnv *= decayCoeff;
                for (int ch = 0; ch < numCh; ++ch)
                    buffer.getWritePointer(ch)[n] = juce::jlimit(-1.0f, 1.0f, buffer.getReadPointer(ch)[n] + click);
                outPk = juce::jmax(outPk, std::abs(click));
            }
        }
    }
    else
    {
        metroSampleCounter = 0.0;
        metroBeatIndex = 0;
        clickEnv = 0.0f;
    }

    outputPeak.store(outPk);
}

int MortonRigAudioProcessor::getNumPrograms()
{
    return static_cast<int>(MortonRig::getFactoryPresets().size());
}

int MortonRigAudioProcessor::getCurrentProgram()
{
    return currentProgramIndex;
}

void MortonRigAudioProcessor::setCurrentProgram(int index)
{
    applyPreset(index);
}

const juce::String MortonRigAudioProcessor::getProgramName(int index)
{
    const auto& presets = MortonRig::getFactoryPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return presets[static_cast<size_t>(index)].name;
    return {};
}

void MortonRigAudioProcessor::applyPreset(int index)
{
    const auto& presets = MortonRig::getFactoryPresets();
    if (index < 0 || index >= static_cast<int>(presets.size()))
        return;

    currentProgramIndex = index;
    const auto& pr = presets[static_cast<size_t>(index)];

    auto setParam = [&](const char* id, float value) {
        if (auto* param = apvts.getParameter(id))
            param->setValueNotifyingHost(param->convertTo0to1(value));
    };

    setParam("gateOn", pr.gateOn ? 1.0f : 0.0f);
    setParam("gateThresh", pr.gateThreshDb);
    setParam("gateDecay", pr.gateDecayMs);
    setParam("wahOn", pr.wahOn ? 1.0f : 0.0f);
    setParam("wahPos", pr.wahPos);

    setParam("odOn", pr.odOn ? 1.0f : 0.0f);
    setParam("odModel", static_cast<float>(pr.odModel));
    setParam("odDrive", pr.odDrive);
    setParam("odTone", pr.odTone);
    setParam("odLevel", pr.odLevel);

    setParam("ampModel", static_cast<float>(pr.ampModel));
    setParam("ampBlend", pr.ampBlend);
    setParam("pullBright", pr.pullBright ? 1.0f : 0.0f);
    setParam("harmonicsMode", pr.harmonicsMode ? 1.0f : 0.0f);
    setParam("gain", pr.gain);
    setParam("drive", pr.drive);
    setParam("bass", pr.bass);
    setParam("mid", pr.mid);
    setParam("treble", pr.treble);
    setParam("presence", pr.presence);
    setParam("master", pr.master);

    setParam("eqOn", pr.eqOn ? 1.0f : 0.0f);
    setParam("eq80", pr.eq80);
    setParam("eq240", pr.eq240);
    setParam("eq750", pr.eq750);
    setParam("eq2200", pr.eq2200);
    setParam("eq6600", pr.eq6600);

    setParam("cabOn", pr.cabOn ? 1.0f : 0.0f);
    setParam("micBlend", pr.micBlend);
    setParam("cabLowCut", pr.cabLowCut);
    setParam("cabHighCut", pr.cabHighCut);

    setParam("phaserOn", pr.phaserOn ? 1.0f : 0.0f);
    setParam("phaserSpeed", pr.phaserSpeed);
    setParam("phaserScript", pr.phaserScript ? 1.0f : 0.0f);

    setParam("chorusOn", pr.chorusOn ? 1.0f : 0.0f);
    setParam("chorusRate", pr.chorusRate);
    setParam("chorusDepth", pr.chorusDepth);
    setParam("chorusMix", pr.chorusMix);

    setParam("delayOn", pr.delayOn ? 1.0f : 0.0f);
    setParam("delayTime", pr.delayTimeMs);
    setParam("delayFeedback", pr.delayFeedback);
    setParam("delayMix", pr.delayMix);
    setParam("delayMod", pr.delayMod ? 1.0f : 0.0f);
}

void MortonRigAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void MortonRigAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessorEditor* MortonRigAudioProcessor::createEditor()
{
    return new MortonRigAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MortonRigAudioProcessor();
}
