#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class MortonRigAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MortonRigAudioProcessorEditor(MortonRigAudioProcessor&);
    ~MortonRigAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void makeKnob(juce::Slider& s, juce::Label& l, const juce::String& name);

    MortonRigAudioProcessor& proc;

    juce::ComboBox presetBox;
    juce::ComboBox ampModelBox;
    juce::ComboBox odModelBox;

    juce::ToggleButton gateBtn { "NS-2 GATE" }, odBtn { "OVERDRIVE" }, eqBtn { "5-BAND EQ" },
                       brightBtn { "PULL BRIGHT" }, harmBtn { "HARMONICS" }, cabBtn { "4x12 V30" },
                       phaserBtn { "PHASE 90" }, chorusBtn { "CHORUS" }, delayBtn { "CARBON COPY" };

    juce::Slider gateThresh, odDrive, odTone, odLevel;
    juce::Slider ampBlend, gain, drive, bass, mid, treble, presence, master;
    juce::Slider eq80, eq240, eq750, eq2200, eq6600;
    juce::Slider micBlend, delayTime, delayMix, chorusMix, phaserSpeed;

    juce::Label lGate, lOdD, lOdT, lOdL, lBlend, lGain, lDrive, lBass, lMid, lTreb, lPres, lMast;
    juce::Label lEq80, lEq240, lEq750, lEq2200, lEq6600;
    juce::Label lMic, lDlyT, lDlyM, lChoM, lPhsS;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAtts;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> btnAtts;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAtts;

    float inMeter = 0.0f;
    float outMeter = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MortonRigAudioProcessorEditor)
};
