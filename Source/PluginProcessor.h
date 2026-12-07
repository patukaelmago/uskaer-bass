#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <vector>

//==============================================================================
// Oscilador con PolyBLEP (sierra / cuadrada sin aliasing fuerte)
struct BassOsc
{
    enum Wave { Saw = 0, Square, Triangle, Sine };

    double phase = 0.0;

    static double polyBlep (double t, double dt)
    {
        if (t < dt)       { t /= dt;               return t + t - t * t - 1.0; }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt;    return t * t + t + t + 1.0; }
        return 0.0;
    }

    float next (int wave, double dt)
    {
        double out = 0.0;
        switch (wave)
        {
            case Saw:
                out = 2.0 * phase - 1.0;
                out -= polyBlep (phase, dt);
                break;
            case Square:
            {
                out = phase < 0.5 ? 1.0 : -1.0;
                out += polyBlep (phase, dt);
                out -= polyBlep (std::fmod (phase + 0.5, 1.0), dt);
                break;
            }
            case Triangle:
                out = 1.0 - 4.0 * std::abs (phase - 0.5);
                break;
            default:
                out = std::sin (juce::MathConstants<double>::twoPi * phase);
                break;
        }

        phase += dt;
        while (phase >= 1.0) phase -= 1.0;
        return (float) out;
    }
};

//==============================================================================
class UskaerBassProcessor : public juce::AudioProcessor
{
public:
    UskaerBassProcessor();
    ~UskaerBassProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Uskaer Bass"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;

private:
    void handleMidi (const juce::MidiMessage& m);
    void startNote (int note, float velocity, bool retrigger);
    void render (float* left, float* right, int start, int num);
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    double sr = 44100.0;
    int currentProgram = 0;

    BassOsc osc1, osc2, sub;
    juce::ADSR ampEnv, filtEnv;
    juce::dsp::LadderFilter<float> filter;

    std::vector<int> heldNotes;
    int currentNote = -1;
    float velocity = 1.0f;
    float pitchBendSemis = 0.0f;
    float modWheel = 0.0f;
    std::vector<float> monoBuf, ampBuf;
    double currentFreq = 55.0, targetFreq = 55.0;
    juce::SmoothedValue<float> outGain;

    static constexpr int controlRate = 16; // muestras por actualización del filtro

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UskaerBassProcessor)
};
