// Renders the Mateo Choir editor to PNG files (mixer and editor views) after feeding a test melody.
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"

static void writePng (const juce::Image& img, const juce::File& f)
{
    f.deleteFile();
    juce::FileOutputStream out (f);
    juce::PNGImageFormat png;
    png.writeImageToStream (img, out);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());

    MateoChoirProcessor proc;
    const double sr = 44100.0;
    proc.setPlayConfigDetails (2, 2, sr, 512);
    proc.prepareToPlay (sr, 512);

    proc.editSection (0, [] (mateo::SectionState& s)
    {
        s.chords[0] = 0 * 16 + 0;   // C
        s.chords[1] = 9 * 16 + 1;   // Am
        s.chords[2] = 5 * 16 + 0;   // F
        s.chords[3] = 7 * 16 + 0;   // G
        s.voices[3].on = true;
    });

    // sung test melody
    const int notes[] = { 60, 62, 64, 67, 69, 67, 64, 65, 67, 72, 71, 67 };
    const double noteSec = 0.5;
    const int total = (int) (sr * noteSec * 12);
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    double phase = 0;
    for (int pos = 0; pos < total; pos += 512)
    {
        for (int i = 0; i < 512; ++i)
        {
            const double t = (pos + i) / sr;
            const int idx = juce::jmin (11, (int) (t / noteSec));
            const double env = (std::fmod (t, noteSec) > noteSec - 0.06) ? 0.0 : 1.0;
            const double f0 = 440.0 * std::pow (2.0, (notes[idx] + 0.15 * std::sin (t * 34.0) - 69.0) / 12.0);
            phase += f0 / sr;
            double s = 0;
            for (int k = 1; k < 25; ++k)
                s += std::sin (juce::MathConstants<double>::twoPi * phase * k) / (k * (1.0 + std::pow ((f0 * k - 800.0) / 300.0, 2.0)));
            buf.setSample (0, i, (float) (0.3 * s * env));
            buf.setSample (1, i, (float) (0.3 * s * env));
        }
        proc.processBlock (buf, midi);
    }

    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    auto* editor = dynamic_cast<MateoChoirEditor*> (ed.get());
    editor->setSize (1180, 760);
    for (int i = 0; i < 5; ++i) editor->refreshNow();
    writePng (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f), outDir.getChildFile ("mixer.png"));

    editor->showEditorView (true);
    for (int i = 0; i < 40; ++i) editor->refreshNow();
    writePng (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f), outDir.getChildFile ("editor.png"));

    // state round trip
    juce::MemoryBlock state;
    proc.getStateInformation (state);
    MateoChoirProcessor other;
    other.setStateInformation (state.getData(), (int) state.getSize());
    const auto a = proc.getSection (0), b = other.getSection (0);
    const bool same = a.chords == b.chords && a.voices[3].on == b.voices[3].on && a.bars == b.bars;
    std::printf ("state round trip: %s, latency %d samples\n", same ? "OK" : "MISMATCH", proc.getLatencySamples());
    ed.reset();
    return same ? 0 : 1;
}
