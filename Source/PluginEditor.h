// LIBELLA editor: anthracite panel modelled on the original layout plus the LIBELLA sections,
// a second EFFECTS page, MIDI learn (right-click any control), size 50-150 %.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "gui/LibellaLookAndFeel.h"

// Slider / switch that report right-clicks (for MIDI learn) instead of reacting to them.
class LearnSlider : public juce::Slider
{
public:
    std::function<void()> onRightClick;
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) { if (onRightClick) onRightClick(); return; }
        juce::Slider::mouseDown (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) juce::Slider::mouseDrag (e); }
    void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) juce::Slider::mouseUp (e); }
};

class LearnSwitch : public libella::gui::PanelSwitch
{
public:
    std::function<void()> onRightClick;
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) { if (onRightClick) onRightClick(); return; }
        PanelSwitch::mouseDown (e);
    }
    void mouseUp (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) PanelSwitch::mouseUp (e); }
};

class LibellaPanel : public juce::Component, private juce::Timer
{
public:
    explicit LibellaPanel (LibellaProcessor& p);
    ~LibellaPanel() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (e.eventComponent == &programDisplay) showProgramMenu();
    }

    std::function<void (float)> onScaleChosen;
    void setScaleIndex (int index) { sizeBox.setSelectedItemIndex (index, juce::dontSendNotification); }

private:
    struct Item
    {
        const libella::gui::Control* def = nullptr;
        juce::Image logo;
    int page = 0;
        int paramIndex = -1;
        juce::Component* comp = nullptr;
    };

    LibellaProcessor& proc;
    libella::gui::LibellaLookAndFeel lnf;

    std::vector<Item> items;
    std::vector<std::unique_ptr<LearnSlider>> sliders;
    std::vector<std::unique_ptr<LearnSwitch>> switches;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAtt;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAtt;

    juce::TextButton prevButton { juce::String::charToString (0x25C0) }, nextButton { juce::String::charToString (0x25B6) };
    juce::TextButton synthTab { "SYNTH" }, fxTab { "EFFECTS" }, setupTab { "SETUP" };
    juce::TextButton saveButton { "SAVE" }, savePresetButton { "SAVE PRESET..." }, openFolderButton { "OPEN FOLDER" };
    juce::Label programDisplay;
    juce::ComboBox sizeBox;
    juce::TooltipWindow tooltips { this, 600 };

    juce::Image logo;
    int page = 0;
    int shownProgram = -1, shownLearn = -2, shownTempoSrc = -1, shownPresetCount = -1;
    double shownBpm = -1.0;

    void addControl (const libella::gui::Control& c, int pageIndex);
    void setPage (int p);
    void timerCallback() override;
    void refreshDisplay();
    void showProgramMenu();
    void showLearnMenu (int paramIndex);
    void showSaveDialog();
    void stepProgram (int delta);
    juce::String valueText (const libella::gui::Control& c) const;
    void drawLogo (juce::Graphics& g);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LibellaPanel)
};

class LibellaEditor : public juce::AudioProcessorEditor
{
public:
    explicit LibellaEditor (LibellaProcessor&);
    void resized() override {}
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff2a2c2f)); }

private:
    LibellaProcessor& proc;
    LibellaPanel panel;
    void applyScale (float s);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LibellaEditor)
};
