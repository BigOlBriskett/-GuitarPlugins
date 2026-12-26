#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class MortonHardwareLookAndFeel : public juce::LookAndFeel_V4
{
public:
    enum KnobStyle
    {
        MesaFluted = 0,
        BossBlack,
        PedalCream,
        MxrBlack,
        RackSilver
    };

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(3.0f);
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const int style = static_cast<int>(slider.getProperties().getWithDefault("knobStyle", MesaFluted));

        // Drop shadow
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.fillEllipse(cx - radius + 1.5f, cy - radius + 3.0f, radius * 2.0f, radius * 2.0f);

        // Dial ticks around the knob
        g.setColour(juce::Colour(0xff9ca3af).withAlpha(0.55f));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = rotaryStartAngle + (static_cast<float>(i) / 10.0f) * (rotaryEndAngle - rotaryStartAngle);
            const float r0 = radius + 1.0f;
            const float r1 = radius + ((i % 5 == 0) ? 4.2f : 2.6f);
            g.drawLine(cx + std::sin(a) * r0, cy - std::cos(a) * r0,
                       cx + std::sin(a) * r1, cy - std::cos(a) * r1, 1.0f);
        }

        // Outer skirt / bezel
        juce::Colour outerCol = juce::Colour(0xff141518);
        juce::Colour capTop   = juce::Colour(0xff3a3d45);
        juce::Colour capBot   = juce::Colour(0xff1a1c21);
        juce::Colour ptrCol   = juce::Colours::white;

        if (style == MesaFluted)
        {
            outerCol = juce::Colour(0xff101114);
            capTop   = juce::Colour(0xffc8cbd1);
            capBot   = juce::Colour(0xff6b707a);
            ptrCol   = juce::Colours::white;
        }
        else if (style == BossBlack)
        {
            outerCol = juce::Colour(0xff151619);
            capTop   = juce::Colour(0xff2c2f36);
            capBot   = juce::Colour(0xff141518);
            ptrCol   = juce::Colour(0xfff3f4f6);
        }
        else if (style == PedalCream)
        {
            outerCol = juce::Colour(0xff1b1d20);
            capTop   = juce::Colour(0xffe5e7eb);
            capBot   = juce::Colour(0xff9ca3af);
            ptrCol   = juce::Colour(0xff111215);
        }
        else if (style == MxrBlack)
        {
            outerCol = juce::Colour(0xff0d0e11);
            capTop   = juce::Colour(0xff292b30);
            capBot   = juce::Colour(0xff121317);
            ptrCol   = juce::Colour(0xfffef08a);
        }
        else if (style == RackSilver)
        {
            outerCol = juce::Colour(0xff22252b);
            capTop   = juce::Colour(0xffd4d7dd);
            capBot   = juce::Colour(0xff7d838e);
            ptrCol   = juce::Colour(0xffe04832);
        }

        g.setColour(outerCol);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        // Fluted knurling dots around rim
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        const int notches = (style == MesaFluted) ? 14 : 10;
        for (int i = 0; i < notches; ++i)
        {
            const float na = angle + static_cast<float>(i) * juce::MathConstants<float>::twoPi / static_cast<float>(notches);
            const float nr = radius * 0.87f;
            g.fillEllipse(cx + std::sin(na) * nr - 1.1f, cy - std::cos(na) * nr - 1.1f, 2.2f, 2.2f);
        }

        // Metallic inner cap
        const float capR = radius * 0.66f;
        juce::ColourGradient capGrad(capTop, cx - capR * 0.5f, cy - capR * 0.6f,
                                     capBot, cx + capR * 0.6f, cy + capR * 0.7f, false);
        g.setGradientFill(capGrad);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        // Indicator line
        juce::Path p;
        p.addRoundedRectangle(-1.35f, -radius * 0.90f, 2.7f, radius * 0.60f, 1.2f);
        g.setColour(ptrCol);
        g.fillPath(p, juce::AffineTransform::rotation(angle).translated(cx, cy));
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float /*minSliderPos*/, float /*maxSliderPos*/,
                          juce::Slider::SliderStyle style, juce::Slider& /*slider*/) override
    {
        if (style != juce::Slider::LinearVertical)
            return;

        const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
        const float top = static_cast<float>(y) + 6.0f;
        const float bot = static_cast<float>(y + height) - 6.0f;

        // Tick marks behind fader slot
        g.setColour(juce::Colour(0xff6b7280).withAlpha(0.6f));
        for (int i = 0; i <= 4; ++i)
        {
            const float ty = juce::jmap(static_cast<float>(i), 0.0f, 4.0f, top, bot);
            const float len = (i == 2) ? 14.0f : 9.0f;
            g.drawLine(cx - len, ty, cx + len, ty, (i == 2) ? 1.6f : 0.9f);
        }

        // Recessed slot
        g.setColour(juce::Colour(0xff08090b));
        g.fillRoundedRectangle(cx - 2.5f, top, 5.0f, bot - top, 2.5f);
        g.setColour(juce::Colour(0xff374151));
        g.drawRoundedRectangle(cx - 2.5f, top, 5.0f, bot - top, 2.5f, 0.8f);

        // Mesa-style slider cap
        const float capW = 24.0f;
        const float capH = 12.0f;
        const float cy = juce::jlimit(top, bot, sliderPos);
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.fillRoundedRectangle(cx - capW * 0.5f + 1.0f, cy - capH * 0.5f + 2.0f, capW, capH, 2.5f);

        juce::ColourGradient capGrad(juce::Colour(0xffef4444), cx, cy - capH * 0.5f,
                                     juce::Colour(0xff991b1b), cx, cy + capH * 0.5f, false);
        g.setGradientFill(capGrad);
        g.fillRoundedRectangle(cx - capW * 0.5f, cy - capH * 0.5f, capW, capH, 2.5f);
        g.setColour(juce::Colour(0xfffecaca).withAlpha(0.85f));
        g.drawLine(cx - capW * 0.36f, cy, cx + capW * 0.36f, cy, 1.5f);
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool /*shouldDrawButtonAsDown*/) override
    {
        const auto b = button.getLocalBounds().toFloat().reduced(1.0f);
        const bool isOn = button.getToggleState();

        g.setColour(isOn ? juce::Colour(0xff231413) : juce::Colour(0xff14161b));
        g.fillRoundedRectangle(b, 5.0f);
        g.setColour(shouldDrawButtonAsHighlighted ? juce::Colour(0xff6b7280) : juce::Colour(0xff383d48));
        g.drawRoundedRectangle(b, 5.0f, 1.0f);

        // Glowing LED
        const float ledR = 4.2f;
        const float ledX = b.getX() + 10.0f;
        const float ledY = b.getCentreY();
        const juce::Colour onCol = button.findColour(juce::ToggleButton::tickColourId);

        if (isOn)
        {
            g.setColour(onCol.withAlpha(0.35f));
            g.fillEllipse(ledX - 7.5f, ledY - 7.5f, 15.0f, 15.0f);
            g.setColour(onCol);
        }
        else
        {
            g.setColour(juce::Colour(0xff2f343f));
        }
        g.fillEllipse(ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f);
        g.setColour(juce::Colours::black.withAlpha(0.6f));
        g.drawEllipse(ledX - ledR, ledY - ledR, ledR * 2.0f, ledR * 2.0f, 0.8f);

        // Label text
        g.setColour(isOn ? juce::Colours::white : juce::Colour(0xff9ca3af));
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText(button.getButtonText(),
                   static_cast<int>(b.getX() + 18.0f), static_cast<int>(b.getY()),
                   static_cast<int>(b.getWidth() - 22.0f), static_cast<int>(b.getHeight()),
                   juce::Justification::centredLeft, true);
    }
};

class MortonRigAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MortonRigAudioProcessorEditor(MortonRigAudioProcessor&);
    ~MortonRigAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void makeKnob(juce::Slider& s, juce::Label& l, const juce::String& name,
                  int style, juce::Colour labelCol);

    MortonRigAudioProcessor& proc;
    MortonHardwareLookAndFeel hwLnf;

    juce::ComboBox presetBox;
    juce::ComboBox ampModelBox;
    juce::ComboBox odModelBox;

    juce::ToggleButton gateBtn   { "BYPASS" },
                       wahBtn    { "WAH" },
                       odBtn     { "BYPASS" },
                       brightBtn { "PULL BRIGHT" },
                       harmBtn   { "HARMONICS" },
                       eqBtn     { "EQ ON" },
                       cabBtn    { "CAB ON" },
                       phaserBtn { "ON" },
                       scriptBtn { "SCRIPT" },
                       chorusBtn { "ON" },
                       delayBtn  { "ON" },
                       modBtn    { "MOD" };

    juce::Slider gateThresh, gateDecay, wahPos;
    juce::Slider odDrive, odTone, odLevel;
    juce::Slider ampBlend, gain, drive, bass, mid, treble, presence, master;
    juce::Slider eq80, eq240, eq750, eq2200, eq6600;
    juce::Slider micBlend, phaserSpeed, chorusMix, delayTime, delayMix;

    juce::Label lGateT, lGateD, lWah, lOdD, lOdT, lOdL;
    juce::Label lBlend, lGain, lDrive, lBass, lMid, lTreb, lPres, lMast;
    juce::Label lEq80, lEq240, lEq750, lEq2200, lEq6600;
    juce::Label lMic, lPhsS, lChoM, lDlyT, lDlyM;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAtts;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> btnAtts;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAtts;

    float inMeter = 0.0f;
    float outMeter = 0.0f;
    int lastOdModel = -1;
    int lastAmpModel = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MortonRigAudioProcessorEditor)
};
