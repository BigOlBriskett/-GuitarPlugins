#include "PluginEditor.h"

MortonRigAudioProcessorEditor::MortonRigAudioProcessorEditor(MortonRigAudioProcessor& p)
    : AudioProcessorEditor(&p), proc(p)
{
    setLookAndFeel(&hwLnf);
    setSize(1020, 620);

    // Preset selector
    const auto& presets = MortonRig::getFactoryPresets();
    for (int i = 0; i < static_cast<int>(presets.size()); ++i)
        presetBox.addItem(juce::String(presets[static_cast<size_t>(i)].name) + "  (" +
                          juce::String(presets[static_cast<size_t>(i)].tuning) + ")", i + 1);
    presetBox.setSelectedId(proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff0d0e11));
    presetBox.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff424754));
    presetBox.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    presetBox.onChange = [this] { proc.applyPreset(presetBox.getSelectedId() - 1); };
    addAndMakeVisible(presetBox);

    ampModelBox.addItemList({ "MARK IV LEAD", "MARK V CH.3", "DUAL RECTIFIER" }, 1);
    odModelBox.addItemList({ "Maxon OD808", "MXR GT-OD" }, 1);
    for (auto* cb : { &ampModelBox, &odModelBox })
    {
        cb->setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff0e1014));
        cb->setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff4b5563));
        cb->setColour(juce::ComboBox::textColourId, juce::Colours::white);
        addAndMakeVisible(*cb);
    }

    auto attachBtn = [&](juce::ToggleButton& b, const char* id, juce::Colour ledCol) {
        b.setColour(juce::ToggleButton::tickColourId, ledCol);
        addAndMakeVisible(b);
        btnAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts, id, b));
    };

    attachBtn(gateBtn,   "gateOn",        juce::Colour(0xffef4444));
    attachBtn(wahBtn,    "wahOn",         juce::Colour(0xfff59e0b));
    attachBtn(odBtn,     "odOn",          juce::Colour(0xffef4444));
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

    const auto darkInk  = juce::Colour(0xff111827);
    const auto lightInk = juce::Colour(0xffe5e7eb);

    // Pedals
    bindKnob(gateThresh, lGateT, "gateThresh", "THRESH", MortonHardwareLookAndFeel::BossBlack,  darkInk);
    bindKnob(gateDecay,  lGateD, "gateDecay",  "DECAY",  MortonHardwareLookAndFeel::BossBlack,  darkInk);
    bindKnob(wahPos,     lWah,   "wahPos",     "PEDAL",  MortonHardwareLookAndFeel::RackSilver, lightInk);
    bindKnob(odDrive,    lOdD,   "odDrive",    "DRIVE",  MortonHardwareLookAndFeel::PedalCream, lightInk);
    bindKnob(odTone,     lOdT,   "odTone",     "TONE",   MortonHardwareLookAndFeel::PedalCream, lightInk);
    bindKnob(odLevel,    lOdL,   "odLevel",    "LEVEL",  MortonHardwareLookAndFeel::PedalCream, lightInk);

    // Mesa Amp Head
    bindKnob(gain,     lGain,  "gain",     "GAIN",      MortonHardwareLookAndFeel::MesaFluted, lightInk);
    bindKnob(drive,    lDrive, "drive",    "DRIVE",     MortonHardwareLookAndFeel::MesaFluted, lightInk);
    bindKnob(bass,     lBass,  "bass",     "BASS",      MortonHardwareLookAndFeel::MesaFluted, lightInk);
    bindKnob(mid,      lMid,   "mid",      "MID",       MortonHardwareLookAndFeel::MesaFluted, lightInk);
    bindKnob(treble,   lTreb,  "treble",   "TREBLE",    MortonHardwareLookAndFeel::MesaFluted, lightInk);
    bindKnob(presence, lPres,  "presence", "PRESENCE",  MortonHardwareLookAndFeel::MesaFluted, lightInk);
    bindKnob(master,   lMast,  "master",   "MASTER",    MortonHardwareLookAndFeel::MesaFluted, lightInk);
    bindKnob(ampBlend, lBlend, "ampBlend", "BADLNDR",   MortonHardwareLookAndFeel::MesaFluted, juce::Colour(0xfffca5a5));

    // Cab & Post-FX Rack
    bindKnob(micBlend,    lMic,  "micBlend",    "MIC POS", MortonHardwareLookAndFeel::RackSilver, lightInk);
    bindKnob(phaserSpeed, lPhsS, "phaserSpeed", "SPEED",   MortonHardwareLookAndFeel::MxrBlack,   lightInk);
    bindKnob(chorusMix,   lChoM, "chorusMix",   "MIX",     MortonHardwareLookAndFeel::MxrBlack,   lightInk);
    bindKnob(delayTime,   lDlyT, "delayTime",   "DELAY",   MortonHardwareLookAndFeel::MxrBlack,   lightInk);
    bindKnob(delayMix,    lDlyM, "delayMix",    "MIX",     MortonHardwareLookAndFeel::MxrBlack,   lightInk);

    // Mesa 5-Band Graphic EQ
    auto bindEq = [&](juce::Slider& s, juce::Label& l, const char* id, const juce::String& name) {
        s.setSliderStyle(juce::Slider::LinearVertical);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 44, 16);
        s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffd1d5db));
        s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible(s);

        l.setText(name, juce::dontSendNotification);
        l.setJustificationType(juce::Justification::centred);
        l.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        l.setColour(juce::Label::textColourId, juce::Colour(0xffe5e7eb));
        addAndMakeVisible(l);
        sliderAtts.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(proc.apvts, id, s));
    };

    bindEq(eq80,   lEq80,   "eq80",   "80");
    bindEq(eq240,  lEq240,  "eq240",  "240");
    bindEq(eq750,  lEq750,  "eq750",  "750");
    bindEq(eq2200, lEq2200, "eq2200", "2200");
    bindEq(eq6600, lEq6600, "eq6600", "6600");

    startTimerHz(24);
}

MortonRigAudioProcessorEditor::~MortonRigAudioProcessorEditor()
{
    setLookAndFeel(nullptr);
}

void MortonRigAudioProcessorEditor::makeKnob(juce::Slider& s, juce::Label& l, const juce::String& name,
                                             int style, juce::Colour labelCol)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 48, 15);
    s.setColour(juce::Slider::textBoxTextColourId, labelCol.withAlpha(0.9f));
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    s.getProperties().set("knobStyle", style);
    addAndMakeVisible(s);

    l.setText(name, juce::dontSendNotification);
    l.setJustificationType(juce::Justification::centred);
    l.setFont(juce::FontOptions(10.5f, juce::Font::bold));
    l.setColour(juce::Label::textColourId, labelCol);
    addAndMakeVisible(l);
}

void MortonRigAudioProcessorEditor::timerCallback()
{
    inMeter = inMeter * 0.78f + proc.inputPeak.load() * 0.22f;
    outMeter = outMeter * 0.78f + proc.outputPeak.load() * 0.22f;

    const int curOd = static_cast<int>(proc.apvts.getRawParameterValue("odModel")->load());
    const int curAmp = static_cast<int>(proc.apvts.getRawParameterValue("ampModel")->load());
    if (curOd != lastOdModel || curAmp != lastAmpModel)
    {
        lastOdModel = curOd;
        lastAmpModel = curAmp;
        repaint();
    }
    else
    {
        repaint(915, 14, 88, 36);
    }
}

void MortonRigAudioProcessorEditor::paint(juce::Graphics& g)
{
    // Studio rack wood/dark background
    juce::ColourGradient bg(juce::Colour(0xff14161b), 0, 0, juce::Colour(0xff090a0d), 0, static_cast<float>(getHeight()), false);
    g.setGradientFill(bg);
    g.fillAll();

    auto drawScrews = [&](int x, int y, int w, int h, int inset = 9) {
        const float pts[4][2] = {
            { static_cast<float>(x + inset),     static_cast<float>(y + inset) },
            { static_cast<float>(x + w - inset), static_cast<float>(y + inset) },
            { static_cast<float>(x + inset),     static_cast<float>(y + h - inset) },
            { static_cast<float>(x + w - inset), static_cast<float>(y + h - inset) }
        };
        for (const auto& pt : pts)
        {
            g.setColour(juce::Colour(0xff0b0c0e));
            g.fillEllipse(pt[0] - 4.0f, pt[1] - 4.0f, 8.0f, 8.0f);
            g.setColour(juce::Colour(0xff9ca3af));
            g.drawEllipse(pt[0] - 3.5f, pt[1] - 3.5f, 7.0f, 7.0f, 1.0f);
            g.drawLine(pt[0] - 2.3f, pt[1] - 2.0f, pt[0] + 2.3f, pt[1] + 2.0f, 1.0f);
        }
    };

    // ===== TOP HEADER BAR =====
    g.setColour(juce::Colour(0xff1c1f26));
    g.fillRoundedRectangle(14.0f, 10.0f, 992.0f, 46.0f, 6.0f);
    g.setColour(juce::Colour(0xff383e4a));
    g.drawRoundedRectangle(14.0f, 10.0f, 992.0f, 46.0f, 6.0f, 1.0f);
    drawScrews(14, 10, 992, 46, 10);

    g.setColour(juce::Colour(0xffe04832));
    g.setFont(juce::FontOptions(19.0f, juce::Font::bold));
    g.drawText("MORTON RIG", 34, 12, 160, 42, juce::Justification::centredLeft);
    g.setColour(juce::Colour(0xff9ca3af));
    g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    g.drawText("MARK MORTON SIGNATURE SIGNAL CHAIN", 180, 14, 300, 38, juce::Justification::centredLeft);

    // Mini LED meters
    g.setColour(juce::Colour(0xff9ca3af));
    g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
    g.drawText("IN", 896, 16, 22, 12, juce::Justification::centredRight);
    g.drawText("OUT", 896, 33, 22, 12, juce::Justification::centredRight);
    g.setColour(juce::Colour(0xff0b0c10));
    g.fillRect(922, 18, 66, 8);
    g.fillRect(922, 35, 66, 8);
    g.setColour(juce::Colour(0xff22c55e));
    g.fillRect(922, 18, static_cast<int>(juce::jlimit(0.0f, 1.0f, inMeter) * 66.0f), 8);
    g.setColour(juce::Colour(0xffe04832));
    g.fillRect(922, 35, static_cast<int>(juce::jlimit(0.0f, 1.0f, outMeter) * 66.0f), 8);

    // ===== ROW 1: REALISTIC STOMPBOX PEDALBOARD =====
    // Subtle wooden/metal pedalboard strip
    g.setColour(juce::Colour(0xff101114));
    g.fillRoundedRectangle(14.0f, 66.0f, 992.0f, 148.0f, 8.0f);
    g.setColour(juce::Colour(0xff262930));
    g.drawRoundedRectangle(14.0f, 66.0f, 992.0f, 148.0f, 8.0f, 1.0f);

    // Patch cables linking pedals
    g.setColour(juce::Colour(0xff050607));
    g.fillRect(284, 134, 48, 8);
    g.fillRect(512, 134, 52, 8);

    // 1. Boss NS-2 Noise Suppressor (iconic white pedal)
    {
        juce::Rectangle<float> r(34, 78, 250, 124);
        juce::ColourGradient gBoss(juce::Colour(0xfff1f2f4), r.getX(), r.getY(),
                                   juce::Colour(0xffd5d8de), r.getX(), r.getBottom(), false);
        g.setGradientFill(gBoss);
        g.fillRoundedRectangle(r, 9.0f);
        g.setColour(juce::Colour(0xff9ca3af));
        g.drawRoundedRectangle(r, 9.0f, 1.5f);
        // Black footpad strip on right/bottom
        g.setColour(juce::Colour(0xff18191d));
        g.fillRoundedRectangle(r.getX() + 10, r.getBottom() - 28, r.getWidth() - 20, 20, 4.0f);
        g.setColour(juce::Colour(0xff111827));
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText("BOSS  NS-2", 48, 83, 140, 20, juce::Justification::centredLeft);
        g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
        g.setColour(juce::Colour(0xff4b5563));
        g.drawText("NOISE SUPPRESSOR", 48, 179, 140, 14, juce::Justification::centredLeft);
    }

    // 2. Dunlop Cry Baby Wah (black wedge enclosure)
    {
        juce::Rectangle<float> r(332, 78, 180, 124);
        juce::ColourGradient gWah(juce::Colour(0xff23252b), r.getX(), r.getY(),
                                  juce::Colour(0xff121316), r.getX(), r.getBottom(), false);
        g.setGradientFill(gWah);
        g.fillRoundedRectangle(r, 9.0f);
        g.setColour(juce::Colour(0xff3f4450));
        g.drawRoundedRectangle(r, 9.0f, 1.5f);
        drawScrews(332, 78, 180, 124, 8);
        // Rubber tread grip ribs
        g.setColour(juce::Colour(0xff0b0c0e));
        for (int i = 0; i < 4; ++i)
            g.fillRect(348, 176 + i * 5, 148, 3);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
        g.drawText("CRY BABY WAH", 346, 83, 130, 20, juce::Justification::centredLeft);
    }

    // 3. Overdrive Pedal (Green Maxon OD808 OR Amber MXR GT-OD)
    {
        const int odModel = static_cast<int>(proc.apvts.getRawParameterValue("odModel")->load());
        const juce::Colour topCol = (odModel == 0) ? juce::Colour(0xff2e8b57) : juce::Colour(0xffc98518);
        const juce::Colour botCol = (odModel == 0) ? juce::Colour(0xff174d30) : juce::Colour(0xff7f5109);
        juce::Rectangle<float> r(564, 78, 420, 124);
        juce::ColourGradient gOd(topCol, r.getX(), r.getY(), botCol, r.getX(), r.getBottom(), false);
        g.setGradientFill(gOd);
        g.fillRoundedRectangle(r, 9.0f);
        g.setColour(juce::Colours::black.withAlpha(0.65f));
        g.drawRoundedRectangle(r, 9.0f, 2.0f);
        drawScrews(564, 78, 420, 124, 9);

        // Silver stomp footswitch on right side
        g.setColour(juce::Colour(0xff9ca3af));
        g.fillEllipse(918, 122, 34, 34);
        g.setColour(juce::Colour(0xffd1d5db));
        g.fillEllipse(924, 128, 22, 22);
        g.setColour(juce::Colour(0xff1f2937));
        g.drawEllipse(924, 128, 22, 22, 1.0f);

        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(14.5f, juce::Font::bold));
        g.drawText(odModel == 0 ? "MAXON OD-808" : "MXR GT-OD", 584, 83, 180, 20, juce::Justification::centredLeft);
        g.setFont(juce::FontOptions(9.5f, juce::Font::bold));
        g.setColour(juce::Colours::white.withAlpha(0.8f));
        g.drawText(odModel == 0 ? "OVERDRIVE PRO" : "OVERDRIVE", 584, 180, 140, 14, juce::Justification::centredLeft);
    }

    // ===== ROW 2: MESA/BOOGIE AMP HEAD + 5-BAND GRAPHIC EQ =====
    {
        // Outer black tolex shell
        juce::Rectangle<float> shell(14, 226, 992, 224);
        g.setColour(juce::Colour(0xff121316));
        g.fillRoundedRectangle(shell, 10.0f);
        g.setColour(juce::Colour(0xff353942));
        g.drawRoundedRectangle(shell, 10.0f, 2.5f);

        // Top chrome vent grill
        g.setColour(juce::Colour(0xff090a0c));
        g.fillRect(30, 236, 960, 22);
        g.setColour(juce::Colour(0xff2a2e36));
        for (int vx = 40; vx < 982; vx += 14)
            g.fillRect(vx, 239, 8, 16);

        // Brushed dark-aluminum faceplate
        juce::Rectangle<float> face(28, 264, 650, 170);
        juce::ColourGradient gFace(juce::Colour(0xff2d3139), face.getX(), face.getY(),
                                   juce::Colour(0xff17191e), face.getX(), face.getBottom(), false);
        g.setGradientFill(gFace);
        g.fillRoundedRectangle(face, 5.0f);
        g.setColour(juce::Colour(0xff525866));
        g.drawRoundedRectangle(face, 5.0f, 1.5f);
        drawScrews(28, 264, 650, 170, 9);

        // Iconic Mesa Red Jewel Pilot Lamp
        g.setColour(juce::Colour(0xffef4444).withAlpha(0.32f));
        g.fillEllipse(626, 274, 34, 34);
        g.setColour(juce::Colour(0xff7f1d1d));
        g.fillEllipse(632, 280, 22, 22);
        juce::ColourGradient jewel(juce::Colour(0xfffca5a5), 640, 286, juce::Colour(0xffdc2626), 648, 298, true);
        g.setGradientFill(jewel);
        g.fillEllipse(635, 283, 16, 16);

        // Amp Logo Badge
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
        g.drawText("MESA / BOOGIE", 46, 272, 175, 24, juce::Justification::centredLeft);

        g.setColour(juce::Colour(0xff374151));
        g.drawLine(44, 314, 662, 314, 1.0f);

        // Dedicated Recessed 5-Band Graphic EQ Bay
        juce::Rectangle<float> eqBay(692, 264, 300, 170);
        g.setColour(juce::Colour(0xff111216));
        g.fillRoundedRectangle(eqBay, 5.0f);
        g.setColour(juce::Colour(0xff525866));
        g.drawRoundedRectangle(eqBay, 5.0f, 1.5f);

        g.setColour(juce::Colour(0xffe04832));
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText("5-BAND GRAPHIC EQ", 706, 271, 165, 18, juce::Justification::centredLeft);
    }

    // ===== ROW 3: MESA 4x12 V30 CAB + POST-FX RACK =====
    // Mesa 4x12 Cabinet (woven grille)
    {
        juce::Rectangle<float> r(14, 464, 232, 142);
        g.setColour(juce::Colour(0xff141518));
        g.fillRoundedRectangle(r, 8.0f);
        g.setColour(juce::Colour(0xff4b5563));
        g.drawRoundedRectangle(r, 8.0f, 2.0f);

        // Grille cloth texture
        g.setColour(juce::Colour(0xff1d1f24));
        for (int gy = 496; gy < 596; gy += 4)
            g.drawLine(24, static_cast<float>(gy), 236, static_cast<float>(gy), 1.0f);
        g.setColour(juce::Colour(0xffd1d5db));
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText("RECTO 4x12  V30", 26, 471, 120, 18, juce::Justification::centredLeft);
    }

    // MXR EVH Phase 90 (Red with iconic white/black stripes)
    {
        juce::Rectangle<float> r(260, 464, 210, 142);
        g.setColour(juce::Colour(0xffb91c1c));
        g.fillRoundedRectangle(r, 8.0f);
        // Diagonal EVH stripes
        g.saveState();
        juce::Path clip; clip.addRoundedRectangle(r, 8.0f);
        g.reduceClipRegion(clip);
        g.setColour(juce::Colours::white.withAlpha(0.85f));
        g.drawLine(260, 560, 390, 464, 7.0f);
        g.drawLine(360, 606, 470, 520, 5.0f);
        g.setColour(juce::Colours::black.withAlpha(0.85f));
        g.drawLine(275, 588, 435, 464, 4.0f);
        g.restoreState();

        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.drawRoundedRectangle(r, 8.0f, 2.0f);
        drawScrews(260, 464, 210, 142, 8);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawText("EVH PHASE 90", 276, 471, 120, 18, juce::Justification::centredLeft);
    }

    // MXR Stereo Chorus (Metallic Teal/Blue)
    {
        juce::Rectangle<float> r(484, 464, 200, 142);
        juce::ColourGradient gCho(juce::Colour(0xff0f766e), r.getX(), r.getY(),
                                  juce::Colour(0xff134e4a), r.getX(), r.getBottom(), false);
        g.setGradientFill(gCho);
        g.fillRoundedRectangle(r, 8.0f);
        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.drawRoundedRectangle(r, 8.0f, 2.0f);
        drawScrews(484, 464, 200, 142, 8);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText("STEREO CHORUS", 500, 471, 125, 18, juce::Justification::centredLeft);
    }

    // MXR Carbon Copy Deluxe (Metallic Forest Emerald)
    {
        juce::Rectangle<float> r(698, 464, 308, 142);
        juce::ColourGradient gDly(juce::Colour(0xff14532d), r.getX(), r.getY(),
                                  juce::Colour(0xff0b2f19), r.getX(), r.getBottom(), false);
        g.setGradientFill(gDly);
        g.fillRoundedRectangle(r, 8.0f);
        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.drawRoundedRectangle(r, 8.0f, 2.0f);
        drawScrews(698, 464, 308, 142, 8);
        g.setColour(juce::Colours::white);
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawText("CARBON COPY DELUXE", 714, 471, 180, 18, juce::Justification::centredLeft);
    }
}

void MortonRigAudioProcessorEditor::resized()
{
    presetBox.setBounds(486, 18, 396, 30);

    auto placeKnob = [](juce::Slider& s, juce::Label& l, int x, int y, int sz = 68) {
        l.setBounds(x, y, sz, 15);
        s.setBounds(x, y + 14, sz, sz - 2);
    };

    // Row 1: Pedals
    gateBtn.setBounds(190, 82, 82, 22);
    placeKnob(gateThresh, lGateT, 56, 108, 66);
    placeKnob(gateDecay,  lGateD, 156, 108, 66);

    wahBtn.setBounds(438, 82, 62, 22);
    placeKnob(wahPos, lWah, 386, 108, 68);

    odModelBox.setBounds(748, 81, 128, 24);
    odBtn.setBounds(884, 82, 82, 22);
    placeKnob(odDrive, lOdD, 594, 108, 68);
    placeKnob(odTone,  lOdT, 694, 108, 68);
    placeKnob(odLevel, lOdL, 794, 108, 68);

    // Row 2: Mesa Amp Head
    ampModelBox.setBounds(218, 275, 146, 26);
    brightBtn.setBounds(376, 276, 114, 24);
    harmBtn.setBounds(498, 276, 114, 24);

    placeKnob(gain,     lGain,  44,  330, 70);
    placeKnob(drive,    lDrive, 120, 330, 70);
    placeKnob(bass,     lBass,  196, 330, 70);
    placeKnob(mid,      lMid,   272, 330, 70);
    placeKnob(treble,   lTreb,  348, 330, 70);
    placeKnob(presence, lPres,  424, 330, 70);
    placeKnob(master,   lMast,  500, 330, 70);
    placeKnob(ampBlend, lBlend, 582, 330, 70);

    // Row 2 Right: 5-Band EQ
    eqBtn.setBounds(904, 271, 74, 22);
    juce::Slider* eqS[5] = { &eq80, &eq240, &eq750, &eq2200, &eq6600 };
    juce::Label* eqL[5]  = { &lEq80, &lEq240, &lEq750, &lEq2200, &lEq6600 };
    for (int i = 0; i < 5; ++i)
    {
        const int x = 706 + i * 56;
        eqS[i]->setBounds(x, 296, 48, 118);
        eqL[i]->setBounds(x, 413, 48, 15);
    }

    // Row 3: Cab + Post-FX
    cabBtn.setBounds(154, 471, 78, 20);
    placeKnob(micBlend, lMic, 92, 504, 72);

    phaserBtn.setBounds(404, 471, 52, 20);
    placeKnob(phaserSpeed, lPhsS, 286, 504, 72);
    scriptBtn.setBounds(376, 536, 78, 24);

    chorusBtn.setBounds(620, 471, 52, 20);
    placeKnob(chorusMix, lChoM, 548, 504, 72);

    delayBtn.setBounds(936, 471, 54, 20);
    placeKnob(delayTime, lDlyT, 724, 504, 72);
    placeKnob(delayMix,  lDlyM, 816, 504, 72);
    modBtn.setBounds(912, 536, 68, 24);
}
