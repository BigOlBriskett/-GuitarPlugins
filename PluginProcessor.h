#pragma once
#include <JuceHeader.h>
#include "DSP/SignalChain.h"
#include "Presets/LambOfGodPresets.h"
#include <array>
#include <atomic>

class MortonRigAudioProcessor : public juce::AudioProcessor
{
public:
    MortonRigAudioProcessor();
    ~MortonRigAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.2; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts;

    std::atomic<float> inputPeak { 0.0f };
    std::atomic<float> outputPeak { 0.0f };

    // Built-in Chromatic Tuner (lock-free readouts for GUI)
    std::atomic<bool>  tunerActive { false };
    std::atomic<bool>  tunerMute { false };
    std::atomic<float> detectedPitchHz { 0.0f };
    std::atomic<float> detectedRms { 0.0f };

    // Built-in Adjustable Metronome (sample-accurate audio thread)
    std::atomic<bool>  metroOn { false };
    std::atomic<float> metroBpm { 120.0f };
    std::atomic<int>   metroBeatsPerBar { 4 }; // 4/4, 3/4, 6/8, 7/8
    std::atomic<float> metroVolume { 0.5f };
    std::atomic<int>   metroCurrentBeat { 0 };

    void applyPreset(int index);

private:
    float estimatePitchAutocorr() const;

    MortonRig::SignalChain signalChain;
    int currentProgramIndex = 0;
    double currentSampleRate = 44100.0;

    // Tuner circular buffer (clean pre-amp DI signal)
    static constexpr int kTunerBufSize = 2048;
    std::array<float, kTunerBufSize> tunerBuffer {};
    int tunerWriteIdx = 0;
    int tunerHopCounter = 0;

    // Metronome click synth state
    double metroSampleCounter = 0.0;
    int metroBeatIndex = 0;
    float clickEnv = 0.0f;
    float clickPhase = 0.0f;
    float clickFreq = 1200.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MortonRigAudioProcessor)
};
