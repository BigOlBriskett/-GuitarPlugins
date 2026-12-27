#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class NeuralLookAndFeel : public juce::LookAndFeel_V4
{
public:
    enum KnobStyle
    {
        AmpSkirt = 0,
        PedalCream,
        BossKnurl,
        MxrFlute,
        ChromeCap,
        BlendRed
    };

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(6.0f);
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const int style = static_cast<int>(slider.getProperties().getWithDefault("knobStyle", AmpSkirt));

        // Ambient recessed track arc (Neural DSP signature detail)
        const float arcR = radius + 4.5f;
        juce::Path bgArc;
        bgArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(juce::Colours::white.withAlpha(0.08f));
        g.strokePath(bgArc, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const juce::Colour accent = (style == BlendRed) ? juce::Colour(0xffe04832)
                                  : (style == ChromeCap) ? juce::Colour(0xff38bdf8)
                                  : juce::Colour(0xfff59e0b);

        juce::Path valArc;
        valArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(accent.withAlpha(0.85f));
        g.strokePath(valArc, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Outer scale ticks
        for (int i = 0; i <= 10; ++i)
        {
            const float a = rotaryStartAngle + (static_cast<float>(i) / 10.0f) * (rotaryEndAngle - rotaryStartAngle);
            const float r0 = arcR + 3.0f;
            const float r1 = arcR + ((i % 5 == 0) ? 7.0f : 4.8f);
            g.setColour(juce::Colours::white.withAlpha((i % 5 == 0) ? 0.50f : 0.22f));
            g.drawLine(cx + std::sin(a) * r0, cy - std::cos(a) * r0,
                       cx + std::sin(a) * r1, cy - std::cos(a) * r1, (i % 5 == 0) ? 1.3f : 0.8f);
        }

        // Deep cast drop shadow
        g.setColour(juce::Colours::black.withAlpha(0.68f));
        g.fillEllipse(cx - radius + 2.0f, cy - radius + 6.0f, radius * 2.0f, radius * 2.0f);
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.fillEllipse(cx - radius + 1.0f, cy - radius + 3.0f, radius * 2.0f, radius * 2.0f);

        // Outer body gradient
        juce::Colour bodyTop = juce::Colour(0xff23252c);
        juce::Colour bodyBot = juce::Colour(0xff0b0c0f);
        juce::Colour capTop  = juce::Colour(0xffd4d8df);
        juce::Colour capBot  = juce::Colour(0xff525866);
        juce::Colour ptrCol  = juce::Colours::white;

        if (style == PedalCream)
        {
            bodyTop = juce::Colour(0xff24262b); bodyBot = juce::Colour(0xff0d0e11);
            capTop  = juce::Colour(0xfff3f4f6); capBot  = juce::Colour(0xff9ca3af);
            ptrCol  = juce::Colour(0xff111827);
        }
        else if (style == BossKnurl)
        {
            bodyTop = juce::Colour(0xff292c33); bodyBot = juce::Colour(0xff101114);
            capTop  = juce::Colour(0xff383c45); capBot  = juce::Colour(0xff16181d);
            ptrCol  = juce::Colours::white;
        }
        else if (style == MxrFlute)
        {
            bodyTop = juce::Colour(0xff202228); bodyBot = juce::Colour(0xff0a0b0d);
            capTop  = juce::Colour(0xff353840); capBot  = juce::Colour(0xff14161a);
            ptrCol  = juce::Colour(0xfffef08a);
        }
        else if (style == ChromeCap)
        {
            bodyTop = juce::Colour(0xff2c3039); bodyBot = juce::Colour(0xff14161b);
            capTop  = juce::Colour(0xffe5e7eb); capBot  = juce::Colour(0xff6b7280);
            ptrCol  = juce::Colour(0xff0ea5e9);
        }
        else if (style == BlendRed)
        {
            bodyTop = juce::Colour(0xff2b1413); bodyBot = juce::Colour(0xff120908);
            capTop  = juce::Colour(0xffef4444); capBot  = juce::Colour(0xff7f1d1d);
            ptrCol  = juce::Colours::white;
        }

        juce::ColourGradient bodyGrad(bodyTop, cx, cy - radius, bodyBot, cx, cy + radius, false);
        g.setGradientFill(bodyGrad);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        // Knurled rim flutes
        const int flutes = (radius > 28.0f) ? 20 : 12;
        for (int i = 0; i < flutes; ++i)
        {
            const float fa = angle + static_cast<float>(i) * juce::MathConstants<float>::twoPi / static_cast<float>(flutes);
            const float fr = radius * 0.89f;
            g.setColour(juce::Colours::white.withAlpha(0.11f));
            g.fillEllipse(cx + std::sin(fa) * fr - 1.1f, cy - std::cos(fa) * fr - 1.1f, 2.2f, 2.2f);
        }

        // Outer metallic bevel ring
        g.setColour(juce::Colours::white.withAlpha(0.14f));
        g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.0f);

        // Inner machined cap
        const float capR = radius * 0.68f;
        juce::ColourGradient capGrad(capTop, cx - capR * 0.55f, cy - capR * 0.65f,
                                     capBot, cx + capR * 0.65f, cy + capR * 0.70f, false);
        g.setGradientFill(capGrad);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        // Specular highlight arc across top-left of cap
        juce::Path specArc;
        specArc.addCentredArc(cx, cy, capR * 0.86f, capR * 0.86f, 0.0f, -1.1f, 0.8f, true);
        g.setColour(juce::Colours::white.withAlpha(0.32f));
        g.strokePath(specArc, juce::PathStrokeType(1.4f));

        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        // Crisp machined pointer needle
        juce::Path ptr;
        const float pw = juce::jmax(2.4f, radius * 0.08f);
        ptr.addRoundedRectangle(-pw * 0.5f, -radius * 0.94f, pw, radius * 0.62f, pw * 0.45f);
        g.setColour(ptrCol);
        g.fillPath(ptr, juce::AffineTransform::rotation(angle).translated(cx, cy));
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float /*minSliderPos*/, float /*maxSliderPos*/,
                          juce::Slider::SliderStyle style, juce::Slider& /*slider*/) override
    {
        if (style != juce::Slider::LinearVertical)
            return;

        const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
        const float top = static_cast<float>(y) + 12.0f;
        const float bot = static_cast<float>(y + height) - 12.0f;

        // Subtle dB tick marks
        for (int i = 0; i <= 8; ++i)
        {
            const float ty = juce::jmap(static_cast<float>(i), 0.0f, 8.0f, top, bot);
            const bool major = (i == 0 || i == 4 || i == 8);
            const float len = major ? 20.0f : 11.0f;
            g.setColour(juce::Colours::white.withAlpha(major ? 0.35f : 0.14f));
            g.drawLine(cx - len, ty, cx + len, ty, (i == 4) ? 1.8f : 0.9f);
        }

        // Recessed brushed fader channel
        g.setColour(juce::Colour(0xff060709));
        g.fillRoundedRectangle(cx - 4.0f, top, 8.0f, bot - top, 4.0f);
        g.setColour(juce::Colour(0xff2d333f));
        g.drawRoundedRectangle(cx - 4.0f, top, 8.0f, bot - top, 4.0f, 1.0f);

        // Glowing fill from 0 dB center to thumb
        const float midY = (top + bot) * 0.5f;
        const float cy = juce::jlimit(top, bot, sliderPos);
        const float fy = juce::jmin(midY, cy);
        const float fh = std::abs(cy - midY);
        if (fh > 1.0f)
        {
            g.setColour(juce::Colour(0xffe04832).withAlpha(0.75f));
            g.fillRoundedRectangle(cx - 2.0f, fy, 4.0f, fh, 2.0f);
        }

        // Boutique beveled fader cap
        const float capW = 38.0f;
        const float capH = 18.0f;
        g.setColour(juce::Colours::black.withAlpha(0.72f));
        g.fillRoundedRectangle(cx - capW * 0.5f + 1.5f, cy - capH * 0.5f + 4.0f, capW, capH, 3.0f);

        juce::ColourGradient capGrad(juce::Colour(0xff3c404a), cx, cy - capH * 0.5f,
                                     juce::Colour(0xff14161b), cx, cy + capH * 0.5f, false);
        g.setGradientFill(capGrad);
        g.fillRoundedRectangle(cx - capW * 0.5f, cy - capH * 0.5f, capW, capH, 3.0f);
        g.setColour(juce::Colours::white.withAlpha(0.22f));
        g.drawRoundedRectangle(cx - capW * 0.5f, cy - capH * 0.5f, capW, capH, 3.0f, 1.0f);

        // Illuminated red center slit
        g.setColour(juce::Colour(0xffef4444).withAlpha(0.4f));
        g.fillRect(cx - capW * 0.36f, cy - 2.5f, capW * 0.72f, 5.0f);
        g.setColour(juce::Colour(0xfffecaca));
        g.drawLine(cx - capW * 0.36f, cy, cx + capW * 0.36f, cy, 1.6f);
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool /*shouldDrawButtonAsDown*/) override
    {
        const auto b = button.getLocalBounds().toFloat().reduced(1.0f);
        const bool isOn = button.getToggleState();
        const juce::Colour onCol = button.findColour(juce::ToggleButton::tickColourId);

        juce::ColourGradient bg(isOn ? juce::Colour(0xff231819) : juce::Colour(0xff15171c), b.getX(), b.getY(),
                                isOn ? juce::Colour(0xff161011) : juce::Colour(0xff0d0f13), b.getX(), b.getBottom(), false);
        g.setGradientFill(bg);
        g.fillRoundedRectangle(b, 6.0f);

        g.setColour(isOn ? onCol.withAlpha(0.55f)
                         : (shouldDrawButtonAsHighlighted ? juce::Colour(0xff6b7280) : juce::Colour(0xff303540)));
        g.drawRoundedRectangle(b, 6.0f, 1.1f);

        // Glowing jewel LED
        const float ledX = b.getX() + 12.0f;
        const float ledY = b.getCentreY();
        if (isOn)
        {
            g.setColour(onCol.withAlpha(0.32f));
            g.fillEllipse(ledX - 8.5f, ledY - 8.5f, 17.0f, 17.0f);
            g.setColour(onCol);
            g.fillEllipse(ledX - 4.0f, ledY - 4.0f, 8.0f, 8.0f);
            g.setColour(juce::Colours::white.withAlpha(0.8f));
            g.fillEllipse(ledX - 1.8f, ledY - 2.3f, 2.5f, 2.5f);
        }
        else
        {
            g.setColour(juce::Colour(0xff2b303a));
            g.fillEllipse(ledX - 4.0f, ledY - 4.0f, 8.0f, 8.0f);
        }

        g.setColour(isOn ? juce::Colours::white : juce::Colour(0xff9ca3af));
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText(button.getButtonText(),
                   static_cast<int>(b.getX() + 21.0f), static_cast<int>(b.getY()),
                   static_cast<int>(b.getWidth() - 25.0f), static_cast<int>(b.getHeight()),
                   juce::Justification::centredLeft, true);
    }
};

class MortonRigAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    enum ViewTab
    {
        TabPedals = 0,
        TabAmp,
        TabEQ,
        TabCab,
        TabFX,
        TabTuner,
        TabMetro
    };

    explicit MortonRigAudioProcessorEditor(MortonRigAudioProcessor&);
    ~MortonRigAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setActiveTab(ViewTab tab);
    void updateComponentVisibility();
    void makeKnob(juce::Slider& s, juce::Label& l, const juce::String& name,
                  int style, juce::Colour labelCol);
    void drawScrews(juce::Graphics& g, int x, int y, int w, int h, int inset = 12);
    void drawEqCurve(juce::Graphics& g, juce::Rectangle<float> area);

    MortonRigAudioProcessor& proc;
    NeuralLookAndFeel neuralLnf;
    ViewTab activeTab = TabAmp;

    // Header navigation & preset controls
    juce::TextButton prevPresetBtn { "<" }, nextPresetBtn { ">" };
    juce::ComboBox presetBox;
    std::array<juce::TextButton, 7> tabButtons;

    // Module selectors
    juce::ComboBox ampModelBox;
    juce::ComboBox odModelBox;

    // Toggles
    juce::ToggleButton gateBtn   { "ACTIVE" },
                       wahBtn    { "ACTIVE" },
                       odBtn     { "ACTIVE" },
                       brightBtn { "PULL BRIGHT" },
                       harmBtn   { "HARMONICS" },
                       eqBtn     { "EQ ACTIVE" },
                       cabBtn    { "CAB ACTIVE" },
                       phaserBtn { "ACTIVE" },
                       scriptBtn { "SCRIPT MODE" },
                       chorusBtn { "ACTIVE" },
                       delayBtn  { "ACTIVE" },
                       modBtn    { "MODULATION" };

    // Sliders
    juce::Slider gateThresh, gateDecay, wahPos;
    juce::Slider odDrive, odTone, odLevel;
    juce::Slider ampBlend, gain, drive, bass, mid, treble, presence, master;
    juce::Slider eq80, eq240, eq750, eq2200, eq6600;
    juce::Slider micBlend, cabLowCut, cabHighCut;
    juce::Slider phaserSpeed, chorusRate, chorusDepth, chorusMix;
    juce::Slider delayTime, delayFeedback, delayMix;
    juce::Slider inputGain, outputGain;

    // Labels
    juce::Label lGateT, lGateD, lWah, lOdD, lOdT, lOdL;
    juce::Label lBlend, lGain, lDrive, lBass, lMid, lTreb, lPres, lMast;
    juce::Label lEq80, lEq240, lEq750, lEq2200, lEq6600;
    juce::Label lMic, lCabLo, lCabHi;
    juce::Label lPhsS, lChoR, lChoD, lChoM, lDlyT, lDlyF, lDlyM;
    juce::Label lInG, lOutG;

    // Tuner UI
    juce::ToggleButton tunerMuteBtn { "MUTE WHILE TUNING" };

    // Metronome UI
    juce::ToggleButton metroPlayBtn { "PLAY CLICK" };
    juce::TextButton bpmDownBtn { "-" }, bpmUpBtn { "+" };
    juce::Slider metroBpmSlider, metroVolSlider;
    juce::ComboBox metroSigBox;
    juce::Label lMetroBpm, lMetroVol, lMetroSig;

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAtts;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> btnAtts;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> comboAtts;

    float inMeter = 0.0f;
    float outMeter = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MortonRigAudioProcessorEditor)
};
