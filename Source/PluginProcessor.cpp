#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    using Param = std::pair<const char*, float>;

    struct Preset
    {
        const char* name;
        std::vector<Param> values; // solo los que cambian respecto de "Init"
    };

    // Ondas: 0 = Sierra, 1 = Cuadrada, 2 = Triangulo, 3 = Seno
    const std::vector<Preset>& getPresets()
    {
        static const std::vector<Preset> presets
        {
            { "Init", {} },

            { "Deep Sub",
              { { "osc1Wave", 2 }, { "osc1Level", 0.35f }, { "osc2Level", 0.0f }, { "subLevel", 0.9f },
                { "cutoff", 600 }, { "resonance", 0.1f }, { "envAmount", 0.15f },
                { "aAttack", 2 }, { "aDecay", 300 }, { "aSustain", 0.85f }, { "aRelease", 120 } } },

            { "Prog Rolling",
              { { "osc1Wave", 0 }, { "osc1Level", 0.8f }, { "osc2Wave", 0 }, { "osc2Detune", 6 },
                { "osc2Level", 0.5f }, { "subLevel", 0.6f },
                { "cutoff", 320 }, { "resonance", 0.35f }, { "envAmount", 0.55f }, { "filterDrive", 2.0f },
                { "fAttack", 1 }, { "fDecay", 180 }, { "fSustain", 0.0f }, { "fRelease", 80 },
                { "aAttack", 1 }, { "aDecay", 250 }, { "aSustain", 0.65f }, { "aRelease", 60 } } },

            { "Prog Pluck",
              { { "osc1Wave", 1 }, { "osc1Level", 0.8f }, { "osc2Wave", 0 }, { "osc2Semi", 12 },
                { "osc2Level", 0.25f }, { "subLevel", 0.55f },
                { "cutoff", 250 }, { "resonance", 0.3f }, { "envAmount", 0.7f },
                { "fAttack", 0 }, { "fDecay", 120 }, { "fSustain", 0.0f }, { "fRelease", 60 },
                { "aAttack", 0 }, { "aDecay", 220 }, { "aSustain", 0.0f }, { "aRelease", 80 } } },

            { "Deep Reese",
              { { "osc1Wave", 0 }, { "osc1Level", 0.7f }, { "osc2Wave", 0 }, { "osc2Detune", 18 },
                { "osc2Level", 0.7f }, { "subLevel", 0.5f },
                { "cutoff", 900 }, { "resonance", 0.2f }, { "envAmount", 0.1f }, { "saturation", 0.3f },
                { "aAttack", 8 }, { "aSustain", 1.0f }, { "aRelease", 200 }, { "glide", 40 }, { "legato", 1 } } },

            { "Organ Bass 90s",
              { { "osc1Wave", 1 }, { "osc1Level", 0.55f }, { "osc2Wave", 3 }, { "osc2Semi", 12 },
                { "osc2Level", 0.6f }, { "subLevel", 0.5f },
                { "cutoff", 2400 }, { "resonance", 0.05f }, { "envAmount", 0.2f },
                { "fDecay", 250 }, { "fSustain", 0.3f },
                { "aAttack", 1 }, { "aDecay", 420 }, { "aSustain", 0.35f }, { "aRelease", 90 } } },

            { "Acid Deep",
              { { "osc1Wave", 0 }, { "osc1Level", 0.9f }, { "osc2Level", 0.0f }, { "subLevel", 0.35f },
                { "cutoff", 380 }, { "resonance", 0.75f }, { "envAmount", 0.6f }, { "filterDrive", 2.5f },
                { "fDecay", 200 }, { "fSustain", 0.1f },
                { "aSustain", 0.8f }, { "glide", 80 }, { "legato", 1 }, { "saturation", 0.25f } } },

            { "Warm Moog",
              { { "osc1Wave", 0 }, { "osc1Level", 0.7f }, { "osc2Wave", 1 }, { "osc2Detune", 4 },
                { "osc2Level", 0.5f }, { "subLevel", 0.6f },
                { "cutoff", 700 }, { "resonance", 0.3f }, { "envAmount", 0.35f }, { "filterDrive", 3.0f },
                { "fDecay", 350 }, { "fSustain", 0.2f }, { "saturation", 0.35f },
                { "aSustain", 0.9f }, { "aRelease", 100 } } },
        };
        return presets;
    }

    juce::NormalisableRange<float> msRange (float maxMs)
    {
        juce::NormalisableRange<float> r (0.0f, maxMs, 0.1f);
        r.setSkewForCentre (maxMs * 0.08f);
        return r;
    }
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout UskaerBassProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    const StringArray waves { "Sierra", "Cuadrada", "Triangulo", "Seno" };

    auto pid = [] (const char* id) { return ParameterID { id, 1 }; };
    auto ms  = AudioParameterFloatAttributes().withLabel ("ms");

    p.push_back (std::make_unique<AudioParameterChoice> (pid ("osc1Wave"), "Osc 1 Onda", waves, 0));
    p.push_back (std::make_unique<AudioParameterFloat>  (pid ("osc1Level"), "Osc 1 Nivel", 0.0f, 1.0f, 0.8f));
    p.push_back (std::make_unique<AudioParameterChoice> (pid ("osc2Wave"), "Osc 2 Onda", waves, 0));
    p.push_back (std::make_unique<AudioParameterInt>    (pid ("osc2Semi"), "Osc 2 Semitonos", -24, 24, 0));
    p.push_back (std::make_unique<AudioParameterFloat>  (pid ("osc2Detune"), "Osc 2 Detune",
                                                         NormalisableRange<float> (0.0f, 50.0f, 0.1f), 7.0f,
                                                         AudioParameterFloatAttributes().withLabel ("ct")));
    p.push_back (std::make_unique<AudioParameterFloat>  (pid ("osc2Level"), "Osc 2 Nivel", 0.0f, 1.0f, 0.4f));
    p.push_back (std::make_unique<AudioParameterFloat>  (pid ("subLevel"), "Sub Nivel", 0.0f, 1.0f, 0.6f));
    p.push_back (std::make_unique<AudioParameterInt>    (pid ("octave"), "Octava", -2, 1, 0));

    NormalisableRange<float> cutRange (20.0f, 18000.0f, 0.1f);
    cutRange.setSkewForCentre (800.0f);
    p.push_back (std::make_unique<AudioParameterFloat> (pid ("cutoff"), "Cutoff", cutRange, 800.0f,
                                                        AudioParameterFloatAttributes().withLabel ("Hz")));
    p.push_back (std::make_unique<AudioParameterFloat> (pid ("resonance"), "Resonancia", 0.0f, 1.0f, 0.2f));
    p.push_back (std::make_unique<AudioParameterFloat> (pid ("filterDrive"), "Drive Filtro", 1.0f, 5.0f, 1.2f));
    p.push_back (std::make_unique<AudioParameterFloat> (pid ("envAmount"), "Env Filtro", 0.0f, 1.0f, 0.4f));
    p.push_back (std::make_unique<AudioParameterFloat> (pid ("keyTrack"), "Key Track", 0.0f, 1.0f, 0.3f));

    p.push_back (std::make_unique<AudioParameterFloat> (pid ("fAttack"),  "Filtro Ataque",     msRange (2000.0f), 2.0f, ms));
    p.push_back (std::make_unique<AudioParameterFloat> (pid ("fDecay"),   "Filtro Decay",      msRange (3000.0f), 300.0f, ms));
    p.push_back (std::make_unique<AudioParameterFloat> (pid ("fSustain"), "Filtro Sustain",    0.0f, 1.0f, 0.2f));
    p.push_back (std::make_unique<AudioParameterFloat> (pid ("fRelease"), "Filtro Release",    msRange (3000.0f), 150.0f, ms));

    p.push_back (std::make_unique<AudioParameterFloat> (pid ("aAttack"),  "Amp Ataque",  msRange (2000.0f), 1.0f, ms));
    p.push_back (std::make_unique<AudioParameterFloat> (pid ("aDecay"),   "Amp Decay",   msRange (3000.0f), 300.0f, ms));
    p.push_back (std::make_unique<AudioParameterFloat> (pid ("aSustain"), "Amp Sustain", 0.0f, 1.0f, 0.8f));
    p.push_back (std::make_unique<AudioParameterFloat> (pid ("aRelease"), "Amp Release", msRange (3000.0f), 120.0f, ms));

    p.push_back (std::make_unique<AudioParameterFloat> (pid ("glide"), "Glide", msRange (1000.0f), 0.0f, ms));
    p.push_back (std::make_unique<AudioParameterBool>  (pid ("legato"), "Legato", false));
    p.push_back (std::make_unique<AudioParameterFloat> (pid ("velSens"), "Velocity", 0.0f, 1.0f, 0.4f));
    p.push_back (std::make_unique<AudioParameterFloat> (pid ("saturation"), "Saturacion", 0.0f, 1.0f, 0.15f));
    p.push_back (std::make_unique<AudioParameterFloat> (pid ("outGain"), "Volumen",
                                                        NormalisableRange<float> (-24.0f, 6.0f, 0.1f), -3.0f,
                                                        AudioParameterFloatAttributes().withLabel ("dB")));

    return { p.begin(), p.end() };
}

//==============================================================================
UskaerBassProcessor::UskaerBassProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

bool UskaerBassProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void UskaerBassProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    ampEnv.setSampleRate (sr);
    filtEnv.setSampleRate (sr);

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) controlRate, 1 };
    filter.prepare (spec);
    filter.setMode (juce::dsp::LadderFilterMode::LPF24);
    filter.reset();

    monoBuf.assign ((size_t) controlRate, 0.0f);
    ampBuf.assign ((size_t) controlRate, 0.0f);
    juce::ignoreUnused (samplesPerBlock);

    outGain.reset (sr, 0.02);
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (param ("outGain")));

    heldNotes.clear();
    heldNotes.reserve (128);
    currentNote = -1;
    ampEnv.reset();
    filtEnv.reset();
}

//==============================================================================
void UskaerBassProcessor::startNote (int note, float vel, bool retrigger)
{
    const int octave = (int) param ("octave");
    targetFreq = juce::MidiMessage::getMidiNoteInHertz (note + octave * 12);

    const bool hadNote = currentNote >= 0 && ampEnv.isActive();
    if (param ("glide") <= 0.0f || ! hadNote)
        currentFreq = targetFreq;

    currentNote = note;

    if (retrigger)
    {
        velocity = vel;
        if (! ampEnv.isActive())
        {
            osc1.phase = 0.0; osc2.phase = 0.25; sub.phase = 0.0;
            filter.reset();
        }
        ampEnv.noteOn();
        filtEnv.noteOn();
    }
}

void UskaerBassProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
    {
        const int n = m.getNoteNumber();
        const bool wasHeld = ! heldNotes.empty();
        heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), n), heldNotes.end());
        heldNotes.push_back (n);
        const bool legato = param ("legato") > 0.5f;
        startNote (n, m.getFloatVelocity(), ! (legato && wasHeld));
    }
    else if (m.isNoteOff())
    {
        const int n = m.getNoteNumber();
        heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), n), heldNotes.end());

        if (n == currentNote)
        {
            if (! heldNotes.empty())
                startNote (heldNotes.back(), velocity, false);
            else
            {
                ampEnv.noteOff();
                filtEnv.noteOff();
            }
        }
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        heldNotes.clear();
        ampEnv.noteOff();
        filtEnv.noteOff();
    }
    else if (m.isPitchWheel())
    {
        pitchBendSemis = (float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f;
    }
    else if (m.isControllerOfType (1))
    {
        modWheel = (float) m.getControllerValue() / 127.0f;
    }
}

//==============================================================================
void UskaerBassProcessor::render (float* left, float* right, int start, int num)
{
    if (! ampEnv.isActive())
    {
        for (int i = start; i < start + num; ++i)
        {
            const float g = outGain.getNextValue();
            juce::ignoreUnused (g);
            left[i] = 0.0f;
            if (right != nullptr) right[i] = 0.0f;
        }
        return;
    }

    const int w1 = (int) param ("osc1Wave");
    const int w2 = (int) param ("osc2Wave");
    const float l1 = param ("osc1Level");
    const float l2 = param ("osc2Level");
    const float lSub = param ("subLevel");
    const double osc2Ratio = std::pow (2.0, ((double) param ("osc2Semi") + param ("osc2Detune") / 100.0) / 12.0);

    const float cutoff = param ("cutoff");
    const float envAmt = param ("envAmount");
    const float keyTrack = param ("keyTrack");
    const float velSens = param ("velSens");
    const float velGain = 1.0f - velSens + velSens * velocity;
    const float sat = param ("saturation");
    const float satDrive = 1.0f + sat * 5.0f;
    const float satNorm = 1.0f / std::tanh (satDrive);

    const float glideMs = param ("glide");
    const double glideCoeff = glideMs > 0.0f ? std::exp (-1.0 / (glideMs * 0.001 * sr)) : 0.0;
    const double bendRatio = std::pow (2.0, pitchBendSemis / 12.0);
    const float maxCut = (float) juce::jmin (20000.0, sr * 0.45);

    filter.setResonance (param ("resonance") * 0.95f);
    filter.setDrive (param ("filterDrive"));

    int pos = start;
    const int end = start + num;

    while (pos < end)
    {
        const int chunk = juce::jmin (controlRate, end - pos);
        float fEnvValue = 0.0f;

        for (int i = 0; i < chunk; ++i)
        {
            // glide exponencial en dominio logarítmico
            if (glideCoeff > 0.0)
                currentFreq = std::exp (std::log (targetFreq) + (std::log (currentFreq) - std::log (targetFreq)) * glideCoeff);
            else
                currentFreq = targetFreq;

            const double f = currentFreq * bendRatio;
            const double dt1 = f / sr;
            const double dt2 = juce::jmin (0.49, f * osc2Ratio / sr);
            const double dtSub = f * 0.5 / sr;

            float s = l1 * osc1.next (w1, dt1)
                    + l2 * osc2.next (w2, dt2)
                    + lSub * sub.next (BassOsc::Sine, dtSub);

            monoBuf[(size_t) i] = s * 0.5f;
            fEnvValue = filtEnv.getNextSample();
            ampBuf[(size_t) i] = ampEnv.getNextSample();
        }

        // cutoff modulado por envolvente, key tracking y mod wheel
        const float noteOffset = currentNote >= 0 ? (float) (currentNote - 48) / 12.0f : 0.0f;
        const float octaves = envAmt * 7.0f * fEnvValue + keyTrack * noteOffset + modWheel * 3.0f;
        const float fc = juce::jlimit (20.0f, maxCut, cutoff * std::pow (2.0f, octaves));
        filter.setCutoffFrequencyHz (fc);

        float* chans[] = { monoBuf.data() };
        juce::dsp::AudioBlock<float> block (chans, 1, (size_t) chunk);
        filter.process (juce::dsp::ProcessContextReplacing<float> (block));

        for (int i = 0; i < chunk; ++i)
        {
            float y = monoBuf[(size_t) i] * ampBuf[(size_t) i] * velGain;
            y = std::tanh (y * satDrive) * satNorm;
            y *= outGain.getNextValue();
            left[pos + i] = y;
            if (right != nullptr) right[pos + i] = y;
        }

        pos += chunk;
    }
}

void UskaerBassProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    juce::ADSR::Parameters a { param ("aAttack") * 0.001f, param ("aDecay") * 0.001f,
                               param ("aSustain"), param ("aRelease") * 0.001f };
    juce::ADSR::Parameters f { param ("fAttack") * 0.001f, param ("fDecay") * 0.001f,
                               param ("fSustain"), param ("fRelease") * 0.001f };
    ampEnv.setParameters (a);
    filtEnv.setParameters (f);
    outGain.setTargetValue (juce::Decibels::decibelsToGain (param ("outGain")));

    float* left = buffer.getWritePointer (0);
    float* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    const int numSamples = buffer.getNumSamples();

    int pos = 0;
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (0, numSamples, meta.samplePosition);
        if (at > pos) { render (left, right, pos, at - pos); pos = at; }
        handleMidi (meta.getMessage());
    }
    if (pos < numSamples)
        render (left, right, pos, numSamples - pos);

    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);
}

//==============================================================================
int UskaerBassProcessor::getNumPrograms() { return (int) getPresets().size(); }

const juce::String UskaerBassProcessor::getProgramName (int index)
{
    const auto& p = getPresets();
    return juce::isPositiveAndBelow (index, (int) p.size()) ? juce::String (p[(size_t) index].name) : juce::String();
}

void UskaerBassProcessor::setCurrentProgram (int index)
{
    const auto& presets = getPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;

    currentProgram = index;

    // primero todo a valores por defecto, luego los del preset
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());

    for (const auto& [id, value] : presets[(size_t) index].values)
        if (auto* rp = apvts.getParameter (id))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
}

//==============================================================================
void UskaerBassProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void UskaerBassProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = tree.getProperty ("program", 0);
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* UskaerBassProcessor::createEditor()
{
    return new UskaerBassEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new UskaerBassProcessor();
}
