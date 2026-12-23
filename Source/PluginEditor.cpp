#include "PluginEditor.h"
#include "dsp/fx/FxUtil.h"
#include "BinaryData.h"

using namespace libella;
using namespace libella::gui;

namespace
{
constexpr float kStartAngle = juce::MathConstants<float>::pi * (7.0f / 6.0f);  // 210 deg = -150
constexpr float kEndAngle   = juce::MathConstants<float>::pi * (17.0f / 6.0f); // 510 deg = +150
const float kScales[] = { 0.5f, 0.75f, 1.0f, 1.25f, 1.5f };

int paramIndexOf (const char* id)
{
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (juce::String (kParams[i].id) == id) return i;
    return -1;
}
bool isKnobKind (Kind k) { return k != Kind::Switch; }

void styleTab (juce::TextButton& b)
{
    b.setClickingTogglesState (false);
    b.setColour (juce::TextButton::buttonColourId, col (0xff1b1c1f));
    b.setColour (juce::TextButton::buttonOnColourId, col (0xff26282b));
    b.setColour (juce::TextButton::textColourOffId, col (kColTextDim));
    b.setColour (juce::TextButton::textColourOnId, col (kColAccent));
    b.setColour (juce::ComboBox::outlineColourId, col (kColLine));
}
} // namespace

//==============================================================================
LibellaPanel::LibellaPanel (LibellaProcessor& p) : proc (p)
{
    setSize (kBaseW, kBaseH);
    setLookAndFeel (&lnf);
    logo = juce::ImageCache::getFromMemory (BinaryData::fiftyone3_logo_160_png, BinaryData::fiftyone3_logo_160_pngSize);

    for (const auto& c : kControls) addControl (c, 0);
    for (const auto& c : kFxControls) addControl (c, 1);
    for (const auto& c : kSetupControls) addControl (c, 2);

    // ---- programmer
    for (auto* b : { &prevButton, &nextButton }) addAndMakeVisible (*b);
    prevButton.onClick = [this] { stepProgram (-1); };
    nextButton.onClick = [this] { stepProgram (+1); };

    programDisplay.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 15.0f, juce::Font::plain)));
    programDisplay.setColour (juce::Label::textColourId, col (kColAccent));
    programDisplay.setColour (juce::Label::backgroundColourId, col (0xff111214));
    programDisplay.setColour (juce::Label::outlineColourId, col (kColLine));
    programDisplay.setBorderSize ({ 0, 14, 0, 8 });
    programDisplay.setTooltip ("Click to choose a preset");
    programDisplay.addMouseListener (this, false);
    addAndMakeVisible (programDisplay);

    // ---- page tabs
    for (auto* t : { &synthTab, &fxTab, &setupTab }) { styleTab (*t); addAndMakeVisible (*t); }
    synthTab.onClick = [this] { setPage (0); };
    fxTab.onClick = [this] { setPage (1); };
    setupTab.onClick = [this] { setPage (2); };

    // ---- user presets
    styleTab (saveButton);
    saveButton.setTooltip ("Save the current sound as a user preset");
    saveButton.onClick = [this] { showSaveDialog(); };
    addAndMakeVisible (saveButton);
    for (auto* b : { &savePresetButton, &openFolderButton }) { styleTab (*b); addChildComponent (*b); }
    savePresetButton.onClick = [this] { showSaveDialog(); };
    openFolderButton.onClick = []
    {
        auto folder = LibellaProcessor::userPresetFolder();
        folder.createDirectory();
        folder.revealToUser();
    };

    // ---- size

    sizeBox.addItemList ({ "50 %", "75 %", "100 %", "125 %", "150 %" }, 1);
    sizeBox.setSelectedItemIndex (2, juce::dontSendNotification);
    sizeBox.onChange = [this]
    {
        if (onScaleChosen) onScaleChosen (kScales[juce::jlimit (0, 4, sizeBox.getSelectedItemIndex())]);
    };
    addAndMakeVisible (sizeBox);

    setPage ((int) proc.apvts.state.getProperty ("uiPage", 0));
    refreshDisplay();
    startTimerHz (10);
}

LibellaPanel::~LibellaPanel()
{
    stopTimer();
    programDisplay.removeMouseListener (this);
    setLookAndFeel (nullptr);
}

void LibellaPanel::addControl (const Control& c, int pageIndex)
{
    auto* param = proc.apvts.getParameter (c.paramId);
    jassert (param != nullptr);
    if (param == nullptr) return;

    Item item;
    item.def = &c;
    item.page = pageIndex;
    item.paramIndex = paramIndexOf (c.paramId);
    const int pIndex = item.paramIndex;

    if (c.kind == Kind::Switch)
    {
        auto sw = std::make_unique<LearnSwitch>();
        sw->setBounds (juce::Rectangle<int> (34, 44).withCentre ({ (int) c.x, (int) c.y }));
        sw->setTooltip (param->getName (64));
        sw->onRightClick = [this, pIndex] { showLearnMenu (pIndex); };
        addChildComponent (*sw);
        buttonAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, c.paramId, *sw));
        sw->onClick = [this] { repaint(); };       // SYNC switches change the time readouts
        item.comp = sw.get();
        switches.push_back (std::move (sw));
    }
    else
    {
        auto s = std::make_unique<LearnSlider>();
        s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s->setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
        s->setRotaryParameters (kStartAngle, kEndAngle, true);
        s->setPopupDisplayEnabled (true, true, this);
        s->setMouseDragSensitivity (220);
        s->getProperties().set ("silver", c.kind == Kind::SilverKnob);
        const int size = (int) (2.0f * kKnobR + 12.0f);
        s->setBounds (juce::Rectangle<int> (size, size).withCentre ({ (int) c.x, (int) c.y }));
        s->setTooltip (param->getName (64));
        s->onRightClick = [this, pIndex] { showLearnMenu (pIndex); };
        addChildComponent (*s);
        sliderAtt.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, c.paramId, *s));
        s->setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        if (c.kind == Kind::StepKnob || c.kind == Kind::FxChoice || c.kind == Kind::TimeKnob)
            s->onValueChange = [this] { repaint(); };
        item.comp = s.get();
        sliders.push_back (std::move (s));
    }
    items.push_back (item);
}

void LibellaPanel::setPage (int p)
{
    page = juce::jlimit (0, 2, p);
    proc.apvts.state.setProperty ("uiPage", page, nullptr);
    for (auto& it : items) it.comp->setVisible (it.page == page);
    synthTab.setToggleState (page == 0, juce::dontSendNotification);
    fxTab.setToggleState (page == 1, juce::dontSendNotification);
    setupTab.setToggleState (page == 2, juce::dontSendNotification);
    savePresetButton.setVisible (page == 2);
    openFolderButton.setVisible (page == 2);
    repaint();
}

void LibellaPanel::resized()
{
    auto place = [] (juce::Component& c, const Box& b) { c.setBounds ((int) b.x, (int) b.y, (int) b.w, (int) b.h); };
    place (prevButton, kPrevBtn);
    place (programDisplay, kDisplay);
    place (nextButton, kNextBtn);
    place (saveButton, kSaveBtn);
    place (synthTab, kTabSynth);
    place (fxTab, kTabFx);
    place (setupTab, kTabSetup);
    place (sizeBox, kSizeBox);
    place (savePresetButton, kSavePresetBtn);
    place (openFolderButton, kOpenFolderBtn);
}

void LibellaPanel::timerCallback()
{
    const int cur = proc.getCurrentProgram();
    const int learn = proc.learningParam();
    const int presetCount = proc.presetChangeCount.load();
    if (cur != shownProgram || learn != shownLearn || presetCount != shownPresetCount) refreshDisplay();

    const double bpm = proc.currentBpm.load();
    const int src = proc.tempoSource.load();
    if (page >= 1 && (std::abs (bpm - shownBpm) > 0.05 || src != shownTempoSrc))
    {
        shownBpm = bpm; shownTempoSrc = src;
        repaint();
    }
}

void LibellaPanel::refreshDisplay()
{
    shownProgram = proc.getCurrentProgram();
    shownLearn = proc.learningParam();
    shownPresetCount = proc.presetChangeCount.load();
    if (shownLearn >= 0)
    {
        programDisplay.setText ("MIDI LEARN: " + juce::String (kParams[shownLearn].name) + "  -  move a controller", juce::dontSendNotification);
        programDisplay.setColour (juce::Label::outlineColourId, col (kColAccent));
    }
    else
    {
        programDisplay.setText (proc.presetDisplayName(), juce::dontSendNotification);
        programDisplay.setColour (juce::Label::outlineColourId, col (kColLine));
    }
    repaint();
}

void LibellaPanel::stepProgram (int delta)
{
    const int n = proc.getNumPrograms();
    proc.setCurrentProgram ((proc.getCurrentProgram() + delta + n) % n);
    proc.updateHostDisplay();
    refreshDisplay();
}

void LibellaPanel::showProgramMenu()
{
    if (proc.learningParam() >= 0) { proc.cancelLearn(); refreshDisplay(); return; }

    juce::PopupMenu menu, libMenu, f1, f2, f3, other, user;
    for (int i = 0; i < proc.getNumPrograms(); ++i)
    {
        const auto name = proc.getProgramName (i);
        const bool ticked = i == proc.getCurrentProgram();
        auto& target = name.startsWith ("F1 ") ? f1 : name.startsWith ("F2 ") ? f2 : name.startsWith ("F3 ") ? f3
                     : name.startsWith ("Libella") ? libMenu : other;
        target.addItem (i + 1, name, true, ticked);
    }
    const auto userFiles = proc.userPresetFiles();
    for (int i = 0; i < userFiles.size(); ++i) user.addItem (10000 + i, userFiles[i].getFileNameWithoutExtension());
    if (userFiles.isEmpty()) user.addItem (-1, "(no user presets yet)", false);
    user.addSeparator();
    user.addItem (9001, "Save current sound...");
    user.addItem (9002, "Open preset folder");

    menu.addSubMenu ("Libella", libMenu);
    menu.addSubMenu ("User presets", user);
    menu.addSubMenu ("File 1 - original factory programs", f1);
    menu.addSubMenu ("File 2 - interpretations", f2);
    menu.addSubMenu ("File 3 - interpretations", f3);
    menu.addSubMenu ("Other", other);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&programDisplay),
                        [this, userFiles] (int result)
                        {
                            if (result >= 10000 && result - 10000 < userFiles.size())
                                proc.loadUserPreset (userFiles[result - 10000]);
                            else if (result == 9001)
                                showSaveDialog();
                            else if (result == 9002)
                            {
                                auto folder = LibellaProcessor::userPresetFolder();
                                folder.createDirectory();
                                folder.revealToUser();
                            }
                            else if (result > 0 && result <= proc.getNumPrograms())
                            {
                                proc.setCurrentProgram (result - 1);
                                proc.updateHostDisplay();
                            }
                            refreshDisplay();
                        });
}

void LibellaPanel::showSaveDialog()
{
    auto* w = new juce::AlertWindow ("Save preset", "Name of the new user preset:", juce::MessageBoxIconType::NoIcon, this);
    auto current = proc.presetDisplayName().fromFirstOccurrenceOf ("  ", false, false);
    w->addTextEditor ("name", current.isNotEmpty() ? current + " copy" : "My preset");
    w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<LibellaPanel> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int result)
    {
        if (result != 1 || safe == nullptr) return;
        const auto name = w->getTextEditorContents ("name").trim();
        if (name.isEmpty()) return;
        if (! safe->proc.saveUserPreset (name))
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Save preset",
                                                    "Could not write the preset file in\n" + LibellaProcessor::userPresetFolder().getFullPathName());
        safe->refreshDisplay();
    }), true);
}

void LibellaPanel::showLearnMenu (int paramIndex)
{
    if (paramIndex < 0) return;
    const int cc = proc.ccForParam (paramIndex);
    juce::PopupMenu m;
    m.addSectionHeader (kParams[paramIndex].name);
    m.addItem (1, "MIDI Learn");
    m.addItem (2, cc >= 0 ? "Clear MIDI Learn (CC " + juce::String (cc) + ")" : "Clear MIDI Learn", cc >= 0);
    if (proc.learningParam() >= 0) m.addItem (3, "Cancel MIDI Learn");
    m.showMenuAsync (juce::PopupMenu::Options(), [this, paramIndex] (int r)
    {
        if (r == 1) proc.startLearn (paramIndex);
        if (r == 2) proc.clearLearn (paramIndex);
        if (r == 3) proc.cancelLearn();
        refreshDisplay();
    });
}

juce::String LibellaPanel::valueText (const Control& c) const
{
    auto* param = proc.apvts.getParameter (c.paramId);
    if (param == nullptr) return {};
    const float v = proc.apvts.getRawParameterValue (c.paramId)->load();
    if (c.kind == Kind::StepKnob)
    {
        const auto range = proc.apvts.getParameterRange (c.paramId);
        const int iv = (int) std::round (v);
        return range.start < 0 ? (iv > 0 ? "+" : "") + juce::String (iv) : juce::String (iv);
    }
    if (c.kind == Kind::FxChoice) return param->getCurrentValueAsText();
    const juce::String id (c.paramId);
    if (id.startsWith ("scale_"))
    {
        const int cents = juce::roundToInt (v);
        return (cents > 0 ? "+" : "") + juce::String (cents) + " c";
    }
    if (id == "tempo") return juce::String (juce::roundToInt (v)) + " BPM";
    if (c.kind == Kind::TimeKnob)
        for (const auto& t : kTimeLinks)
            if (juce::String (t.timeId) == c.paramId)
            {
                if (proc.apvts.getRawParameterValue (t.syncId)->load() > 0.5f)
                    return fx::kDivisions[fx::divisionIndex (v)].name;
                const float k = v * 0.1f;
                const float ms = t.squareLaw ? t.msHi * k * k : t.msLo * std::pow (t.msHi / t.msLo, k);
                return juce::String (juce::roundToInt (ms)) + " ms";
            }
    return {};
}

void LibellaPanel::paint (juce::Graphics& g)
{
    // background + walnut cheeks
    g.setGradientFill (juce::ColourGradient (col (0xff303236), 0, 0, col (kColBackground), 0, (float) kBaseH, false));
    g.fillAll();
    for (float x : { 0.0f, (float) kBaseW - 12.0f })
    {
        juce::ColourGradient wood (col (kColWood1), x, 0, col (kColWood1), x + 12, 0, false);
        wood.addColour (0.5, col (kColWood2));
        g.setGradientFill (wood);
        g.fillRect (x, 0.0f, 12.0f, (float) kBaseH);
    }

    // header: fiftyONE3 logo, then the wordmark
    drawLogo (g);
    g.setColour (col (kColText));
    g.setFont (panelFont (26.0f, true, 0.27f));
    g.drawText ("LIBELLA", (int) kWordmarkX, 14, 200, 34, juce::Justification::centredLeft);
    g.setColour (col (kColTextDim));
    g.setFont (panelFont (10.0f, false, 0.25f));
    g.drawText ("POLYPHONIC SYNTHESIZER", (int) kSubtitleX, 14, 220, 34, juce::Justification::centredLeft);
    g.setFont (panelFont (9.5f, false, 0.15f));
    g.drawText ("SIZE", (int) kSizeBox.x - 48, 16, 48, 30, juce::Justification::centredLeft);

    // sections
    auto drawSection = [&g] (const Section& s)
    {
        const juce::Rectangle<float> r (s.x, s.y, s.w, s.h);
        g.setColour (col (s.libella ? kColSectionLib : kColSection));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (col (kColLine));
        g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
        g.setColour (col (s.libella ? kColLibella : kColText));
        g.setFont (panelFont (10.5f, true, 0.2f));
        g.drawText (s.title, (int) s.x + 14, (int) s.y + 10, (int) s.w - 28, 16, juce::Justification::centredLeft);
    };
    if (page == 0)      for (const auto& s : kSections) drawSection (s);
    else if (page == 1) for (const auto& s : kFxSections) drawSection (s);
    else                for (const auto& s : kSetupSections) drawSection (s);

    // labels, scales, value readouts
    for (const auto& it : items)
    {
        if (it.page != page) continue;
        const auto& c = *it.def;
        const bool learning = it.paramIndex == proc.learningParam();
        g.setColour (learning ? col (kColAccent) : col (kColTextDim));
        g.setFont (panelFont (8.8f, false, c.kind == Kind::Switch ? 0.03f : 0.07f));
        g.drawText (c.label, (int) c.x - 40, (int) c.y + 41, 80, 12, juce::Justification::centred);
        if (! isKnobKind (c.kind)) continue;

        int steps = 11;
        if (c.kind == Kind::StepKnob || c.kind == Kind::FxChoice)
        {
            const auto range = proc.apvts.getParameterRange (c.paramId);
            const int span = (int) (range.end - range.start);
            steps = span <= 16 ? span + 1 : 9;
        }
        g.setColour (col (kColTextDim));
        for (int i = 0; i < steps; ++i)
        {
            const float a = kStartAngle + (kEndAngle - kStartAngle) * (float) i / (float) (steps - 1);
            const float r = kKnobR + 8.0f;
            const float d = (i == 0 || i == steps - 1) ? 3.4f : 2.4f;
            g.fillEllipse (c.x + r * std::sin (a) - d / 2, c.y - r * std::cos (a) - d / 2, d, d);
        }
        if ((c.kind == Kind::Knob || c.kind == Kind::SilverKnob) && juce::String (c.paramId) != "master_tune")
        {
            g.setFont (panelFont (7.5f));
            const float r = kKnobR + 17.0f;
            g.drawText ("0",  (int) (c.x + r * std::sin (kStartAngle)) - 8, (int) (c.y - r * std::cos (kStartAngle)) - 5, 16, 10, juce::Justification::centred);
            g.drawText ("10", (int) (c.x + r * std::sin (kEndAngle)) - 8,   (int) (c.y - r * std::cos (kEndAngle)) - 5,   16, 10, juce::Justification::centred);
        }
        const auto txt = valueText (c);
        if (txt.isNotEmpty())
        {
            g.setColour (col (kColAccent));
            g.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 9.0f, juce::Font::plain)));
            g.drawText (txt, (int) c.x - 45, (int) c.y + 52, 90, 12, juce::Justification::centred);
        }
    }

    // tempo / MIDI info (effects page)
    if (page == 1)
    {
        g.setColour (col (kColAccent));
        g.setFont (panelFont (34.0f, true));
        g.drawText (juce::String (proc.currentBpm.load(), 1), 1290, 112, 110, 44, juce::Justification::centredLeft);
        g.setColour (col (kColTextDim));
        g.setFont (panelFont (12.0f, false, 0.15f));
        g.drawText ("BPM", 1400, 130, 60, 24, juce::Justification::centredLeft);
        const int src = proc.tempoSource.load();
        g.setFont (panelFont (10.0f, false, 0.12f));
        g.drawText (juce::String ("SYNC SOURCE:  ") + (src == 1 ? "HOST" : src == 2 ? "MIDI CLOCK" : "INTERNAL"),
                    1290, 164, 240, 16, juce::Justification::centredLeft);
        g.setColour (col (kColText));
        g.setFont (panelFont (10.0f, true, 0.15f));
        g.drawText ("MIDI LEARN", 1290, 202, 240, 16, juce::Justification::centredLeft);
        g.setColour (col (kColTextDim));
        g.setFont (panelFont (10.5f));
        g.drawFittedText ("Right-click any knob or switch and choose MIDI Learn, then move a controller. "
                          "Learned controls are saved with the project.", 1290, 220, 235, 70, juce::Justification::topLeft, 5);
    }

    // setup page texts
    if (page == 2)
    {
        auto para = [&g] (const juce::String& t, int x, int y, int w, int h, bool bright = false)
        {
            g.setColour (col (bright ? kColText : kColTextDim));
            g.setFont (panelFont (10.5f));
            g.drawFittedText (t, x, y, w, h, juce::Justification::topLeft, 6);
        };
        para ("Scale mode, as on the original: retunes the 12 notes of the octave. Choose a temperament and its root key, "
              "or CUSTOM and set each note in cents with the knobs below.", 190, 112, 800, 50);
        const int src = proc.tempoSource.load();
        para (juce::String ("Tempo now: ") + juce::String (proc.currentBpm.load(), 1) + " BPM  ("
              + (src == 1 ? "from the DAW" : src == 2 ? "from incoming MIDI clock" : "TEMPO knob") + ")", 1060, 210, 460, 18, true);
        para ("CLOCK OUT sends MIDI clock (24 ppq): in a DAW it follows the transport (Start / Stop), "
              "standalone it runs at the TEMPO knob. THRU passes incoming MIDI to the output.", 1060, 232, 460, 60);
        para ("Save the current sound (synth + effects) with SAVE in the top bar or the button below. "
              "User presets appear in the preset menu (click the display) under \"User presets\". "
              "Tuning, MIDI and pedal settings are global: presets do not change them.", 44, 360, 710, 60);
        para ("Folder:  " + LibellaProcessor::userPresetFolder().getFullPathName(), 44, 430, 710, 20, true);
        para (juce::String ("LIBELLA ") + JucePlugin_VersionString + "  -  fiftyONE3", 820, 360, 700, 20, true);
        para ("Polyphonic synthesizer modelled on the classic 5-voice analog poly of 1978, with master effects. "
              "File 1 programs are transcribed from the original Rev 3.3 owner's manual; File 2 and 3 are "
              "interpretations of the program names. Formats: AU (macOS), VST3, LV2 (Linux), standalone.",
              820, 386, 700, 80);
        para ("Right-click any control for MIDI Learn. Double-click a knob to reset it.", 820, 470, 700, 20);
    }

    g.setColour (col (kColTextDim));
    g.setFont (panelFont (9.0f, false, 0.15f));
    g.drawText (juce::String::fromUTF8 ("MODEL L5  \xc2\xb7  REV 3 / REV 1-2 FILTER"), kBaseW - 424, kBaseH - 20, 400, 14, juce::Justification::centredRight);
}

void LibellaPanel::drawLogo (juce::Graphics& g)
{
    if (logo.isValid())
    {
        const float w = kLogoH * (float) logo.getWidth() / (float) logo.getHeight();
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (logo, { kLogoCx - w / 2, kLogoTop, w, kLogoH }, juce::RectanglePlacement::stretchToFit);
    }
    // "fifty" + bold "ONE" in the wordmark colour, superscript "3" (exponent) in the LED amber
    const juce::Font regular = panelFont (kLogoTextSize), bold = panelFont (kLogoTextSize, true), sup = panelFont (kLogoTextSize * 0.68f);
    const float w1 = juce::GlyphArrangement::getStringWidth (regular, "fifty");
    const float w2 = juce::GlyphArrangement::getStringWidth (bold, "ONE");
    const float w3 = juce::GlyphArrangement::getStringWidth (sup, "3");
    float x = kLogoCx - (w1 + w2 + w3) / 2.0f;
    const float base = kLogoTextBaseline;
    g.setColour (col (kColText));
    g.setFont (regular); g.drawSingleLineText ("fifty", (int) std::round (x), (int) base); x += w1;
    g.setFont (bold);    g.drawSingleLineText ("ONE",   (int) std::round (x), (int) base); x += w2;
    g.setColour (col (kColAccent));
    g.setFont (sup);     g.drawSingleLineText ("3",     (int) std::round (x + 0.5f), (int) (base - 4.2f));
}

//==============================================================================
LibellaEditor::LibellaEditor (LibellaProcessor& p)
    : AudioProcessorEditor (p), proc (p), panel (p)
{
    addAndMakeVisible (panel);
    panel.onScaleChosen = [this] (float s) { applyScale (s); };

    const float stored = (float) (double) proc.apvts.state.getProperty ("uiScale", 1.0);
    int idx = 2;
    for (int i = 0; i < 5; ++i) if (std::abs (kScales[i] - stored) < 0.01f) idx = i;
    panel.setScaleIndex (idx);
    applyScale (kScales[idx]);
}

void LibellaEditor::applyScale (float s)
{
    proc.apvts.state.setProperty ("uiScale", s, nullptr);
    panel.setTopLeftPosition (0, 0);
    panel.setTransform (juce::AffineTransform::scale (s));
    setSize ((int) std::round (kBaseW * s), (int) std::round (kBaseH * s));
}
