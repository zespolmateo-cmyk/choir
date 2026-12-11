#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "FaceStore.h"
#include "MateoLookAndFeel.h"

namespace mateo::ui
{
using APVTS = juce::AudioProcessorValueTreeState;

//==============================================================================
class Knob : public juce::Component, private juce::Slider::Listener
{
public:
    Knob (const juce::String& caption, juce::Colour accent, bool bipolar = false, int ticks = 11);
    ~Knob() override;

    juce::Slider slider;
    std::function<juce::String (double)> format;
    std::function<void (double)> onChange;

    void setValueQuiet (double v);
    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override  { repaint(); }
    void mouseExit (const juce::MouseEvent&) override   { repaint(); }

private:
    void sliderValueChanged (juce::Slider*) override    { repaint(); }
    juce::String caption;
};

//==============================================================================
class LedButton : public juce::Button
{
public:
    explicit LedButton (juce::Colour c) : juce::Button ("led"), colour (c) { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool, bool) override;
    juce::Colour colour;
};

class SoloButton : public juce::Button
{
public:
    SoloButton() : juce::Button ("S") { setClickingTogglesState (true); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

//==============================================================================
class FaceView : public juce::Component, public juce::SettableTooltipClient, private juce::ChangeListener
{
public:
    FaceView (FaceStore& store, juce::Colour accent, bool compact);
    ~FaceView() override;

    void setSinger (int s);
    void tick();
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override { repaint(); }
    juce::Rectangle<float> diceArea() const;

    FaceStore& store;
    juce::Colour accent;
    bool compact;
    int singer = 0;
    float spin = 0;
    std::unique_ptr<juce::FileChooser> chooser;
};

//==============================================================================
class VoiceEditorBase : public juce::Component
{
public:
    VoiceEditorBase (MateoChoirProcessor& p, int idx) : proc (p), index (idx), accent (col::voice (idx)) {}

protected:
    void edit (const std::function<void (VoiceState&)>& fn);
    void showSingerMenu (juce::Component& target, int current);
    void setupPartBox (juce::ComboBox& box);

    MateoChoirProcessor& proc;
    const int index;
    const juce::Colour accent;
};

class VoiceCard : public VoiceEditorBase
{
public:
    VoiceCard (MateoChoirProcessor&, FaceStore&, int index);
    void refresh (const SectionState&);
    void tick();
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    FaceView face;
    juce::TextButton singerButton;
    juce::ComboBox partBox;
    Knob character { "CHARACTER", accent, true, 9 };
    Knob volume    { "VOLUME", accent, false, 11 };
    Knob pan       { "PAN", accent, true, 9 };
    LedButton power { accent };
    SoloButton solo;
    float level = 0;
    bool  isOn = true;
    int   singer = 0;
};

class VoiceRow : public VoiceEditorBase
{
public:
    VoiceRow (MateoChoirProcessor&, FaceStore&, int index);
    void refresh (const SectionState&);
    void tick();
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    FaceView face;
    juce::TextButton singerButton;
    juce::ComboBox partBox;
    LedButton power { accent };
    SoloButton solo;
    float level = 0;
    bool  isOn = true;
    int   singer = 0;
};

//==============================================================================
class ChannelStrip : public juce::Component
{
public:
    ChannelStrip (MateoChoirProcessor&, const juce::String& title, const juce::String& volumeId,
                  const juce::String& onId, const juce::String& soloId, juce::Colour accent, bool stereoMeter);
    void tick();
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    MateoChoirProcessor& proc;
    juce::String title;
    juce::Colour accent;
    bool stereo;
    juce::Slider fader;
    LedButton power;
    SoloButton solo;
    std::unique_ptr<APVTS::SliderAttachment> faderAtt;
    std::unique_ptr<APVTS::ButtonAttachment> powerAtt, soloAtt;
    float levelL = 0, levelR = 0;
};

//==============================================================================
class SectionTabs : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit SectionTabs (MateoChoirProcessor&);
    void tick();
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> tabRect (int i) const;
    void rename (int i);
    MateoChoirProcessor& proc;
    int active = -1;
    juce::StringArray names;
};

//==============================================================================
class ChordLane : public juce::Component
{
public:
    explicit ChordLane (MateoChoirProcessor&);
    void tick();
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::Rectangle<float> cellRect (int i) const;
    void setChord (int bar, int code);
    MateoChoirProcessor& proc;
    juce::TextButton minus { "-" }, plus { "+" }, startButton;
    SectionState state;
    int currentBar = -1;
    bool playing = false;
};

//==============================================================================
class PitchRoll : public juce::Component
{
public:
    explicit PitchRoll (MateoChoirProcessor&);
    void paint (juce::Graphics&) override;

private:
    MateoChoirProcessor& proc;
    float centre = 62.0f;
};

//==============================================================================
class Content : public juce::Component
{
public:
    static constexpr int W = 1180, H = 760;

    Content (MateoChoirProcessor&, FaceStore&);
    ~Content() override;

    void tick();
    void paint (juce::Graphics&) override;
    void resized() override;
    void setEditorView (bool editor);

private:
    void detectKey();

    MateoChoirProcessor& proc;
    FaceStore& faces;

    juce::Image woodLeft, woodRight, woodTop, woodBottom, panel;

    SectionTabs tabs;
    juce::TextButton mixerButton { "MIXER" }, editorButton { "EDITOR" };

    ChannelStrip sourceStrip, choirStrip;
    juce::OwnedArray<VoiceCard> cards;
    juce::OwnedArray<VoiceRow> rows;
    ChordLane chordLane;
    PitchRoll roll;

    Knob timing    { "TIMING", col::gold, false, 5 };
    Knob variation { "VARIATION", col::gold };
    Knob detune    { "DETUNE", col::gold };
    Knob reverb    { "REVERB", col::gold };

    juce::ComboBox keyBox, scaleBox, chordBox;
    juce::TextButton detectButton { "DETECT KEY" };
    Knob harmonize { "HARMONIZE", col::gold, true, 3 };
    Knob smooth    { "SMOOTH", col::gold };

    Knob vibrato   { "VIBRATO", col::gold };
    Knob life      { "LIFE", col::gold };
    Knob width     { "WIDTH", col::gold };

    std::unique_ptr<APVTS::ComboBoxAttachment> keyAtt, scaleAtt, chordAtt;
    std::unique_ptr<APVTS::SliderAttachment> harmonizeAtt, smoothAtt, vibratoAtt, lifeAtt, widthAtt;

    bool editorView = false;
    double lastBpm = -1;
    int detectFlash = 0;
};

} // namespace mateo::ui
