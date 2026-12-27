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

