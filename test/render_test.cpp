// Prueba offline: renderiza cada preset con un patrón de bajo y guarda WAV + captura de la interfaz.
#include "../Source/PluginProcessor.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File outDir (argc > 1 ? argv[1] : "/tmp/uskaer_test");
    outDir.createDirectory();

    std::unique_ptr<juce::AudioProcessor> proc (createPluginFilter());
    const double sr = 48000.0;
    const int block = 256;
    proc->setPlayConfigDetails (0, 2, sr, block);
    proc->prepareToPlay (sr, block);

    // patrón offbeat de progressive (corcheas a 124 bpm), notas A1 / C2 / G1
    const double bpm = 124.0;
    const int eighth = (int) (sr * 60.0 / bpm / 2.0);
    const int notes[] = { 33, 33, 36, 33, 31, 33, 36, 38 };
    const int totalSamples = eighth * 16 + (int) sr;

    bool ok = true;
    juce::WavAudioFormat wav;

    for (int p = 0; p < proc->getNumPrograms(); ++p)
    {
        proc->setCurrentProgram (p);
        juce::AudioBuffer<float> out (2, totalSamples);
        out.clear();

        for (int pos = 0; pos < totalSamples; pos += block)
        {
            const int n = juce::jmin (block, totalSamples - pos);
            juce::AudioBuffer<float> buf (2, n);
            buf.clear();
            juce::MidiBuffer midi;

            for (int step = 0; step < 16; ++step)
            {
                const int on = step * eighth + eighth / 2;          // en el contratiempo
                const int off = on + (int) (eighth * 0.45);
                const int note = notes[step % 8];
                if (on >= pos && on < pos + n)   midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), on - pos);
                if (off >= pos && off < pos + n) midi.addEvent (juce::MidiMessage::noteOff (1, note), off - pos);
            }

            proc->processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch)
                out.copyFrom (ch, pos, buf, ch, 0, n);
        }

        float peak = out.getMagnitude (0, totalSamples);
        float rms = out.getRMSLevel (0, 0, totalSamples);
        bool finite = true;
        for (int i = 0; i < totalSamples; ++i)
            if (! std::isfinite (out.getSample (0, i))) { finite = false; break; }

        std::printf ("%-16s peak=%.3f rms=%.3f finite=%d\n", proc->getProgramName (p).toRawUTF8(), peak, rms, (int) finite);
        if (! finite || peak <= 0.01f || peak > 1.5f) ok = false;

        auto f = outDir.getChildFile (juce::String (p) + "_" + proc->getProgramName (p).replaceCharacter (' ', '_') + ".wav");
        f.deleteFile();
        if (auto stream = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
            if (auto writer = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (stream.get(), sr, 2, 24, {}, 0)))
            {
                stream.release();
                writer->writeFromAudioSampleBuffer (out, 0, totalSamples);
            }
    }

    // captura de la interfaz
    proc->setCurrentProgram (2);
    if (auto* ed = proc->createEditor())
    {
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        juce::PNGImageFormat png;
        auto f = outDir.getChildFile ("ui.png");
        f.deleteFile();
        juce::FileOutputStream s (f);
        png.writeImageToStream (img, s);
        delete ed;
    }

    std::printf (ok ? "OK\n" : "FALLO\n");
    return ok ? 0 : 1;
}
