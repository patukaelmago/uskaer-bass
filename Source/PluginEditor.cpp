#include "PluginEditor.h"

static juce::Font uiFont (float size, bool bold = false)
{
   #if JUCE_MAJOR_VERSION >= 8
    return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
   #else
    return juce::Font (size, bold ? juce::Font::bold : juce::Font::plain);
   #endif
}

namespace Colours
{
    const juce::Colour bg       { 0xff111418 };
    const juce::Colour panel    { 0xff1b2027 };
    const juce::Colour outline  { 0xff2a313b };
    const juce::Colour accent   { 0xff27d3c3 };   // turquesa
    const juce::Colour accent2  { 0xff7b5cff };   // violeta
    const juce::Colour text     { 0xffdfe6ee };
    const juce::Colour dim      { 0xff8793a3 };
}

//==============================================================================
BassLookAndFeel::BassLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, Colours::text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, Colours::dim);
    setColour (juce::ComboBox::backgroundColourId, Colours::bg);
    setColour (juce::ComboBox::outlineColourId, Colours::outline);
    setColour (juce::ComboBox::textColourId, Colours::text);
    setColour (juce::ComboBox::arrowColourId, Colours::accent);
    setColour (juce::PopupMenu::backgroundColourId, Colours::panel);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, Colours::accent.withAlpha (0.3f));
    setColour (juce::PopupMenu::textColourId, Colours::text);
    setColour (juce::ToggleButton::textColourId, Colours::text);
    setColour (juce::ToggleButton::tickColourId, Colours::accent);
    setColour (juce::ToggleButton::tickDisabledColourId, Colours::dim);
}

void BassLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                        float startAngle, float endAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (6.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float lineW = 4.0f;
    const float arcR = radius - lineW;

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (Colours::outline);
    g.strokePath (track, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, startAngle, angle, true);
    g.setGradientFill (juce::ColourGradient (Colours::accent2, centre.x - radius, centre.y,
                                             Colours::accent, centre.x + radius, centre.y, false));
    g.strokePath (value, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float knobR = arcR - 6.0f;
    g.setColour (Colours::panel.brighter (0.15f));
    g.fillEllipse (centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.5f, -knobR + 3.0f, 3.0f, knobR * 0.55f, 1.5f);
    g.setColour (Colours::text);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

//==============================================================================
Knob::Knob (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& text)
    : attachment (s, id, slider)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
    slider.setPopupDisplayEnabled (false, false, nullptr);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    if (auto* p = s.getParameter (id))
        slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    addAndMakeVisible (slider);

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (uiFont (12.0f));
    addAndMakeVisible (label);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));
    slider.setBounds (r);
}

WaveBox::WaveBox (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& text)
{
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter (id)))
        box.addItemList (p->choices, 1);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (s, id, box);
    addAndMakeVisible (box);

    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (uiFont (12.0f));
    addAndMakeVisible (label);
}

void WaveBox::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (16));
    box.setBounds (r.withSizeKeepingCentre (r.getWidth() - 6, 26));
}

//==============================================================================
UskaerBassEditor::UskaerBassEditor (UskaerBassProcessor& p)
    : AudioProcessorEditor (p), proc (p),
      legatoAttachment (p.apvts, "legato", legatoButton)
{
    setLookAndFeel (&lnf);
    auto& s = proc.apvts;

    auto add = [this, &s] (std::vector<std::unique_ptr<Knob>>& list, const char* id, const char* text)
    {
        list.push_back (std::make_unique<Knob> (s, id, text));
        addAndMakeVisible (*list.back());
    };

    waveBoxes.push_back (std::make_unique<WaveBox> (s, "osc1Wave", "Onda 1"));
    waveBoxes.push_back (std::make_unique<WaveBox> (s, "osc2Wave", "Onda 2"));
    for (auto& w : waveBoxes) addAndMakeVisible (*w);

    add (oscKnobs, "osc1Level", "Nivel 1");
    add (oscKnobs, "osc2Semi", "Semitonos 2");
    add (oscKnobs, "osc2Detune", "Detune 2");
    add (oscKnobs, "osc2Level", "Nivel 2");
    add (oscKnobs, "subLevel", "Sub");
    add (oscKnobs, "octave", "Octava");

    add (filterKnobs, "cutoff", "Cutoff");
    add (filterKnobs, "resonance", "Resonancia");
    add (filterKnobs, "filterDrive", "Drive");
    add (filterKnobs, "envAmount", "Env Amount");
    add (filterKnobs, "keyTrack", "Key Track");

    add (fEnvKnobs, "fAttack", "Ataque");
    add (fEnvKnobs, "fDecay", "Decay");
    add (fEnvKnobs, "fSustain", "Sustain");
    add (fEnvKnobs, "fRelease", "Release");

    add (aEnvKnobs, "aAttack", "Ataque");
    add (aEnvKnobs, "aDecay", "Decay");
    add (aEnvKnobs, "aSustain", "Sustain");
    add (aEnvKnobs, "aRelease", "Release");

    add (masterKnobs, "glide", "Glide");
    add (masterKnobs, "velSens", "Velocity");
    add (masterKnobs, "saturation", "Saturacion");
    add (masterKnobs, "outGain", "Volumen");

    addAndMakeVisible (legatoButton);

    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0) proc.setCurrentProgram (idx);
    };
    addAndMakeVisible (presetBox);

    setSize (940, 540);
    startTimerHz (10);
}

UskaerBassEditor::~UskaerBassEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void UskaerBassEditor::timerCallback()
{
    const int id = proc.getCurrentProgram() + 1;
    if (presetBox.getSelectedId() != id)
        presetBox.setSelectedId (id, juce::dontSendNotification);
}

void UskaerBassEditor::paint (juce::Graphics& g)
{
    g.fillAll (Colours::bg);

    // título
    auto top = getLocalBounds().removeFromTop (54).reduced (18, 0);
    g.setColour (Colours::text);
    g.setFont (uiFont (24.0f, true));
    g.drawText ("USKAER", top, juce::Justification::centredLeft);
    g.setColour (Colours::accent);
    g.drawText ("BASS", top.withTrimmedLeft (108), juce::Justification::centredLeft);
    g.setColour (Colours::dim);
    g.setFont (uiFont (12.0f));
    g.drawText ("Progressive & Deep House", top.withTrimmedLeft (180), juce::Justification::centredLeft);

    for (auto& sec : sections)
    {
        auto r = sec.area.toFloat();
        g.setColour (Colours::panel);
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (Colours::outline);
        g.drawRoundedRectangle (r, 8.0f, 1.0f);
        g.setColour (Colours::accent);
        g.setFont (uiFont (12.0f, true));
        g.drawText (sec.title, sec.area.reduced (12, 6).removeFromTop (16), juce::Justification::centredLeft);
    }
}

void UskaerBassEditor::resized()
{
    sections.clear();
    auto area = getLocalBounds().reduced (12);

    auto top = area.removeFromTop (42);
    presetBox.setBounds (top.removeFromRight (260).withSizeKeepingCentre (260, 28));
    area.removeFromTop (6);

    const int rowH = (area.getHeight() - 16) / 3;

    auto layout = [this] (juce::Rectangle<int> r, const juce::String& title, std::vector<juce::Component*> items)
    {
        sections.push_back ({ title, r });
        auto inner = r.reduced (8);
        inner.removeFromTop (20);
        const int w = inner.getWidth() / (int) items.size();
        for (auto* c : items)
            c->setBounds (inner.removeFromLeft (w).reduced (2));
    };

    auto toPtrs = [] (std::vector<std::unique_ptr<Knob>>& v)
    {
        std::vector<juce::Component*> out;
        for (auto& k : v) out.push_back (k.get());
        return out;
    };

    // Fila 1: osciladores
    {
        auto r = area.removeFromTop (rowH);
        std::vector<juce::Component*> items { waveBoxes[0].get(), oscKnobs[0].get(),
                                              waveBoxes[1].get(), oscKnobs[1].get(), oscKnobs[2].get(),
                                              oscKnobs[3].get(), oscKnobs[4].get(), oscKnobs[5].get() };
        layout (r, "OSCILADORES", items);
    }
    area.removeFromTop (8);

    // Fila 2: filtro + envolvente de filtro
    {
        auto r = area.removeFromTop (rowH);
        auto left = r.removeFromLeft (r.getWidth() * 5 / 9);
        r.removeFromLeft (8);
        layout (left, "FILTRO (LADDER 24 dB)", toPtrs (filterKnobs));
        layout (r, "ENVOLVENTE FILTRO", toPtrs (fEnvKnobs));
    }
    area.removeFromTop (8);

    // Fila 3: envolvente de amplitud + master
    {
        auto r = area;
        auto left = r.removeFromLeft (r.getWidth() * 4 / 9);
        r.removeFromLeft (8);
        layout (left, "ENVOLVENTE AMP", toPtrs (aEnvKnobs));

        auto items = toPtrs (masterKnobs);
        items.insert (items.begin() + 1, &legatoButton);
        layout (r, "MASTER", items);
        legatoButton.setBounds (legatoButton.getBounds().withSizeKeepingCentre (80, 30));
    }
}
