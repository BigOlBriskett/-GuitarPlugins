#include "PluginEditor.h"

MortonRigAudioProcessorEditor::MortonRigAudioProcessorEditor(MortonRigAudioProcessor& p)
    : AudioProcessorEditor(&p), proc(p)
{
    setLookAndFeel(&neuralLnf);
    setSize(1080, 650);

    // Preset bar
    const auto& presets = MortonRig::getFactoryPresets();
    for (int i = 0; i < static_cast<int>(presets.size()); ++i)
        presetBox.addItem(juce::String(presets[static_cast<size_t>(i)].name) + "  ·  " +
                          juce::String(presets[static_cast<size_t>(i)].tuning), i + 1);
    presetBox.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff0b0c10));
    presetBox.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff2e3440));
    presetBox.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    presetBox.onChange = [this] { proc.applyPreset(presetBox.getSelectedId() - 1); repaint(); };
    addAndMakeVisible(presetBox);

    auto styleNavBtn = [](juce::TextButton& b) {
        b.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff14161c));
        b.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffd1d5db));
    };
    styleNavBtn(prevPresetBtn);
    styleNavBtn(nextPresetBtn);
    prevPresetBtn.onClick = [this] {
        const int n = presetBox.getNumItems();
        const int next = (presetBox.getSelectedId() - 2 + n) % n + 1;
        presetBox.setSelectedId(next);
    };
    nextPresetBtn.onClick = [this] {
        const int n = presetBox.getNumItems();
        const int next = (presetBox.getSelectedId()) % n + 1;
        presetBox.setSelectedId(next);
    };
    addAndMakeVisible(prevPresetBtn);
    addAndMakeVisible(nextPresetBtn);

    // Stage section tabs (Neural DSP Archetype style)
    const char* tabLabels[7] = { "PEDALS", "AMP", "EQ", "CAB", "FX", "TUNER", "METRO" };
    for (int i = 0; i < 7; ++i)
    {
        tabButtons[static_cast<size_t>(i)].setButtonText(tabLabels[i]);
        tabButtons[static_cast<size_t>(i)].onClick = [this, i] { setActiveTab(static_cast<ViewTab>(i)); };
        addAndMakeVisible(tabButtons[static_cast<size_t>(i)]);
    }

    // Combo selectors
    ampModelBox.addItemList({ "MARK IV LEAD", "MARK V CH.3", "DUAL RECTIFIER" }, 1);
    odModelBox.addItemList({ "MAXON OD-808", "MXR GT-OD" }, 1);
    for (auto* cb : { &ampModelBox, &odModelBox })
    {
        cb->setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff0b0c10));
        cb->setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff4b5563));
        cb->setColour(juce::ComboBox::textColourId, juce::Colours::white);
        addAndMakeVisible(*cb);
    }

    // Toggles
    auto attachBtn = [&](juce::ToggleButton& b, const char* id, juce::Colour ledCol) {
        b.setColour(juce::ToggleButton::tickColourId, ledCol);
        addAndMakeVisible(b);
        btnAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, id, b));
    };

    attachBtn(gateBtn,   "gateOn",        juce::Colour(0xff22c55e));
    attachBtn(wahBtn,    "wahOn",         juce::Colour(0xfff59e0b));
    attachBtn(odBtn,     "odOn",          juce::Colour(0xff22c55e));
    attachBtn(brightBtn, "pullBright",    juce::Colour(0xfff59e0b));
    attachBtn(harmBtn,   "harmonicsMode", juce::Colour(0xffef4444));
    attachBtn(eqBtn,     "eqOn",          juce::Colour(0xffef4444));
    attachBtn(cabBtn,    "cabOn",         juce::Colour(0xff22c55e));
    attachBtn(phaserBtn, "phaserOn",      juce::Colour(0xfff59e0b));
    attachBtn(scriptBtn, "phaserScript",  juce::Colour(0xfff59e0b));
    attachBtn(chorusBtn, "chorusOn",      juce::Colour(0xff22c55e));
    attachBtn(delayBtn,  "delayOn",       juce::Colour(0xff22c55e));
    attachBtn(modBtn,    "delayMod",      juce::Colour(0xff38bdf8));

    comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, "ampModel", ampModelBox));
    comboAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts, "odModel", odModelBox));

    auto bindKnob = [&](juce::Slider& s, juce::Label& l, const char* id, const juce::String& name,
                        int style, juce::Colour labelCol) {
        makeKnob(s, l, name, style, labelCol);
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, id, s));
    };

    const auto lightInk = juce::Colour(0xffe5e7eb);
    const auto darkInk  = juce::Colour(0xff111827);

    // Pedals
    bindKnob(gateThresh, lGateT, "gateThresh", "THRESHOLD", NeuralLookAndFeel::BossKnurl,  darkInk);
    bindKnob(gateDecay,  lGateD, "gateDecay",  "DECAY",     NeuralLookAndFeel::BossKnurl,  darkInk);
    bindKnob(wahPos,     lWah,   "wahPos",     "SWEEP",     NeuralLookAndFeel::ChromeCap,  lightInk);
    bindKnob(odDrive,    lOdD,   "odDrive",    "DRIVE",     NeuralLookAndFeel::PedalCream, lightInk);
    bindKnob(odTone,     lOdT,   "odTone",     "TONE",      NeuralLookAndFeel::PedalCream, lightInk);
    bindKnob(odLevel,    lOdL,   "odLevel",    "LEVEL",     NeuralLookAndFeel::PedalCream, lightInk);

    // Amp
    bindKnob(gain,     lGain,  "gain",     "LEAD GAIN",  NeuralLookAndFeel::AmpSkirt, lightInk);
    bindKnob(drive,    lDrive, "drive",    "LEAD DRIVE", NeuralLookAndFeel::AmpSkirt, lightInk);
    bindKnob(bass,     lBass,  "bass",     "BASS",       NeuralLookAndFeel::AmpSkirt, lightInk);
    bindKnob(mid,      lMid,   "mid",      "MID",        NeuralLookAndFeel::AmpSkirt, lightInk);
    bindKnob(treble,   lTreb,  "treble",   "TREBLE",     NeuralLookAndFeel::AmpSkirt, lightInk);
    bindKnob(presence, lPres,  "presence", "PRESENCE",   NeuralLookAndFeel::AmpSkirt, lightInk);
    bindKnob(master,   lMast,  "master",   "MASTER",     NeuralLookAndFeel::AmpSkirt, lightInk);
    bindKnob(ampBlend, lBlend, "ampBlend", "BADLANDER",  NeuralLookAndFeel::BlendRed, juce::Colour(0xfffca5a5));

    // Cab
    bindKnob(micBlend,   lMic,   "micBlend",   "MIC AXIS", NeuralLookAndFeel::ChromeCap, lightInk);
    bindKnob(cabLowCut,  lCabLo, "cabLowCut",  "LOW CUT",  NeuralLookAndFeel::AmpSkirt,  lightInk);
    bindKnob(cabHighCut, lCabHi, "cabHighCut", "HIGH CUT", NeuralLookAndFeel::AmpSkirt,  lightInk);

    // FX Rack
    bindKnob(phaserSpeed,   lPhsS, "phaserSpeed",   "SPEED",    NeuralLookAndFeel::MxrFlute, lightInk);
    bindKnob(chorusRate,    lChoR, "chorusRate",    "RATE",     NeuralLookAndFeel::MxrFlute, lightInk);
    bindKnob(chorusDepth,   lChoD, "chorusDepth",   "DEPTH",    NeuralLookAndFeel::MxrFlute, lightInk);
    bindKnob(chorusMix,     lChoM, "chorusMix",     "MIX",      NeuralLookAndFeel::MxrFlute, lightInk);
    bindKnob(delayTime,     lDlyT, "delayTime",     "TIME MS",  NeuralLookAndFeel::MxrFlute, lightInk);
    bindKnob(delayFeedback, lDlyF, "delayFeedback", "REGEN",    NeuralLookAndFeel::MxrFlute, lightInk);
    bindKnob(delayMix,      lDlyM, "delayMix",      "MIX",      NeuralLookAndFeel::MxrFlute, lightInk);

    // Global I/O in bottom bar
    bindKnob(inputGain,  lInG,  "inputGain",  "IN",  NeuralLookAndFeel::ChromeCap, lightInk);
    bindKnob(outputGain, lOutG, "outputGain", "OUT", NeuralLookAndFeel::BlendRed,  lightInk);

    // 5-Band EQ sliders
    auto bindEq = [&](juce::Slider& s, juce::Label& l, const char* id, const juce::String& name) {
        s.setSliderStyle(juce::Slider::LinearVertical);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 58, 20);
        s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffe5e7eb));
        s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible(s);

        l.setText(name, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        l.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        l.setColour(juce::Label::textColourId, juce::Colour(0xffe5e7eb));
        addAndMakeVisible(l);
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, id, s));
    };

    bindEq(eq80,   lEq80,   "eq80",   "80 Hz");
    bindEq(eq240,  lEq240,  "eq240",  "240 Hz");
    bindEq(eq750,  lEq750,  "eq750",  "750 Hz");
    bindEq(eq2200, lEq2200, "eq2200", "2.2 kHz");
    bindEq(eq6600, lEq6600, "eq6600", "6.6 kHz");

    // Tuner controls
    tunerMuteBtn.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xffe04832));
    tunerMuteBtn.onClick = [this] { proc.tunerMute.store(tunerMuteBtn.getToggleState()); };
    addAndMakeVisible(tunerMuteBtn);

    // Metronome controls
    metroPlayBtn.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xff22c55e));
    metroPlayBtn.onClick = [this] { proc.metroOn.store(metroPlayBtn.getToggleState()); };
    addAndMakeVisible(metroPlayBtn);

    metroBpmSlider.setRange(40.0, 240.0, 1.0);
    metroBpmSlider.setValue(120.0);
    metroBpmSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 20);
    metroBpmSlider.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    metroBpmSlider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    metroBpmSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    metroBpmSlider.getProperties().set("knobStyle", NeuralLookAndFeel::ChromeCap);
    metroBpmSlider.onValueChange = [this] { proc.metroBpm.store(static_cast<float>(metroBpmSlider.getValue())); };
    addAndMakeVisible(metroBpmSlider);
    lMetroBpm.setText("BPM", juce::dontSendNotification);
    lMetroBpm.setJustificationType(juce::Justification::centred);
    lMetroBpm.setColour(juce::Label::textColourId, juce::Colour(0xffe5e7eb));
    addAndMakeVisible(lMetroBpm);

    bpmDownBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1c2029));
    bpmUpBtn.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff1c2029));
    bpmDownBtn.onClick = [this] { metroBpmSlider.setValue(metroBpmSlider.getValue() - 1.0); };
    bpmUpBtn.onClick   = [this] { metroBpmSlider.setValue(metroBpmSlider.getValue() + 1.0); };
    addAndMakeVisible(bpmDownBtn);
    addAndMakeVisible(bpmUpBtn);

    metroVolSlider.setRange(0.0, 1.0, 0.01);
    metroVolSlider.setValue(0.5);
    metroVolSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 58, 18);
    metroVolSlider.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    metroVolSlider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    metroVolSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    metroVolSlider.getProperties().set("knobStyle", NeuralLookAndFeel::AmpSkirt);
    metroVolSlider.onValueChange = [this] { proc.metroVolume.store(static_cast<float>(metroVolSlider.getValue())); };
    addAndMakeVisible(metroVolSlider);
    lMetroVol.setText("CLICK VOL", juce::dontSendNotification);
    lMetroVol.setJustificationType(juce::Justification::centred);
    lMetroVol.setColour(juce::Label::textColourId, juce::Colour(0xffe5e7eb));
    addAndMakeVisible(lMetroVol);

    metroSigBox.addItemList({ "4 / 4", "3 / 4", "6 / 8", "7 / 8" }, 1);
    metroSigBox.setSelectedId(1, juce::dontSendNotification);
    metroSigBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff0b0c10));
    metroSigBox.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff4b5563));
    metroSigBox.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    metroSigBox.onChange = [this] {
        static constexpr int beats[4] = { 4, 3, 6, 7 };
        const int idx = juce::jlimit(0, 3, metroSigBox.getSelectedId() - 1);
        proc.metroBeatsPerBar.store(beats[idx]);
    };
    addAndMakeVisible(metroSigBox);
    lMetroSig.setText("TIME SIG", juce::dontSendNotification);
    lMetroSig.setJustificationType(juce::Justification::centred);
    lMetroSig.setColour(juce::Label::textColourId, juce::Colour(0xffe5e7eb));
    addAndMakeVisible(lMetroSig);

    setActiveTab(TabAmp);
    startTimerHz(30);
}

MortonRigAudioProcessorEditor::~MortonRigAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void MortonRigAudioProcessorEditor::makeKnob(juce::Slider& s, juce::Label& l, const juce::String& name,
                                             int style, juce::Colour labelCol)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 54, 16);
    s.setColour(juce::Slider::textBoxTextColourId, labelCol.withAlpha(0.88f));
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    s.getProperties().set("knobStyle", style);
    addAndMakeVisible(s);

    l.setText(name, juce::dontSendNotification);
    l.setJustificationType(juce::Justification::centred);
    l.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    l.setColour(juce::Label::textColourId, labelCol);
    addAndMakeVisible(l);
}

void MortonRigAudioProcessorEditor::setActiveTab(ViewTab tab)
{
    activeTab = tab;
    proc.tunerActive.store(tab == TabTuner);
    for (int i = 0; i < 7; ++i)
    {
        const bool isActive = (static_cast<int>(tab) == i);
        tabButtons[static_cast<size_t>(i)].setColour(juce::TextButton::buttonColourId,
            isActive ? juce::Colour(0xff241716) : juce::Colour(0xff101216));
        tabButtons[static_cast<size_t>(i)].setColour(juce::TextButton::textColourOffId,
            isActive ? juce::Colours::white : juce::Colour(0xff9ca3af));
    }
    updateComponentVisibility();
    repaint();
}

void MortonRigAudioProcessorEditor::updateComponentVisibility()
{
    auto show = [](std::initializer_list<juce::Component*> comps, bool vis) {
        for (auto* c : comps) c->setVisible(vis);
    };

    show({ &gateBtn, &gateThresh, &lGateT, &gateDecay, &lGateD,
           &wahBtn, &wahPos, &lWah,
           &odModelBox, &odBtn, &odDrive, &lOdD, &odTone, &lOdT, &odLevel, &lOdL }, activeTab == TabPedals);

    show({ &ampModelBox, &brightBtn, &harmBtn,
           &gain, &lGain, &drive, &lDrive, &bass, &lBass, &mid, &lMid,
           &treble, &lTreb, &presence, &lPres, &master, &lMast, &ampBlend, &lBlend }, activeTab == TabAmp);

    show({ &eqBtn, &eq80, &lEq80, &eq240, &lEq240, &eq750, &lEq750,
           &eq2200, &lEq2200, &eq6600, &lEq6600 }, activeTab == TabEQ);

    show({ &cabBtn, &micBlend, &lMic, &cabLowCut, &lCabLo, &cabHighCut, &lCabHi }, activeTab == TabCab);

    show({ &phaserBtn, &scriptBtn, &phaserSpeed, &lPhsS,
           &chorusBtn, &chorusRate, &lChoR, &chorusDepth, &lChoD, &chorusMix, &lChoM,
           &delayBtn, &modBtn, &delayTime, &lDlyT, &delayFeedback, &lDlyF, &delayMix, &lDlyM }, activeTab == TabFX);

    show({ &tunerMuteBtn }, activeTab == TabTuner);

    show({ &metroPlayBtn, &bpmDownBtn, &bpmUpBtn, &metroBpmSlider, &lMetroBpm,
           &metroVolSlider, &lMetroVol, &metroSigBox, &lMetroSig }, activeTab == TabMetro);
}

void MortonRigAudioProcessorEditor::timerCallback()
{
    inMeter = inMeter * 0.78f + proc.inputPeak.load() * 0.22f;
    outMeter = outMeter * 0.78f + proc.outputPeak.load() * 0.22f;
    repaint(0, 586, getWidth(), 64);
    if (activeTab == TabEQ || activeTab == TabCab || activeTab == TabPedals || activeTab == TabTuner || activeTab == TabMetro)
        repaint(24, 92, getWidth() - 48, 480);
}

void MortonRigAudioProcessorEditor::drawScrews(juce::Graphics& g, int x, int y, int w, int h, int inset)
{
    const float pts[4][2] = {
        { static_cast<float>(x + inset),     static_cast<float>(y + inset) },
        { static_cast<float>(x + w - inset), static_cast<float>(y + inset) },
        { static_cast<float>(x + inset),     static_cast<float>(y + h - inset) },
        { static_cast<float>(x + w - inset), static_cast<float>(y + h - inset) }
    };
    for (const auto& pt : pts)
    {
        g.setColour(juce::Colours::black.withAlpha(0.7f));
        g.fillEllipse(pt[0] - 5.0f, pt[1] - 5.0f, 10.0f, 10.0f);
        juce::ColourGradient sg(juce::Colour(0xff9ca3af), pt[0] - 3, pt[1] - 3,
                                juce::Colour(0xff374151), pt[0] + 3, pt[1] + 3, false);
        g.setGradientFill(sg);
        g.fillEllipse(pt[0] - 4.0f, pt[1] - 4.0f, 8.0f, 8.0f);
        g.setColour(juce::Colours::black.withAlpha(0.6f));
        g.drawLine(pt[0] - 2.6f, pt[1] - 2.0f, pt[0] + 2.6f, pt[1] + 2.0f, 1.1f);
    }
}

void MortonRigAudioProcessorEditor::drawEqCurve(juce::Graphics& g, juce::Rectangle<float> area)
{
    const bool eqActive = proc.apvts.getRawParameterValue("eqOn")->load() > 0.5f;
    const float gains[5] = {
        eqActive ? proc.apvts.getRawParameterValue("eq80")->load()   : 0.0f,
        eqActive ? proc.apvts.getRawParameterValue("eq240")->load()  : 0.0f,
        eqActive ? proc.apvts.getRawParameterValue("eq750")->load()  : 0.0f,
        eqActive ? proc.apvts.getRawParameterValue("eq2200")->load() : 0.0f,
        eqActive ? proc.apvts.getRawParameterValue("eq6600")->load() : 0.0f
    };
    const float freqs[5] = { 80.0f, 240.0f, 750.0f, 2200.0f, 6600.0f };

    // Grid lines
    g.setColour(juce::Colours::white.withAlpha(0.06f));
    g.drawHorizontalLine(static_cast<int>(area.getCentreY()), area.getX(), area.getRight());
    g.drawHorizontalLine(static_cast<int>(area.getY() + area.getHeight() * 0.25f), area.getX(), area.getRight());
    g.drawHorizontalLine(static_cast<int>(area.getY() + area.getHeight() * 0.75f), area.getX(), area.getRight());

    juce::Path curve;
    juce::Path fill;
    const int steps = 80;
    for (int i = 0; i <= steps; ++i)
    {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        const float logF = std::log10(35.0f) + t * (std::log10(15000.0f) - std::log10(35.0f));
        const float freq = std::pow(10.0f, logF);
        float db = 0.0f;
        for (int b = 0; b < 5; ++b)
        {
            const float d = std::log2(freq / freqs[b]);
            db += gains[b] * std::exp(-(d * d) / 0.58f);
        }
        const float x = area.getX() + t * area.getWidth();
        const float y = area.getCentreY() - (db / 14.0f) * (area.getHeight() * 0.44f);
        if (i == 0) { curve.startNewSubPath(x, y); fill.startNewSubPath(x, area.getBottom()); fill.lineTo(x, y); }
        else        { curve.lineTo(x, y); fill.lineTo(x, y); }
    }
    fill.lineTo(area.getRight(), area.getBottom());
    fill.closeSubPath();

    juce::ColourGradient grad(juce::Colour(0xffe04832).withAlpha(0.32f), area.getX(), area.getY(),
                              juce::Colour(0xffe04832).withAlpha(0.01f), area.getX(), area.getBottom(), false);
    g.setGradientFill(grad);
    g.fillPath(fill);

    g.setColour(juce::Colour(0xffef4444));
    g.strokePath(curve, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void MortonRigAudioProcessorEditor::paint(juce::Graphics& g)
{
    // Studio dark spotlight background (Neural DSP feel)
    juce::ColourGradient bg(juce::Colour(0xff1c1f27), getWidth() * 0.5f, 80.0f,
                            juce::Colour(0xff08090c), getWidth() * 0.5f, static_cast<float>(getHeight()), true);
    g.setGradientFill(bg);
    g.fillAll();

    // Subtle overhead warm studio light bloom
    juce::ColourGradient spot(juce::Colour(0xffe04832).withAlpha(0.06f), getWidth() * 0.5f, 180.0f,
                              juce::Colours::transparentBlack, getWidth() * 0.5f, 520.0f, true);
    g.setGradientFill(spot);
    g.fillRect(0, 64, getWidth(), 520);

    // ===== TOP GLASS HEADER =====
    g.setColour(juce::Colour(0xff0e1015).withAlpha(0.95f));
    g.fillRect(0, 0, getWidth(), 64);
    g.setColour(juce::Colour(0xff262a34));
    g.drawHorizontalLine(64, 0.0f, static_cast<float>(getWidth()));

    // Wordmark
    g.setColour(juce::Colours::white);
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.drawText("MORTON", 22, 10, 92, 44, juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xffe04832));
    g.drawText("RIG", 112, 10, 50, 44, juce::Justification::centredLeft);

    // Active tab underline glow
    const int tabIdx = static_cast<int>(activeTab);
    const auto tb = tabButtons[static_cast<size_t>(tabIdx)].getBounds().toFloat();
    g.setColour(juce::Colour(0xffe04832));
    g.fillRoundedRectangle(tb.getX() + 10.0f, 58.0f, tb.getWidth() - 20.0f, 3.0f, 1.5f);

    // ===== CENTER STAGE BY ACTIVE TAB =====
    if (activeTab == TabPedals)
    {
        // Wooden/anodized pedalboard rail
        g.setColour(juce::Colour(0xff0f1116));
        g.fillRoundedRectangle(38.0f, 114.0f, 1004.0f, 434.0f, 14.0f);
        g.setColour(juce::Colour(0xff262b36));
        g.drawRoundedRectangle(38.0f, 114.0f, 1004.0f, 434.0f, 14.0f, 1.5f);

        // Patch cables
        g.setColour(juce::Colour(0xff050608));
        g.fillRect(354, 318, 60, 12);
        g.fillRect(634, 318, 62, 12);

        // 1. Boss NS-2 (iconic crisp white stompbox)
        {
            juce::Rectangle<float> r(72, 152, 282, 358);
            g.setColour(juce::Colours::black.withAlpha(0.65f));
            g.fillRoundedRectangle(r.translated(4, 10), 14.0f);
            juce::ColourGradient grad(juce::Colour(0xfff5f6f8), r.getX(), r.getY(),
                                      juce::Colour(0xffcfd3db), r.getX(), r.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(r, 14.0f);
            g.setColour(juce::Colour(0xff9ca3af));
            g.drawRoundedRectangle(r, 14.0f, 2.0f);

            // Recessed black rubber footpad
            g.setColour(juce::Colour(0xff141619));
            g.fillRoundedRectangle(r.getX() + 18, r.getBottom() - 108, r.getWidth() - 36, 86, 8.0f);
            g.setColour(juce::Colour(0xff2a2e38));
            g.drawRoundedRectangle(r.getX() + 18, r.getBottom() - 108, r.getWidth() - 36, 86, 8.0f, 1.0f);

            g.setColour(juce::Colour(0xff111827));
            g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
            g.drawText("BOSS", 94, 174, 120, 26, juce::Justification::centredLeft);
            g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
            g.setColour(juce::Colour(0xff374151));
            g.drawText("NS-2  NOISE SUPPRESSOR", 94, 200, 200, 18, juce::Justification::centredLeft);
        }

        // 2. Dunlop Cry Baby Wah (matte black rocker)
        {
            juce::Rectangle<float> r(414, 152, 220, 358);
            g.setColour(juce::Colours::black.withAlpha(0.65f));
            g.fillRoundedRectangle(r.translated(4, 10), 14.0f);
            juce::ColourGradient grad(juce::Colour(0xff282b33), r.getX(), r.getY(),
                                      juce::Colour(0xff101115), r.getX(), r.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(r, 14.0f);
            g.setColour(juce::Colour(0xff424754));
            g.drawRoundedRectangle(r, 14.0f, 1.8f);
            drawScrews(g, 414, 152, 220, 358, 13);

            // Rubber treadle ribs
            for (int i = 0; i < 6; ++i)
            {
                g.setColour(juce::Colour(0xff0b0c0e));
                g.fillRoundedRectangle(442.0f, static_cast<float>(392 + i * 16), 164.0f, 8.0f, 3.0f);
            }
            g.setColour(juce::Colours::white);
            g.setFont(juce::FontOptions(19.0f, juce::Font::bold));
            g.drawText("CRY BABY", 436, 174, 160, 24, juce::Justification::centredLeft);
            g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
            g.setColour(juce::Colour(0xff9ca3af));
            g.drawText("CUSTOM SHOP WAH", 436, 199, 160, 16, juce::Justification::centredLeft);
        }

        // 3. Maxon OD-808 (green) / MXR GT-OD (gold-amber)
        {
            const int odModel = static_cast<int>(proc.apvts.getRawParameterValue("odModel")->load());
            const juce::Colour topCol = (odModel == 0) ? juce::Colour(0xff2e8f58) : juce::Colour(0xffd48d1a);
            const juce::Colour botCol = (odModel == 0) ? juce::Colour(0xff134529) : juce::Colour(0xff784c08);
            juce::Rectangle<float> r(696, 152, 312, 358);
            g.setColour(juce::Colours::black.withAlpha(0.65f));
            g.fillRoundedRectangle(r.translated(4, 10), 14.0f);
            juce::ColourGradient grad(topCol, r.getX(), r.getY(), botCol, r.getX(), r.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(r, 14.0f);
            g.setColour(juce::Colours::black.withAlpha(0.55f));
            g.drawRoundedRectangle(r, 14.0f, 2.2f);
            drawScrews(g, 696, 152, 312, 358, 13);

            // Chrome stomp footswitch
            g.setColour(juce::Colours::black.withAlpha(0.55f));
            g.fillEllipse(824, 412, 56, 56);
            juce::ColourGradient sw(juce::Colour(0xffe5e7eb), 835, 418, juce::Colour(0xff6b7280), 870, 462, false);
            g.setGradientFill(sw);
            g.fillEllipse(828, 414, 48, 48);
            g.setColour(juce::Colour(0xff1f2937));
            g.drawEllipse(835, 421, 34, 34, 1.5f);

            g.setColour(juce::Colours::white);
            g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
            g.drawText(odModel == 0 ? "MAXON OD-808" : "MXR GT-OD", 718, 174, 220, 26, juce::Justification::centredLeft);
        }
    }
    else if (activeTab == TabAmp)
    {
        // Massive Boutique Mesa/Boogie Head Shell
        juce::Rectangle<float> shell(48, 118, 984, 422);
        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.fillRoundedRectangle(shell.translated(0, 12), 14.0f);

        // Black leatherette / tolex frame
        g.setColour(juce::Colour(0xff131519));
        g.fillRoundedRectangle(shell, 14.0f);
        g.setColour(juce::Colour(0xff3b404d));
        g.drawRoundedRectangle(shell, 14.0f, 3.0f);

        // Large brushed black/silver Mesa front grill
        juce::Rectangle<float> grill(72, 142, 936, 146);
        g.setColour(juce::Colour(0xff0b0c0f));
        g.fillRoundedRectangle(grill, 6.0f);
        g.setColour(juce::Colour(0xff232730));
        for (int gy = 148; gy < 284; gy += 6)
            g.drawHorizontalLine(gy, grill.getX() + 6.0f, grill.getRight() - 6.0f);
        g.setColour(juce::Colour(0xff525866));
        g.drawRoundedRectangle(grill, 6.0f, 1.5f);

        // Classic silver piping & Mesa/Boogie logo plaque centered in grille
        juce::Rectangle<float> plaque(390, 186, 300, 56);
        g.setColour(juce::Colour(0xff14161b));
        g.fillRoundedRectangle(plaque, 4.0f);
        g.setColour(juce::Colour(0xffd1d5db));
        g.drawRoundedRectangle(plaque, 4.0f, 1.8f);
        g.setFont(juce::FontOptions(24.0f, juce::Font::bold));
        g.drawText("MESA / BOOGIE", plaque, juce::Justification::centred);

        // Lower brushed dark-aluminum control chassis
        juce::Rectangle<float> face(72, 304, 936, 212);
        juce::ColourGradient faceGrad(juce::Colour(0xff2b3038), face.getX(), face.getY(),
                                      juce::Colour(0xff14171c), face.getX(), face.getBottom(), false);
        g.setGradientFill(faceGrad);
        g.fillRoundedRectangle(face, 6.0f);
        g.setColour(juce::Colour(0xff5b6270));
        g.drawRoundedRectangle(face, 6.0f, 1.5f);
        drawScrews(g, 72, 304, 936, 212, 12);

        // Glowing Red Jewel Pilot Lamp
        const float jx = 950.0f, jy = 334.0f;
        g.setColour(juce::Colour(0xffef4444).withAlpha(0.35f));
        g.fillEllipse(jx - 22, jy - 22, 44, 44);
        g.setColour(juce::Colour(0xff7f1d1d));
        g.fillEllipse(jx - 13, jy - 13, 26, 26);
        juce::ColourGradient jewel(juce::Colour(0xfffca5a5), jx - 4, jy - 5, juce::Colour(0xffb91c1c), jx + 5, jy + 6, true);
        g.setGradientFill(jewel);
        g.fillEllipse(jx - 9, jy - 9, 18, 18);

        // Subtle divider separating primary amp from Badlander 100 blend
        g.setColour(juce::Colour(0xff4b5563).withAlpha(0.65f));
        g.drawVerticalLine(858, 366.0f, 496.0f);
        g.setColour(juce::Colour(0xfffca5a5));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText("2026 DUAL-AMP BLEND", 864, 366, 134, 16, juce::Justification::centred);
    }
    else if (activeTab == TabEQ)
    {
        juce::Rectangle<float> bay(110, 118, 860, 422);
        g.setColour(juce::Colour(0xff12141a));
        g.fillRoundedRectangle(bay, 14.0f);
        g.setColour(juce::Colour(0xff383e4a));
        g.drawRoundedRectangle(bay, 14.0f, 2.0f);
        drawScrews(g, 110, 118, 860, 422, 14);

        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
        g.drawText("MESA 5-BAND GRAPHIC EQ", 148, 140, 320, 26, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xff9ca3af));
        g.setFont(juce::FontOptions(11.5f));
        g.drawText("Scoop 750 Hz and lift 80 Hz / 6.6 kHz for Mark Morton's signature Ashes of the Wake bite.", 148, 166, 560, 18, juce::Justification::centredLeft);

        // Live EQ Curve window
        juce::Rectangle<float> scope(148, 198, 784, 112);
        g.setColour(juce::Colour(0xff08090c));
        g.fillRoundedRectangle(scope, 8.0f);
        g.setColour(juce::Colour(0xff2a303c));
        g.drawRoundedRectangle(scope, 8.0f, 1.0f);
        drawEqCurve(g, scope.reduced(12.0f, 10.0f));
    }
    else if (activeTab == TabCab)
    {
        juce::Rectangle<float> cab(110, 118, 860, 422);
        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.fillRoundedRectangle(cab.translated(0, 10), 14.0f);
        g.setColour(juce::Colour(0xff14161b));
        g.fillRoundedRectangle(cab, 14.0f);
        g.setColour(juce::Colour(0xff4b5563));
        g.drawRoundedRectangle(cab, 14.0f, 2.5f);

        // Woven speaker grille bay
        juce::Rectangle<float> cloth(144, 152, 460, 354);
        g.setColour(juce::Colour(0xff0c0d10));
        g.fillRoundedRectangle(cloth, 8.0f);

        // Two Celestion Vintage 30 speaker cones subtly visible behind cloth
        for (int s = 0; s < 2; ++s)
        {
            const float sx = (s == 0) ? 268.0f : 480.0f;
            const float sy = 329.0f;
            juce::ColourGradient cone(juce::Colour(0xff2a2d35), sx, sy, juce::Colour(0xff090a0c), sx, sy + 95, true);
            g.setGradientFill(cone);
            g.fillEllipse(sx - 92, sy - 92, 184, 184);
            g.setColour(juce::Colour(0xff1d1f25));
            g.fillEllipse(sx - 28, sy - 28, 56, 56);
        }

        // Woven grille overlay lines
        g.setColour(juce::Colours::black.withAlpha(0.45f));
        for (int gy = 156; gy < 502; gy += 5)
            g.drawHorizontalLine(gy, cloth.getX() + 4, cloth.getRight() - 4);
        g.setColour(juce::Colour(0xff6b7280));
        g.drawRoundedRectangle(cloth, 8.0f, 1.8f);

        // Live sliding SM57 Microphone position indicator
        const float micPos = proc.apvts.getRawParameterValue("micBlend")->load();
        const float micX = 268.0f + micPos * 92.0f;
        g.setColour(juce::Colour(0xffe04832).withAlpha(0.28f));
        g.fillEllipse(micX - 24, 329 - 24, 48, 48);
        g.setColour(juce::Colour(0xffe5e7eb));
        g.fillEllipse(micX - 10, 329 - 10, 20, 20);
        g.setColour(juce::Colour(0xffe04832));
        g.drawEllipse(micX - 12, 329 - 12, 24, 24, 2.0f);

        // Right control panel
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(19.0f, juce::Font::bold));
        g.drawText("RECTO 4x12  V30", 640, 162, 280, 26, juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xff9ca3af));
        g.setFont(juce::FontOptions(11.5f));
        g.drawText("Slide SM57 from center cap to cone edge for warmth vs. bite.", 640, 190, 290, 32, juce::Justification::topLeft);
    }
    else if (activeTab == TabFX)
    {
        // 3 boutique FX rack / pedal units
        // 1. EVH Phase 90
        {
            juce::Rectangle<float> r(56, 150, 250, 360);
            g.setColour(juce::Colour(0xffb91c1c));
            g.fillRoundedRectangle(r, 14.0f);
            g.saveState();
            juce::Path clip; clip.addRoundedRectangle(r, 14.0f);
            g.reduceClipRegion(clip);
            g.setColour(juce::Colours::white.withAlpha(0.88f));
            g.drawLine(56, 390, 290, 150, 14.0f);
            g.drawLine(170, 510, 306, 360, 10.0f);
            g.setColour(juce::Colours::black.withAlpha(0.88f));
            g.drawLine(76, 440, 306, 205, 8.0f);
            g.restoreState();
            g.setColour(juce::Colours::black.withAlpha(0.6f));
            g.drawRoundedRectangle(r, 14.0f, 2.0f);
            drawScrews(g, 56, 150, 250, 360, 13);
            g.setColour(juce::Colours::white);
            g.setFont(juce::FontOptions(18.0f, juce::Font::bold));
            g.drawText("EVH PHASE 90", 78, 174, 200, 24, juce::Justification::centredLeft);
        }

        // 2. MXR Stereo Chorus
        {
            juce::Rectangle<float> r(338, 150, 332, 360);
            juce::ColourGradient grad(juce::Colour(0xff0f766e), r.getX(), r.getY(),
                                      juce::Colour(0xff0b3835), r.getX(), r.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(r, 14.0f);
            g.setColour(juce::Colours::black.withAlpha(0.6f));
            g.drawRoundedRectangle(r, 14.0f, 2.0f);
            drawScrews(g, 338, 150, 332, 360, 13);
            g.setColour(juce::Colours::white);
            g.setFont(juce::FontOptions(18.0f, juce::Font::bold));
            g.drawText("MXR STEREO CHORUS", 360, 174, 240, 24, juce::Justification::centredLeft);
        }

        // 3. MXR Carbon Copy Deluxe
        {
            juce::Rectangle<float> r(702, 150, 322, 360);
            juce::ColourGradient grad(juce::Colour(0xff166534), r.getX(), r.getY(),
                                      juce::Colour(0xff0a2e19), r.getX(), r.getBottom(), false);
            g.setGradientFill(grad);
            g.fillRoundedRectangle(r, 14.0f);
            g.setColour(juce::Colours::black.withAlpha(0.6f));
            g.drawRoundedRectangle(r, 14.0f, 2.0f);
            drawScrews(g, 702, 150, 322, 360, 13);
            g.setColour(juce::Colours::white);
            g.setFont(juce::FontOptions(18.0f, juce::Font::bold));
            g.drawText("CARBON COPY DLX", 724, 174, 240, 24, juce::Justification::centredLeft);
        }
    }

    else if (activeTab == TabTuner)
    {
        juce::Rectangle<float> panel(140, 126, 800, 404);
        g.setColour(juce::Colour(0xff101218));
        g.fillRoundedRectangle(panel, 16.0f);
        g.setColour(juce::Colour(0xff323846));
        g.drawRoundedRectangle(panel, 16.0f, 2.0f);
        drawScrews(g, 140, 126, 800, 404, 14);

        g.setColour(juce::Colour(0xff9ca3af));
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawText("CHROMATIC TUNER  ·  DROP D / DROP C# READY", 140, 150, 800, 20, juce::Justification::centred);

        const float hz = proc.detectedPitchHz.load();
        juce::String noteStr = "--";
        float cents = 0.0f;
        bool hasNote = (hz > 50.0f && hz < 450.0f);
        if (hasNote)
        {
            static const char* noteNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
            const double midi = 69.0 + 12.0 * std::log2(static_cast<double>(hz) / 440.0);
            const int nearest = static_cast<int>(std::round(midi));
            cents = static_cast<float>((midi - static_cast<double>(nearest)) * 100.0);
            const int nIdx = ((nearest % 12) + 12) % 12;
            const int octave = (nearest / 12) - 1;
            noteStr = juce::String(noteNames[nIdx]) + juce::String(octave);
        }

        const bool inTune = hasNote && std::abs(cents) <= 3.5f;
        const juce::Colour tuneCol = inTune ? juce::Colour(0xff22c55e)
                                            : (hasNote && std::abs(cents) <= 12.0f ? juce::Colour(0xfff59e0b) : juce::Colour(0xffe04832));

        g.setColour(hasNote ? tuneCol : juce::Colour(0xff4b5563));
        g.setFont(juce::FontOptions(94.0f, juce::Font::bold));
        g.drawText(noteStr, 140, 184, 800, 108, juce::Justification::centred);

        // Strobe LED bar (-50c to +50c)
        const float barX = 220.0f, barY = 332.0f, barW = 640.0f;
        const int numLeds = 21;
        for (int i = 0; i < numLeds; ++i)
        {
            const float lx = barX + (static_cast<float>(i) / static_cast<float>(numLeds - 1)) * barW;
            const bool center = (i == 10);
            const float ledCents = -50.0f + static_cast<float>(i) * 5.0f;
            const bool lit = hasNote && std::abs(cents - ledCents) < 3.6f;
            g.setColour(lit ? tuneCol : juce::Colour(0xff1e222b));
            const float w = center ? 14.0f : 10.0f;
            const float h = center ? 38.0f : 26.0f;
            g.fillRoundedRectangle(lx - w * 0.5f, barY - h * 0.5f, w, h, 4.0f);
        }

        g.setColour(juce::Colour(0xffd1d5db));
        g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
        if (hasNote)
            g.drawText(juce::String(hz, 1) + " Hz   ·   " + (cents >= 0 ? "+" : "") + juce::String(cents, 1) + " cents",
                       140, 378, 800, 24, juce::Justification::centred);
        else
            g.drawText("Play an open string to tune...", 140, 378, 800, 24, juce::Justification::centred);
    }
    else if (activeTab == TabMetro)
    {
        juce::Rectangle<float> panel(140, 126, 800, 404);
        g.setColour(juce::Colour(0xff101218));
        g.fillRoundedRectangle(panel, 16.0f);
        g.setColour(juce::Colour(0xff323846));
        g.drawRoundedRectangle(panel, 16.0f, 2.0f);
        drawScrews(g, 140, 126, 800, 404, 14);

        g.setColour(juce::Colour(0xff9ca3af));
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawText("PRECISION METRONOME  ·  SAMPLE-ACCURATE PRACTICE CLICK", 140, 150, 800, 20, juce::Justification::centred);

        // Pulsing beat LED strip
        const int beats = juce::jmax(1, proc.metroBeatsPerBar.load());
        const int cur = proc.metroCurrentBeat.load();
        const bool active = proc.metroOn.load();
        const float spacing = 54.0f;
        const float startX = 540.0f - (static_cast<float>(beats - 1) * spacing * 0.5f);
        for (int b = 0; b < beats; ++b)
        {
            const float bx = startX + static_cast<float>(b) * spacing;
            const bool lit = active && (cur == b);
            const juce::Colour col = (b == 0) ? juce::Colour(0xffe04832) : juce::Colour(0xff22c55e);
            if (lit)
            {
                g.setColour(col.withAlpha(0.32f));
                g.fillEllipse(bx - 22, 204 - 22, 44, 44);
            }
            g.setColour(lit ? col : juce::Colour(0xff1e222b));
            g.fillEllipse(bx - 13, 204 - 13, 26, 26);
            g.setColour(juce::Colours::white.withAlpha(lit ? 0.9f : 0.35f));
            g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
            g.drawText(juce::String(b + 1), static_cast<int>(bx - 12), 194, 24, 20, juce::Justification::centred);
        }
    }

    // ===== BOTTOM BAR: METERS & SONG META =====
    g.setColour(juce::Colour(0xff0c0e12));
    g.fillRect(0, 586, getWidth(), 64);
    g.setColour(juce::Colour(0xff252933));
    g.drawHorizontalLine(586, 0.0f, static_cast<float>(getWidth()));

    const auto& presets = MortonRig::getFactoryPresets();
    const int pIdx = juce::jlimit(0, static_cast<int>(presets.size()) - 1, presetBox.getSelectedId() - 1);
    g.setColour(juce::Colour(0xff9ca3af));
    g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
    g.drawText(juce::String(presets[static_cast<size_t>(pIdx)].album) + "   ·   " +
               juce::String(presets[static_cast<size_t>(pIdx)].tuning),
               24, 598, 420, 40, juce::Justification::centredLeft);

    // Sleek Input / Output meters
    auto drawMeter = [&](int x, const char* lbl, float val, juce::Colour col) {
        g.setColour(juce::Colour(0xff9ca3af));
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText(lbl, x, 600, 32, 14, juce::Justification::centredRight);
        g.setColour(juce::Colour(0xff191c24));
        g.fillRoundedRectangle(static_cast<float>(x + 38), 602.0f, 110.0f, 10.0f, 5.0f);
        g.setColour(col);
        g.fillRoundedRectangle(static_cast<float>(x + 38), 602.0f,
                               juce::jlimit(0.0f, 1.0f, val) * 110.0f, 10.0f, 5.0f);
    };
    drawMeter(680, "IN", inMeter, juce::Colour(0xff22c55e));
    g.setColour(juce::Colour(0xff9ca3af));
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("OUT", 680, 618, 32, 14, juce::Justification::centredRight);
    g.setColour(juce::Colour(0xff191c24));
    g.fillRoundedRectangle(718.0f, 620.0f, 110.0f, 10.0f, 5.0f);
    g.setColour(juce::Colour(0xffe04832));
    g.fillRoundedRectangle(718.0f, 620.0f, juce::jlimit(0.0f, 1.0f, outMeter) * 110.0f, 10.0f, 5.0f);
}

void MortonRigAudioProcessorEditor::resized()
{
    // Header tabs
    for (int i = 0; i < 7; ++i)
        tabButtons[static_cast<size_t>(i)].setBounds(170 + i * 72, 15, 68, 34);

    // Preset selector
    prevPresetBtn.setBounds(688, 17, 28, 30);
    presetBox.setBounds(720, 17, 304, 30);
    nextPresetBtn.setBounds(1028, 17, 28, 30);

    auto placeKnob = [](juce::Slider& s, juce::Label& l, int x, int y, int sz) {
        l.setBounds(x, y, sz, 15);
        s.setBounds(x, y + 16, sz, sz + 4);
    };

    // Tab 1: Pedals
    gateBtn.setBounds(238, 174, 92, 26);
    placeKnob(gateThresh, lGateT, 100, 266, 98);
    placeKnob(gateDecay,  lGateD, 224, 266, 98);

    wahBtn.setBounds(522, 174, 90, 26);
    placeKnob(wahPos, lWah, 470, 266, 108);

    odModelBox.setBounds(718, 210, 146, 26);
    odBtn.setBounds(894, 174, 90, 26);
    placeKnob(odDrive, lOdD, 712, 274, 88);
    placeKnob(odTone,  lOdT, 808, 274, 88);
    placeKnob(odLevel, lOdL, 904, 274, 88);

    // Tab 2: Amp Head
    ampModelBox.setBounds(106, 322, 186, 28);
    brightBtn.setBounds(316, 322, 128, 28);
    harmBtn.setBounds(458, 322, 128, 28);

    placeKnob(gain,     lGain,  104, 386, 94);
    placeKnob(drive,    lDrive, 212, 386, 94);
    placeKnob(bass,     lBass,  320, 386, 94);
    placeKnob(mid,      lMid,   428, 386, 94);
    placeKnob(treble,   lTreb,  536, 386, 94);
    placeKnob(presence, lPres,  644, 386, 94);
    placeKnob(master,   lMast,  752, 386, 94);
    placeKnob(ampBlend, lBlend, 882, 386, 98);

    // Tab 3: 5-Band EQ
    eqBtn.setBounds(818, 142, 114, 28);
    juce::Slider* eqS[5] = { &eq80, &eq240, &eq750, &eq2200, &eq6600 };
    juce::Label* eqL[5]  = { &lEq80, &lEq240, &lEq750, &lEq2200, &lEq6600 };
    for (int i = 0; i < 5; ++i)
    {
        const int x = 192 + i * 150;
        eqS[i]->setBounds(x, 326, 96, 174);
        eqL[i]->setBounds(x, 502, 96, 20);
    }

    // Tab 4: Cab
    cabBtn.setBounds(820, 160, 114, 28);
    placeKnob(micBlend,   lMic,   648, 282, 110);
    placeKnob(cabLowCut,  lCabLo, 774, 282, 88);
    placeKnob(cabHighCut, lCabHi, 868, 282, 88);

    // Tab 5: FX Rack
    phaserBtn.setBounds(196, 174, 88, 26);
    scriptBtn.setBounds(106, 444, 150, 28);
    placeKnob(phaserSpeed, lPhsS, 126, 278, 110);

    chorusBtn.setBounds(558, 174, 88, 26);
    placeKnob(chorusRate,  lChoR, 360, 290, 88);
    placeKnob(chorusDepth, lChoD, 460, 290, 88);
    placeKnob(chorusMix,   lChoM, 560, 290, 88);

    delayBtn.setBounds(914, 174, 88, 26);
    modBtn.setBounds(794, 444, 138, 28);
    placeKnob(delayTime,     lDlyT, 720, 290, 88);
    placeKnob(delayFeedback, lDlyF, 820, 290, 88);
    placeKnob(delayMix,      lDlyM, 920, 290, 88);

    // Tab 6: Tuner
    tunerMuteBtn.setBounds(444, 434, 192, 34);

    // Tab 7: Metronome
    metroPlayBtn.setBounds(456, 448, 168, 36);
    bpmDownBtn.setBounds(230, 316, 40, 36);
    placeKnob(metroBpmSlider, lMetroBpm, 282, 262, 128);
    bpmUpBtn.setBounds(422, 316, 40, 36);
    lMetroSig.setBounds(508, 280, 120, 18);
    metroSigBox.setBounds(508, 308, 120, 36);
    placeKnob(metroVolSlider, lMetroVol, 678, 274, 110);

    // Bottom bar I/O mini knobs
    lInG.setBounds(862, 594, 46, 12);  inputGain.setBounds(862, 602, 46, 44);
    lOutG.setBounds(944, 594, 46, 12); outputGain.setBounds(944, 602, 46, 44);
}
