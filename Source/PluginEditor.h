#pragma once

#include "PluginProcessor.h"

//==============================================================================
class BassLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BassLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
};

//==============================================================================
struct Knob : public juce::Component
{
    Knob (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& text);
    void resized() override;

    juce::Slider slider;
    juce::Label label;
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;
};

struct WaveBox : public juce::Component
{
    WaveBox (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& text);
    void resized() override;

    juce::ComboBox box;
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

//==============================================================================
class UskaerBassEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit UskaerBassEditor (UskaerBassProcessor&);
    ~UskaerBassEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    struct Section { juce::String title; juce::Rectangle<int> area; };

    UskaerBassProcessor& proc;
    BassLookAndFeel lnf;

    juce::ComboBox presetBox;
    juce::ToggleButton legatoButton { "Legato" };
    juce::AudioProcessorValueTreeState::ButtonAttachment legatoAttachment;

    std::vector<std::unique_ptr<WaveBox>> waveBoxes;
    std::vector<std::unique_ptr<Knob>> oscKnobs, filterKnobs, fEnvKnobs, aEnvKnobs, masterKnobs;
    std::vector<Section> sections;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UskaerBassEditor)
};
