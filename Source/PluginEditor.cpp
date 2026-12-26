#include "PluginEditor.h"

MortonRigAudioProcessorEditor::MortonRigAudioProcessorEditor(MortonRigAudioProcessor& p)
    : AudioProcessorEditor(&p), proc(p)
{
    setSize(980, 560);

    // Preset selector
    const auto& presets = MortonRig::getFactoryPresets();
    for (int i = 0; i < static_cast<int>(presets.size()); ++i)
        presetBox.addItem(juce::String(presets[static_cast<size_t>(i)].name) + " — " + presets[static_cast<size_t>(i)].album, i + 1);
    presetBox.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { proc.applyPreset(presetBox.getSelectedId() - 1); };
    addAndMakeVisible(presetBox);

    ampModelBox.addItemList({ "Mark IV Lead", "Mark V Ch.3", "Dual Rectifier" }, 1);
    odModelBox.addItemList({ "Maxon OD808", "MXR GT-OD" }, 1);
    addAndMakeVisible(ampModelBox);
    addAndMakeVisible(odModelBox);

    auto attachBtn = [&](juce::ToggleButton& b, const char* id) {
        addAndMakeVisible(b);
        b.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xffe04832));
        btnAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, id, b));
    };
    attachBtn(gateBtn, "gateOn");
    attachBtn(odBtn, "odOn");
    attachBtn(eqBtn, "eqOn");
    attachBtn(brightBtn, "pullBright");
    attachBtn(harmBtn, "harmonicsMode");
    attachBtn(cabBtn, "cabOn");
    attachBtn(phaserBtn, "phaserOn");
    attachBtn(chorusBtn, "chorusOn");
    attachBtn(delayBtn, "delayOn");

    comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, "ampModel", ampModelBox));
    comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, "odModel", odModelBox));

    auto bindKnob = [&](juce::Slider& s, juce::Label& l, const char* id, const juce::String& name) {
        makeKnob(s, l, name);
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, id, s));
    };

    bindKnob(gateThresh, lGate, "gateThresh", "THRESH");
    bindKnob(odDrive, lOdD, "odDrive", "OD DRV");
    bindKnob(odTone, lOdT, "odTone", "OD TONE");
    bindKnob(odLevel, lOdL, "odLevel", "OD LVL");

    bindKnob(ampBlend, lBlend, "ampBlend", "BADLNDR");
    bindKnob(gain, lGain, "gain", "GAIN");
    bindKnob(drive, lDrive, "drive", "DRIVE");
    bindKnob(bass, lBass, "bass", "BASS");
    bindKnob(mid, lMid, "mid", "MID");
    bindKnob(treble, lTreb, "treble", "TREBLE");
    bindKnob(presence, lPres, "presence", "PRES");
    bindKnob(master, lMast, "master", "MASTER");

    bindKnob(micBlend, lMic, "micBlend", "MIC BLND");
    bindKnob(phaserSpeed, lPhsS, "phaserSpeed", "PHS SPD");
    bindKnob(chorusMix, lChoM, "chorusMix", "CHO MIX");
    bindKnob(delayTime, lDlyT, "delayTime", "DLY MS");
    bindKnob(delayMix, lDlyM, "delayMix", "DLY MIX");

    auto bindEqSlider = [&](juce::Slider& s, juce::Label& l, const char* id, const juce::String& name) {
        s.setSliderStyle(juce::Slider::LinearVertical);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 44, 16);
        s.setColour(juce::Slider::thumbColourId, juce::Colour(0xffe04832));
        s.setColour(juce::Slider::trackColourId, juce::Colour(0xff38383f));
        addAndMakeVisible(s);
        l.setText(name, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        l.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
        addAndMakeVisible(l);
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, id, s));
    };

    bindEqSlider(eq80, lEq80, "eq80", "80");
    bindEqSlider(eq240, lEq240, "eq240", "240");
    bindEqSlider(eq750, lEq750, "eq750", "750");
    bindEqSlider(eq2200, lEq2200, "eq2200", "2.2K");
    bindEqSlider(eq6600, lEq6600, "eq6600", "6.6K");

    startTimerHz(24);
}

void MortonRigAudioProcessorEditor::makeKnob(juce::Slider& s, juce::Label& l, const juce::String& name)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 52, 16);
    s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffe04832));
    s.setColour(juce::Slider::thumbColourId, juce::Colours::white);
    addAndMakeVisible(s);

    l.setText(name, juce::dontSendNotification);
    l.setJustificationType(juce::Justification::centred);
    l.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    l.setColour(juce::Label::textColourId, juce::Colour(0xffc9cbd1));
    addAndMakeVisible(l);
}

void MortonRigAudioProcessorEditor::timerCallback()
{
    inMeter = inMeter * 0.78f + proc.inputPeak.load() * 0.22f;
    outMeter = outMeter * 0.78f + proc.outputPeak.load() * 0.22f;
    repaint(900, 14, 64, 34);
}

void MortonRigAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff111215));

    // Header
    g.setColour(juce::Colour(0xff1b1d22));
    g.fillRoundedRectangle(14, 10, 952, 46, 8.0f);
    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.drawText("MORTON RIG  |  MARK MORTON SIGNAL CHAIN", 28, 12, 440, 42, juce::Justification::centredLeft);

    // Input / Output mini meters
    g.setColour(juce::Colour(0xff2a2d35));
    g.fillRect(904, 18, 52, 8);
    g.fillRect(904, 34, 52, 8);
    g.setColour(juce::Colour(0xff22c55e));
    g.fillRect(904, 18, static_cast<int>(juce::jlimit(0.0f, 1.0f, inMeter) * 52.0f), 8);
    g.setColour(juce::Colour(0xffe04832));
    g.fillRect(904, 34, static_cast<int>(juce::jlimit(0.0f, 1.0f, outMeter) * 52.0f), 8);

    // Section cards
    auto drawPanel = [&](int x, int y, int w, int h, const juce::String& title) {
        g.setColour(juce::Colour(0xff181a1f));
        g.fillRoundedRectangle(static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h), 8.0f);
        g.setColour(juce::Colour(0xff2c3038));
        g.drawRoundedRectangle(static_cast<float>(x), static_cast<float>(y), static_cast<float>(w), static_cast<float>(h), 8.0f, 1.0f);
        g.setColour(juce::Colour(0xffe04832));
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText(title, x + 12, y + 8, w - 24, 18, juce::Justification::centredLeft);
    };

    drawPanel(14, 68, 952, 130, "1. FRONT-END PEDALS  (BOSS NS-2 GATE  ->  MAXON OD808 / MXR GT-OD)");
    drawPanel(14, 210, 620, 198, "2. MESA/BOOGIE AMP HEAD  (MARK IV / MARK V / DUAL REC  +  BADLANDER 100 BLEND)");
    drawPanel(648, 210, 318, 198, "3. MESA 5-BAND GRAPHIC EQ");
    drawPanel(14, 420, 952, 126, "4. MESA 4x12 V30 CAB  &  POST-FX RACK  (PHASE 90  ->  STEREO CHORUS  ->  CARBON COPY)");
}

void MortonRigAudioProcessorEditor::resized()
{
    presetBox.setBounds(480, 18, 405, 30);

    // Row 1: Gate + OD
    gateBtn.setBounds(28, 96, 110, 26);
    lGate.setBounds(28, 124, 72, 16); gateThresh.setBounds(28, 138, 72, 56);

    odBtn.setBounds(220, 96, 120, 26);
    odModelBox.setBounds(350, 96, 145, 26);
    auto placeKnob = [](juce::Slider& s, juce::Label& l, int x, int y) {
        l.setBounds(x, y, 72, 16);
        s.setBounds(x, y + 14, 72, 58);
    };
    placeKnob(odDrive, lOdD, 520, 116);
    placeKnob(odTone, lOdT, 610, 116);
    placeKnob(odLevel, lOdL, 700, 116);

    // Row 2: Amp
    ampModelBox.setBounds(28, 238, 155, 26);
    brightBtn.setBounds(200, 238, 115, 26);
    harmBtn.setBounds(325, 238, 115, 26);

    placeKnob(gain, lGain, 28, 290);
    placeKnob(drive, lDrive, 102, 290);
    placeKnob(bass, lBass, 176, 290);
    placeKnob(mid, lMid, 250, 290);
    placeKnob(treble, lTreb, 324, 290);
    placeKnob(presence, lPres, 398, 290);
    placeKnob(master, lMast, 472, 290);
    placeKnob(ampBlend, lBlend, 546, 290);

    // Row 2 Right: 5-Band EQ
    eqBtn.setBounds(838, 214, 110, 24);
    juce::Slider* eqS[5] = { &eq80, &eq240, &eq750, &eq2200, &eq6600 };
    juce::Label* eqL[5] = { &lEq80, &lEq240, &lEq750, &lEq2200, &lEq6600 };
    for (int i = 0; i < 5; ++i)
    {
        const int x = 668 + i * 58;
        eqS[i]->setBounds(x, 246, 48, 134);
        eqL[i]->setBounds(x, 382, 48, 16);
    }

    // Row 3: Cab + Post-FX Rack
    cabBtn.setBounds(28, 448, 105, 24);
    placeKnob(micBlend, lMic, 140, 458);

    phaserBtn.setBounds(265, 448, 105, 24);
    placeKnob(phaserSpeed, lPhsS, 375, 458);

    chorusBtn.setBounds(490, 448, 95, 24);
    placeKnob(chorusMix, lChoM, 590, 458);

    delayBtn.setBounds(700, 448, 120, 24);
    placeKnob(delayTime, lDlyT, 818, 458);
    placeKnob(delayMix, lDlyM, 888, 458);
}
