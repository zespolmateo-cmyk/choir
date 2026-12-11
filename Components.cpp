#include "Components.h"
#include <cmath>

namespace mateo::ui
{
using namespace juce;

namespace
{
    const float kRotStart = MathConstants<float>::pi * 1.25f;
    const float kRotEnd   = MathConstants<float>::pi * 2.75f;

    bool uiInScale (int note, int key, int scale)
    {
        static const int scales[kNumScales][7] =
        {
            { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 8, 11 }, { 0, 2, 3, 5, 7, 9, 10 },
            { 0, 2, 4, 5, 7, 9, 10 }, { 0, 1, 3, 5, 7, 8, 10 }, { 0, 2, 4, 6, 7, 9, 11 }
        };
        const int rel = (((note - key) % 12) + 12) % 12;
        for (int i : scales[jlimit (0, kNumScales - 1, scale)])
            if (i == rel) return true;
        return false;
    }

    String noteName (int midi)
    {
        return String (keyName (midi)) + String (midi / 12 - 1);
    }

    String chordNameFromMask (int mask)
    {
        if (mask == 0) return "-";
        for (int root = 0; root < 12; ++root)
            for (int type = 0; type < kNumChordTypes; ++type)
                if (chordMaskFromCode (root * 16 + type) == mask)
                    return chordLabel (root * 16 + type);
        StringArray notes;
        for (int pc = 0; pc < 12; ++pc)
            if ((mask >> pc) & 1) notes.add (keyName (pc));
        return notes.joinIntoString (" ");
    }
}

//==============================================================================
Knob::Knob (const String& c, Colour accent, bool bipolar, int ticks) : caption (c)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (kRotStart, kRotEnd, true);
    slider.setColour (Slider::rotarySliderFillColourId, accent);
    slider.getProperties().set ("bipolar", bipolar);
    slider.getProperties().set ("ticks", ticks);
    slider.setMouseDragSensitivity (220);
    slider.setVelocityBasedMode (false);
    slider.addListener (this);
    slider.addMouseListener (this, false);
    slider.onValueChange = [this] { if (onChange) onChange (slider.getValue()); };
    addAndMakeVisible (slider);
}

Knob::~Knob()
{
    slider.removeListener (this);
    slider.removeMouseListener (this);
}

void Knob::setValueQuiet (double v)
{
    if (! slider.isMouseButtonDown() && std::abs (slider.getValue() - v) > 1.0e-6)
        slider.setValue (v, dontSendNotification);
}

void Knob::resized()
{
    slider.setBounds (getLocalBounds().withTrimmedBottom (18));
}

void Knob::paint (Graphics& g)
{
    const bool showValue = slider.isMouseOverOrDragging();
    String text = caption;
    if (showValue)
        text = format ? format (slider.getValue()) : slider.getTextFromValue (slider.getValue());
    g.setColour (showValue ? col::gold : col::text.withAlpha (0.9f));
    g.setFont (font (12.0f, true));
    g.drawText (text, getLocalBounds().removeFromBottom (18), Justification::centred, false);
}

//==============================================================================
void LedButton::paintButton (Graphics& g, bool, bool)
{
    auto r = getLocalBounds().toFloat();
    const float d = jmin (r.getWidth(), r.getHeight()) - 6.0f;
    drawLed (g, r.withSizeKeepingCentre (d, d), colour, getToggleState());
}

void SoloButton::paintButton (Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (1.5f).translated (0.0f, down ? 0.5f : 0.0f);
    const bool on = getToggleState();
    if (on)
    {
        ColourGradient grad (Colour (0xffffe36a), 0, r.getY(), Colour (0xffd9a300), 0, r.getBottom(), false);
        g.setGradientFill (grad);
    }
    else
    {
        g.setColour (Colour (0xff2a090c).brighter (over ? 0.3f : 0.0f));
    }
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (on ? Colour (0xfffff3b0) : Colours::white.withAlpha (0.2f));
    g.drawRoundedRectangle (r, 3.0f, 1.0f);
    g.setColour (on ? Colour (0xff2a1500) : col::textDim);
    g.setFont (font (r.getHeight() * 0.62f, true));
    g.drawText ("S", r, Justification::centred, false);
}

//==============================================================================
FaceView::FaceView (FaceStore& s, Colour a, bool c) : store (s), accent (a), compact (c)
{
    store.addChangeListener (this);
    setMouseCursor (MouseCursor::PointingHandCursor);
    setTooltip ("Click: photo menu. Dice: download a new random face.");
}

FaceView::~FaceView() { store.removeChangeListener (this); }

void FaceView::setSinger (int s)
{
    if (s != singer) { singer = s; repaint(); }
}

void FaceView::tick()
{
    if (store.isBusy (singer)) { spin += 0.25f; repaint(); }
}

Rectangle<float> FaceView::diceArea() const
{
    const float s = compact ? 0.0f : 30.0f;
    return { (float) getWidth() - s - 6.0f, (float) getHeight() - s - 6.0f, s, s };
}

void FaceView::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float corner = compact ? 7.0f : 10.0f;

    g.setColour (Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (b.translated (1.0f, 2.5f), corner);

    {
        Graphics::ScopedSaveState ss (g);
        Path clip;
        clip.addRoundedRectangle (b.reduced (2.0f), corner - 1.5f);
        g.reduceClipRegion (clip);

        const auto img = store.get (singer);
        if (img.isValid())
        {
            g.setImageResamplingQuality (Graphics::highResamplingQuality);
            g.drawImage (img, b.reduced (2.0f), RectanglePlacement::fillDestination);
        }
        else
        {
            ColourGradient bg (accent.darker (1.2f), b.getX(), b.getY(), accent.darker (3.2f), b.getX(), b.getBottom(), false);
            g.setGradientFill (bg);
            g.fillRect (b);
            const auto c = b.getCentre();
            const float w = b.getWidth();
            g.setColour (accent.withAlpha (0.45f));
            g.fillEllipse (c.x - w * 0.17f, b.getY() + b.getHeight() * 0.18f, w * 0.34f, w * 0.40f);
            Path body;
            body.addRoundedRectangle (c.x - w * 0.33f, b.getY() + b.getHeight() * 0.62f, w * 0.66f, b.getHeight() * 0.5f, w * 0.25f);
            g.fillPath (body);
            const bool female = singerInfo (singer).female;
            if (female)
            {
                g.setColour (accent.withAlpha (0.3f));
                g.fillEllipse (c.x - w * 0.24f, b.getY() + b.getHeight() * 0.14f, w * 0.48f, w * 0.56f);
                g.setColour (accent.withAlpha (0.5f));
                g.fillEllipse (c.x - w * 0.17f, b.getY() + b.getHeight() * 0.18f, w * 0.34f, w * 0.40f);
            }
        }

        ColourGradient fade (Colours::transparentBlack, 0.0f, b.getBottom() - b.getHeight() * 0.35f,
                             Colours::black.withAlpha (0.45f), 0.0f, b.getBottom(), false);
        g.setGradientFill (fade);
        g.fillRect (b);

        if (store.isBusy (singer))
        {
            g.setColour (Colours::black.withAlpha (0.45f));
            g.fillRect (b);
            const auto c = b.getCentre();
            const float r = jmin (b.getWidth(), b.getHeight()) * 0.16f;
            Path arc;
            arc.addCentredArc (c.x, c.y, r, r, spin, 0.0f, MathConstants<float>::pi * 1.4f, true);
            g.setColour (accent);
            g.strokePath (arc, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
        }
        else if (! img.isValid() && ! compact)
        {
            g.setColour (col::text.withAlpha (0.8f));
            g.setFont (font (11.0f, true));
            g.drawText (store.lastFailed (singer) ? "OFFLINE - CLICK DICE" : "NO PHOTO",
                        b.withTrimmedTop (b.getHeight() * 0.06f).removeFromTop (16.0f), Justification::centred, false);
        }
    }

    g.setColour (Colours::black.withAlpha (0.8f));
    g.drawRoundedRectangle (b.reduced (1.0f), corner, 1.5f);
    g.setColour (accent.withAlpha (0.9f));
    g.drawRoundedRectangle (b.reduced (2.5f), corner - 1.5f, compact ? 1.5f : 2.0f);

    if (! compact)
    {
        const auto d = diceArea();
        g.setColour (Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (d.translated (1.0f, 2.0f), 6.0f);
        ColourGradient grad (Colour (0xfffdfdfd), d.getX(), d.getY(), Colour (0xffbdbdbd), d.getX(), d.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (d, 6.0f);
        g.setColour (col::knobRed);
        const float pr = d.getWidth() * 0.09f;
        auto dot = [&] (float fx, float fy) { g.fillEllipse (d.getX() + d.getWidth() * fx - pr, d.getY() + d.getHeight() * fy - pr, pr * 2.0f, pr * 2.0f); };
        dot (0.28f, 0.28f); dot (0.72f, 0.28f); dot (0.5f, 0.5f); dot (0.28f, 0.72f); dot (0.72f, 0.72f);
    }
}

void FaceView::mouseUp (const MouseEvent& e)
{
    if (! compact && diceArea().contains (e.position))
    {
        store.requestRandom (singer);
        return;
    }

    PopupMenu m;
    m.addSectionHeader (String (singerInfo (singer).name) + " - photo");
    m.addItem (1, "New random face (download)");
    m.addItem (2, "Load my own photo...");
    m.addItem (3, "Reset photo");
    SafePointer<FaceView> safe (this);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe] (int r)
    {
        if (safe == nullptr) return;
        if (r == 1) safe->store.requestRandom (safe->singer);
        if (r == 3) safe->store.resetToOriginal (safe->singer);
        if (r == 2)
        {
            safe->chooser = std::make_unique<FileChooser> ("Choose a photo",
                File::getSpecialLocation (File::userPicturesDirectory), "*.jpg;*.jpeg;*.png");
            safe->chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                [safe] (const FileChooser& fc)
                {
                    if (safe != nullptr && fc.getResult().existsAsFile())
                        safe->store.loadFile (safe->singer, fc.getResult());
                });
        }
    });
}

//==============================================================================
void VoiceEditorBase::edit (const std::function<void (VoiceState&)>& fn)
{
    proc.editSection (proc.getActiveSection(), [&] (SectionState& s) { fn (s.voices[(size_t) index]); });
}

void VoiceEditorBase::showSingerMenu (Component& target, int current)
{
    PopupMenu m;
    m.addSectionHeader ("Singer");
    for (int s = 0; s < kNumSingers; ++s)
    {
        const auto& si = singerInfo (s);
        m.addItem (s + 1, String (si.name) + "  -  " + si.range, true, s == current);
    }
    SafePointer<VoiceEditorBase> safe (this);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (&target), [safe] (int r)
    {
        if (safe != nullptr && r > 0)
            safe->edit ([r] (VoiceState& v) { v.singer = r - 1; });
    });
}

void VoiceEditorBase::setupPartBox (ComboBox& box)
{
    for (int p = 0; p < kNumParts; ++p)
        box.addItem (partName (p), p + 1);
    box.setJustificationType (Justification::centred);
    box.setColour (ComboBox::outlineColourId, accent.withAlpha (0.55f));
    box.setColour (ComboBox::arrowColourId, accent);
    box.setColour (ComboBox::textColourId, accent.brighter (0.4f));
    box.setTooltip ("Part: Lead follows your pitch, Unison doubles in tune, +1/+2/+3 sing above, -1/-2/-3 below, Octave +/- doubles an octave away.");
    box.onChange = [this, &box] { const int id = box.getSelectedId(); if (id > 0) edit ([id] (VoiceState& v) { v.part = id - 1; }); };
}

//==============================================================================
VoiceCard::VoiceCard (MateoChoirProcessor& p, FaceStore& fs, int idx)
    : VoiceEditorBase (p, idx), face (fs, accent, false)
{
    addAndMakeVisible (face);

    singerButton.setColour (TextButton::buttonOnColourId, accent);
    singerButton.setTooltip ("Choose the singer for this voice");
    singerButton.onClick = [this] { showSingerMenu (singerButton, singer); };
    addAndMakeVisible (singerButton);

    setupPartBox (partBox);
    addAndMakeVisible (partBox);

    character.slider.setRange (-1.0, 1.0, 0.001);
    character.slider.setDoubleClickReturnValue (true, 0.0);
    character.format = [] (double v) { return v < -0.05 ? "Darker " + String (roundToInt (-v * 100)) : (v > 0.05 ? "Brighter " + String (roundToInt (v * 100)) : String ("Natural")); };
    character.onChange = [this] (double v) { edit ([v] (VoiceState& s) { s.character = (float) v; }); };
    character.slider.setTooltip ("Character: timbre of the singer (formants) - darker / brighter");

    volume.slider.setRange (-60.0, 6.0, 0.1);
    volume.slider.setSkewFactorFromMidPoint (-12.0);
    volume.slider.setDoubleClickReturnValue (true, -3.0);
    volume.format = [] (double v) { return v <= -59.5 ? String ("-inf dB") : String (v, 1) + " dB"; };
    volume.onChange = [this] (double v) { edit ([v] (VoiceState& s) { s.volumeDb = (float) v; }); };

    pan.slider.setRange (-1.0, 1.0, 0.01);
    pan.slider.setDoubleClickReturnValue (true, 0.0);
    pan.format = [] (double v) { return std::abs (v) < 0.01 ? String ("C") : (v < 0 ? "L " : "R ") + String (roundToInt (std::abs (v) * 100)); };
    pan.onChange = [this] (double v) { edit ([v] (VoiceState& s) { s.pan = (float) v; }); };

    for (auto* k : { &character, &volume, &pan })
        addAndMakeVisible (k);

    power.setTooltip ("Voice on/off");
    power.onClick = [this] { const bool on = power.getToggleState(); edit ([on] (VoiceState& v) { v.on = on; }); };
    solo.setTooltip ("Solo this voice");
    solo.onClick = [this] { const bool s = solo.getToggleState(); edit ([s] (VoiceState& v) { v.solo = s; }); };
    addAndMakeVisible (power);
    addAndMakeVisible (solo);
}

void VoiceCard::refresh (const SectionState& sec)
{
    const auto& vs = sec.voices[(size_t) index];
    face.setSinger (vs.singer);
    if (singer != vs.singer || singerButton.getButtonText().isEmpty())
    {
        singer = vs.singer;
        singerButton.setButtonText (String (singerInfo (singer).name).toUpperCase() + "  " + String (juce::CharPointer_UTF8 ("\xe2\x96\xbe")));
    }
    if (! partBox.isPopupActive())
        partBox.setSelectedId (vs.part + 1, dontSendNotification);
    character.setValueQuiet (vs.character);
    volume.setValueQuiet (vs.volumeDb);
    pan.setValueQuiet (vs.pan);
    power.setToggleState (vs.on, dontSendNotification);
    solo.setToggleState (vs.solo, dontSendNotification);

    if (isOn != vs.on)
    {
        isOn = vs.on;
        for (auto* c : std::initializer_list<Component*> { &face, &singerButton, &partBox, &character, &volume, &pan })
            c->setAlpha (isOn ? 1.0f : 0.4f);
        repaint();
    }
}

void VoiceCard::tick()
{
    face.tick();
    const float l = proc.engine.display.voiceLevel[(size_t) index].load();
    if (std::abs (l - level) > 0.001f) { level = l; repaint (0, getHeight() - 30, getWidth(), 30); }
}

void VoiceCard::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    drawInset (g, b, 10.0f);
    g.setColour (accent.withAlpha (isOn ? 0.9f : 0.3f));
    g.fillRoundedRectangle (b.getX() + 14.0f, b.getY() + 1.0f, b.getWidth() - 28.0f, 2.5f, 1.2f);

    ColourGradient glow (accent.withAlpha (isOn ? 0.10f : 0.02f), b.getCentreX(), b.getY(),
                         Colours::transparentBlack, b.getCentreX(), b.getY() + 120.0f, false);
    g.setGradientFill (glow);
    g.fillRoundedRectangle (b.reduced (1.0f), 10.0f);

    g.setColour (col::textDim.withAlpha (0.8f));
    g.setFont (font (10.0f, true));
    g.drawText (String ("VOICE ") + String (index + 1) + "  " + singerInfo (singer).range,
                Rectangle<float> (b.getX(), 400.0f, b.getWidth(), 14.0f), Justification::centred, false);

    drawMeter (g, { 40.0f, b.getBottom() - 19.0f, b.getWidth() - 80.0f, 7.0f }, isOn ? level : 0.0f, accent, false);
}

void VoiceCard::resized()
{
    const int w = getWidth();
    face.setBounds ((w - 150) / 2, 10, 150, 150);
    singerButton.setBounds (10, 168, w - 20, 24);
    partBox.setBounds (10, 196, w - 20, 24);
    character.setBounds ((w - 104) / 2, 226, 104, 104);
    volume.setBounds (6, 326, 82, 76);
    pan.setBounds (w - 88, 326, 82, 76);
    power.setBounds (8, getHeight() - 28, 24, 24);
    solo.setBounds (w - 32, getHeight() - 27, 22, 22);
}

//==============================================================================
VoiceRow::VoiceRow (MateoChoirProcessor& p, FaceStore& fs, int idx)
    : VoiceEditorBase (p, idx), face (fs, accent, true)
{
    addAndMakeVisible (face);
    singerButton.onClick = [this] { showSingerMenu (singerButton, singer); };
    addAndMakeVisible (singerButton);
    setupPartBox (partBox);
    addAndMakeVisible (partBox);
    power.onClick = [this] { const bool on = power.getToggleState(); edit ([on] (VoiceState& v) { v.on = on; }); };
    solo.onClick  = [this] { const bool s = solo.getToggleState(); edit ([s] (VoiceState& v) { v.solo = s; }); };
    addAndMakeVisible (power);
    addAndMakeVisible (solo);
}

void VoiceRow::refresh (const SectionState& sec)
{
    const auto& vs = sec.voices[(size_t) index];
    face.setSinger (vs.singer);
    if (singer != vs.singer || singerButton.getButtonText().isEmpty())
    {
        singer = vs.singer;
        singerButton.setButtonText (String (singerInfo (singer).name).toUpperCase() + "  " + String (juce::CharPointer_UTF8 ("\xe2\x96\xbe")));
    }
    if (! partBox.isPopupActive())
        partBox.setSelectedId (vs.part + 1, dontSendNotification);
    power.setToggleState (vs.on, dontSendNotification);
    solo.setToggleState (vs.solo, dontSendNotification);
    if (isOn != vs.on)
    {
        isOn = vs.on;
        for (auto* c : std::initializer_list<Component*> { &face, &singerButton, &partBox })
            c->setAlpha (isOn ? 1.0f : 0.4f);
        repaint();
    }
}

void VoiceRow::tick()
{
    face.tick();
    const float l = proc.engine.display.voiceLevel[(size_t) index].load();
    if (std::abs (l - level) > 0.001f) { level = l; repaint(); }
}

void VoiceRow::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    drawInset (g, b, 8.0f);
    g.setColour (accent.withAlpha (isOn ? 0.9f : 0.3f));
    g.fillRoundedRectangle (b.getX() + 1.0f, b.getY() + 10.0f, 3.0f, b.getHeight() - 20.0f, 1.5f);
    drawMeter (g, { 92.0f, b.getBottom() - 14.0f, b.getWidth() - 102.0f, 6.0f }, isOn ? level : 0.0f, accent, false);
}

void VoiceRow::resized()
{
    face.setBounds (10, 6, getHeight() - 12, getHeight() - 12);
    const int x = 92;
    singerButton.setBounds (x, 7, 110, 24);
    power.setBounds (getWidth() - 56, 6, 26, 26);
    solo.setBounds (getWidth() - 28, 8, 22, 22);
    partBox.setBounds (x, 36, getWidth() - x - 10, 24);
}

//==============================================================================
ChannelStrip::ChannelStrip (MateoChoirProcessor& p, const String& t, const String& volumeId,
                            const String& onId, const String& soloId, Colour a, bool st)
    : proc (p), title (t), accent (a), stereo (st), power (a)
{
    fader.setSliderStyle (Slider::LinearVertical);
    fader.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    fader.setColour (Slider::rotarySliderFillColourId, accent);
    fader.setDoubleClickReturnValue (true, 0.0);
    addAndMakeVisible (fader);
    faderAtt = std::make_unique<APVTS::SliderAttachment> (proc.apvts, volumeId, fader);
    fader.onValueChange = [this] { repaint(); };

    if (onId.isNotEmpty())
    {
        addAndMakeVisible (power);
        powerAtt = std::make_unique<APVTS::ButtonAttachment> (proc.apvts, onId, power);
        power.setTooltip ("Original vocal on/off (off = choir only, like exporting stems)");
    }
    if (soloId.isNotEmpty())
    {
        addAndMakeVisible (solo);
        soloAtt = std::make_unique<APVTS::ButtonAttachment> (proc.apvts, soloId, solo);
    }
}

void ChannelStrip::tick()
{
    float l, r;
    if (stereo) { l = proc.engine.display.outLevelL.load(); r = proc.engine.display.outLevelR.load(); }
    else        { l = r = proc.engine.display.sourceLevel.load(); }
    if (std::abs (l - levelL) > 0.001f || std::abs (r - levelR) > 0.001f)
    {
        levelL = l; levelR = r;
        repaint();
    }
}

void ChannelStrip::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    drawInset (g, b, 10.0f);
    g.setColour (accent.withAlpha (0.9f));
    g.fillRoundedRectangle (b.getX() + 14.0f, b.getY() + 1.0f, b.getWidth() - 28.0f, 2.5f, 1.2f);

    g.setColour (col::text);
    g.setFont (font (14.0f, true));
    g.drawText (title, Rectangle<float> (0, 10, b.getWidth(), 18), Justification::centred, false);

    const auto fb = fader.getBounds().toFloat();
    const float mx = b.getRight() - 14.0f;
    if (stereo)
    {
        drawMeter (g, { mx - 8.0f, fb.getY(), 5.0f, fb.getHeight() }, levelL, accent, true);
        drawMeter (g, { mx - 1.0f, fb.getY(), 5.0f, fb.getHeight() }, levelR, accent, true);
    }
    else
    {
        drawMeter (g, { mx - 4.0f, fb.getY(), 6.0f, fb.getHeight() }, levelL, accent, true);
    }

    const double v = fader.getValue();
    g.setColour (col::gold);
    g.setFont (font (12.0f, true));
    g.drawText (v <= -59.5 ? String ("-inf") : String (v, 1) + " dB",
                Rectangle<float> (0, b.getBottom() - 30.0f, b.getWidth(), 18), Justification::centred, false);
}

void ChannelStrip::resized()
{
    const int w = getWidth();
    power.setBounds (10, 34, 26, 26);
    solo.setBounds (w - 34, 36, 22, 22);
    fader.setBounds (8, 78, w - 26, getHeight() - 78 - 42);
}

//==============================================================================
SectionTabs::SectionTabs (MateoChoirProcessor& p) : proc (p)
{
    setTooltip ("Sections: each holds its own singers, parts, chords and feel. Right-click to rename / copy / reset.");
}

void SectionTabs::tick()
{
    StringArray n;
    for (int i = 0; i < kNumSections; ++i) n.add (proc.getSectionName (i));
    const int a = proc.getActiveSection();
    if (a != active || n != names) { active = a; names = n; repaint(); }
}

Rectangle<float> SectionTabs::tabRect (int i) const
{
    const float w = (float) getWidth() / (float) kNumSections;
    return { (float) i * w + 1.5f, 0.0f, w - 3.0f, (float) getHeight() };
}

void SectionTabs::paint (Graphics& g)
{
    for (int i = 0; i < kNumSections; ++i)
    {
        const auto r = tabRect (i);
        const bool on = i == active;
        if (on)
        {
            ColourGradient grad (col::gold.brighter (0.3f), 0, r.getY(), col::gold.darker (0.35f), 0, r.getBottom(), false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (r, 6.0f);
            g.setColour (col::gold.withAlpha (0.35f));
            g.drawRoundedRectangle (r.expanded (1.5f), 7.0f, 2.0f);
        }
        else
        {
            g.setColour (Colours::black.withAlpha (0.3f));
            g.fillRoundedRectangle (r, 6.0f);
            g.setColour (Colours::white.withAlpha (0.1f));
            g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
        }
        const Colour tc = on ? Colour (0xff2a0a05) : col::text;
        g.setColour (tc);
        g.setFont (font (17.0f, true));
        g.drawText (String::charToString ((juce_wchar) ('A' + i)), r.withHeight (r.getHeight() * 0.58f).translated (0, 2), Justification::centred, false);
        g.setColour (tc.withAlpha (on ? 0.85f : 0.65f));
        g.setFont (font (10.0f, true));
        g.drawFittedText (names[i].toUpperCase(), r.withTrimmedTop (r.getHeight() * 0.56f).reduced (2, 0).toNearestInt(), Justification::centredTop, 1, 0.8f);
    }
}

void SectionTabs::rename (int i)
{
    auto* aw = new AlertWindow ("Rename section", "Name for section " + String::charToString ((juce_wchar) ('A' + i)), MessageBoxIconType::NoIcon, this);
    aw->addTextEditor ("name", proc.getSectionName (i));
    aw->addButton ("OK", 1, KeyPress (KeyPress::returnKey));
    aw->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    SafePointer<SectionTabs> safe (this);
    aw->enterModalState (true, ModalCallbackFunction::create ([safe, aw, i] (int result)
    {
        if (safe != nullptr && result == 1)
        {
            const auto text = aw->getTextEditorContents ("name").trim();
            if (text.isNotEmpty())
                safe->proc.setSectionName (i, text);
        }
    }), true);
}

void SectionTabs::mouseUp (const MouseEvent& e)
{
    int hit = -1;
    for (int i = 0; i < kNumSections; ++i)
        if (tabRect (i).contains (e.position)) hit = i;
    if (hit < 0) return;

    if (! e.mods.isPopupMenu())
    {
        proc.setActiveSection (hit);
        return;
    }

    PopupMenu copyTo;
    for (int i = 0; i < kNumSections; ++i)
        if (i != hit)
            copyTo.addItem (100 + i, String::charToString ((juce_wchar) ('A' + i)) + "  " + proc.getSectionName (i));

    PopupMenu m;
    m.addSectionHeader ("Section " + String::charToString ((juce_wchar) ('A' + hit)));
    m.addItem (1, "Rename...");
    m.addSubMenu ("Copy settings to", copyTo);
    m.addItem (2, "Reset section");
    SafePointer<SectionTabs> safe (this);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe, hit] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& p = safe->proc;
        if (r == 1) safe->rename (hit);
        if (r == 2) p.editSection (hit, [] (SectionState& s) { s = SectionState(); });
        if (r >= 100)
        {
            const auto src = p.getSection (hit);
            p.editSection (r - 100, [&src] (SectionState& s) { s = src; });
        }
    });
}

//==============================================================================
ChordLane::ChordLane (MateoChoirProcessor& p) : proc (p)
{
    for (auto* b : { &minus, &plus, &startButton })
        addAndMakeVisible (b);
    minus.setTooltip ("Fewer bars in this section's chord loop");
    plus.setTooltip ("More bars in this section's chord loop");
    startButton.setTooltip ("DAW bar where this section's chord lane starts");
    minus.onClick = [this] { proc.editSection (proc.getActiveSection(), [] (SectionState& s) { s.bars = jmax (1, s.bars - 1); }); };
    plus.onClick  = [this] { proc.editSection (proc.getActiveSection(), [] (SectionState& s) { s.bars = jmin (kMaxBars, s.bars + 1); }); };
    startButton.onClick = [this]
    {
        PopupMenu m;
        m.addSectionHeader ("Chord lane starts at DAW bar");
        for (int b = 1; b <= 129; b += (b < 33 ? 1 : 8))
            m.addItem (b, "Bar " + String (b), true, b == state.startBar);
        SafePointer<ChordLane> safe (this);
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (&startButton), [safe] (int r)
        {
            if (safe != nullptr && r > 0)
                safe->proc.editSection (safe->proc.getActiveSection(), [r] (SectionState& s) { s.startBar = r; });
        });
    };
}

void ChordLane::tick()
{
    const auto s = proc.getSection (proc.getActiveSection());
    const int bar = proc.engine.display.currentBar.load();
    const bool pl = proc.hostPlaying.load();
    const bool changed = s.bars != state.bars || s.startBar != state.startBar || s.chords != state.chords;
    if (changed || bar != currentBar || pl != playing)
    {
        state = s; currentBar = bar; playing = pl;
        startButton.setButtonText ("BAR " + String (state.startBar));
        repaint();
    }
}

void ChordLane::resized()
{
    minus.setBounds (78, 8, 22, getHeight() - 16);
    plus.setBounds (128, 8, 22, getHeight() - 16);
    startButton.setBounds (156, 8, 62, getHeight() - 16);
}

Rectangle<float> ChordLane::cellRect (int i) const
{
    const float x0 = 226.0f, x1 = (float) getWidth() - 6.0f;
    const float w = (x1 - x0) / (float) jmax (1, state.bars);
    return { x0 + (float) i * w + 1.0f, 6.0f, w - 2.0f, (float) getHeight() - 12.0f };
}

void ChordLane::paint (Graphics& g)
{
    drawInset (g, getLocalBounds().toFloat(), 8.0f);
    g.setColour (col::textDim);
    g.setFont (font (12.0f, true));
    g.drawText ("CHORDS", Rectangle<float> (10, 0, 70, (float) getHeight()), Justification::centredLeft, false);
    g.setColour (col::text);
    g.setFont (font (14.0f, true));
    g.drawText (String (state.bars), Rectangle<float> (100, 0, 28, (float) getHeight()), Justification::centred, false);

    for (int i = 0; i < state.bars; ++i)
    {
        const auto r = cellRect (i);
        const bool now = playing && i == currentBar;
        const int code = state.chords[(size_t) i];
        g.setColour (now ? col::gold.withAlpha (0.85f) : (code >= 0 ? Colour (0xff3a0c10) : Colours::black.withAlpha (0.25f)));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (now ? col::gold.brighter (0.5f) : Colours::white.withAlpha (code >= 0 ? 0.22f : 0.08f));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
        g.setColour (now ? Colour (0xff2a0a05) : (code >= 0 ? col::text : col::textDim.withAlpha (0.5f)));
        g.setFont (font (code >= 0 ? 14.0f : 11.0f, true));
        g.drawText (chordLabel (code), r, Justification::centred, false);
        g.setColour ((now ? Colour (0xff2a0a05) : col::textDim).withAlpha (0.6f));
        g.setFont (font (9.0f, true));
        g.drawText (String (state.startBar + i), r.reduced (4, 2), Justification::topLeft, false);
    }
}

void ChordLane::setChord (int bar, int code)
{
    proc.editSection (proc.getActiveSection(), [bar, code] (SectionState& s) { s.chords[(size_t) bar] = code; });
}

void ChordLane::mouseUp (const MouseEvent& e)
{
    for (int i = 0; i < state.bars; ++i)
    {
        if (! cellRect (i).contains (e.position))
            continue;

        PopupMenu m;
        m.addSectionHeader ("Bar " + String (state.startBar + i) + " chord");
        m.addItem (1, "N.C. (no chord - follow the scale)");
        m.addSeparator();
        for (int root = 0; root < 12; ++root)
        {
            PopupMenu sub;
            for (int type = 0; type < kNumChordTypes; ++type)
            {
                const int code = root * 16 + type;
                sub.addItem (1000 + code, chordLabel (code), true, state.chords[(size_t) i] == code);
            }
            m.addSubMenu (keyName (root), sub);
        }
        m.addSeparator();
        m.addItem (2, "Copy this chord to all bars");
        m.addItem (3, "Clear all bars");

        SafePointer<ChordLane> safe (this);
        const int bar = i;
        m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (cellRect (i).toNearestInt())),
                         [safe, bar] (int r)
        {
            if (safe == nullptr || r == 0) return;
            auto& p = safe->proc;
            if (r == 1) safe->setChord (bar, -1);
            if (r >= 1000) safe->setChord (bar, r - 1000);
            if (r == 2) p.editSection (p.getActiveSection(), [bar] (SectionState& s) { const int c = s.chords[(size_t) bar]; s.chords.fill (c); });
            if (r == 3) p.editSection (p.getActiveSection(), [] (SectionState& s) { s.chords.fill (-1); });
        });
        return;
    }
}

//==============================================================================
PitchRoll::PitchRoll (MateoChoirProcessor& p) : proc (p) {}

void PitchRoll::paint (Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    drawInset (g, bounds, 8.0f);
    auto area = bounds.reduced (4.0f);
    auto keys = area.removeFromLeft (46.0f);

    auto& d = proc.engine.display;
    const int64_t write = d.writeHop.load();
    const float hopSec = jmax (0.001f, d.hopSeconds.load());
    const int visible = jmin (kHistSize - 64, (int) (7.0f / hopSec));
    const int key = (int) proc.apvts.getRawParameterValue ("key")->load();
    const int scale = (int) proc.apvts.getRawParameterValue ("scale")->load();

    // follow the singer: centre the view on the recent median pitch
    if (write >= 0)
    {
        std::vector<float> recent;
        for (int64_t h = write; h > write - 400 && h >= 0; --h)
        {
            const float v = d.source[(size_t) (h % kHistSize)].load();
            if (! std::isnan (v)) recent.push_back (v);
        }
        if (recent.size() > 10)
        {
            std::nth_element (recent.begin(), recent.begin() + (long) recent.size() / 2, recent.end());
            centre += (recent[recent.size() / 2] - centre) * 0.08f;
        }
    }

    const float range = 30.0f;
    const float lo = centre - range * 0.5f;
    auto yOf = [&] (float note) { return area.getBottom() - (note - lo) / range * area.getHeight(); };
    const float rowH = area.getHeight() / range;

    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (area.toNearestInt());
        for (int n = (int) std::floor (lo) - 1; n <= (int) std::ceil (lo + range) + 1; ++n)
        {
            const float y0 = yOf ((float) n + 0.5f), y1 = yOf ((float) n - 0.5f);
            g.setColour (uiInScale (n, key, scale) ? Colours::white.withAlpha (0.05f) : Colours::black.withAlpha (0.18f));
            g.fillRect (area.getX(), y0, area.getWidth(), y1 - y0);
            g.setColour (Colours::black.withAlpha (((n - key) % 12 + 12) % 12 == 0 ? 0.5f : 0.22f));
            g.drawHorizontalLine ((int) y1, area.getX(), area.getRight());
        }

        // one vertical line per second
        const float pxPerHop = area.getWidth() / (float) visible;
        if (write >= 0)
        {
            const int perSec = jmax (1, (int) std::lround (1.0f / hopSec));
            for (int64_t h = write - (write % perSec); h > write - visible; h -= perSec)
            {
                const float x = area.getRight() - (float) (write - h) * pxPerHop;
                g.setColour (Colours::white.withAlpha (0.06f));
                g.drawVerticalLine ((int) x, area.getY(), area.getBottom());
            }
        }

        const auto sec = proc.getSection (proc.getActiveSection());
        auto xOf = [&] (int64_t h) { return area.getRight() - (float) (write - h) * pxPerHop; };

        if (write >= 0)
        {
            const int64_t first = jmax ((int64_t) 0, write - visible + 1);

            for (int v = kNumVoices - 1; v >= 0; --v)
            {
                if (! sec.voices[(size_t) v].on) continue;
                const auto accent = col::voice (v);
                auto& hist = d.voice[(size_t) v];

                // note blocks
                int64_t runStart = -1; int runNote = 0;
                auto flush = [&] (int64_t endHop)
                {
                    if (runStart < 0) return;
                    const float x0 = xOf (runStart), x1 = xOf (endHop) + pxPerHop;
                    Rectangle<float> r (x0, yOf ((float) runNote) - rowH * 0.42f, jmax (2.0f, x1 - x0), rowH * 0.84f);
                    g.setColour (accent.withAlpha (0.30f));
                    g.fillRoundedRectangle (r, 3.0f);
                    g.setColour (accent.withAlpha (0.85f));
                    g.drawRoundedRectangle (r, 3.0f, 1.2f);
                    runStart = -1;
                };
                for (int64_t h = first; h <= write; ++h)
                {
                    const float val = hist[(size_t) (h % kHistSize)].load();
                    if (std::isnan (val)) { flush (h - 1); continue; }
                    const int n = (int) std::lround (val);
                    if (runStart >= 0 && n != runNote) flush (h - 1);
                    if (runStart < 0) { runStart = h; runNote = n; }
                }
                flush (write);

                // pitch curve
                Path p; bool started = false;
                for (int64_t h = first; h <= write; ++h)
                {
                    const float val = hist[(size_t) (h % kHistSize)].load();
                    if (std::isnan (val)) { started = false; continue; }
                    const Point<float> pt (xOf (h), yOf (val));
                    if (! started) { p.startNewSubPath (pt); started = true; } else p.lineTo (pt);
                }
                g.setColour (accent.withAlpha (0.25f));
                g.strokePath (p, PathStrokeType (4.0f, PathStrokeType::curved, PathStrokeType::rounded));
                g.setColour (accent);
                g.strokePath (p, PathStrokeType (1.6f, PathStrokeType::curved, PathStrokeType::rounded));
            }

            Path src; bool started = false;
            for (int64_t h = first; h <= write; ++h)
            {
                const float val = d.source[(size_t) (h % kHistSize)].load();
                if (std::isnan (val)) { started = false; continue; }
                const Point<float> pt (xOf (h), yOf (val));
                if (! started) { src.startNewSubPath (pt); started = true; } else src.lineTo (pt);
            }
            g.setColour (Colours::black.withAlpha (0.4f));
            g.strokePath (src, PathStrokeType (3.5f, PathStrokeType::curved, PathStrokeType::rounded));
            g.setColour (col::source);
            g.strokePath (src, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded));
        }

        g.setColour (col::gold.withAlpha (0.8f));
        g.drawVerticalLine ((int) area.getRight() - 2, area.getY(), area.getBottom());

        if (write < 0)
        {
            g.setColour (col::textDim.withAlpha (0.7f));
            g.setFont (font (15.0f, true));
            g.drawText ("Play your vocal - the source pitch (white) and every voice appear here live",
                        area, Justification::centred, false);
        }
    }

    // keyboard
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (keys.toNearestInt());
        for (int n = (int) std::floor (lo) - 1; n <= (int) std::ceil (lo + range) + 1; ++n)
        {
            const float y0 = yOf ((float) n + 0.5f), y1 = yOf ((float) n - 0.5f);
            const int pc = ((n % 12) + 12) % 12;
            const bool black = pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
            g.setColour (black ? Colour (0xff1a1a1a) : Colour (0xffeee8e2));
            g.fillRect (keys.getX(), y0, black ? keys.getWidth() * 0.62f : keys.getWidth(), y1 - y0);
            g.setColour (Colours::black.withAlpha (0.35f));
            g.drawHorizontalLine ((int) y1, keys.getX(), keys.getRight());
            if (pc == 0)
            {
                g.setColour (Colour (0xff5a0a10));
                g.setFont (font (10.0f, true));
                g.drawText (noteName (n), Rectangle<float> (keys.getX(), y0, keys.getWidth() - 3.0f, y1 - y0), Justification::centredRight, false);
            }
        }
    }

    // legend
    g.setFont (font (11.0f, true));
    g.setColour (col::textDim);
    g.drawText ("LIVE PITCH  -  chord now: " + chordNameFromMask (d.chordMask.load()),
                Rectangle<float> (area.getX() + 8.0f, area.getY() + 4.0f, 360.0f, 16.0f), Justification::centredLeft, false);
}

//==============================================================================
Content::Content (MateoChoirProcessor& p, FaceStore& f)
    : proc (p), faces (f), tabs (p),
      sourceStrip (p, "SOURCE", "sourceVol", "sourceOn", "sourceSolo", col::source, false),
      choirStrip (p, "CHOIR", "choirVol", {}, {}, col::gold, true),
      chordLane (p), roll (p)
{
    woodLeft   = makeWood (24, H, false, 3);
    woodRight  = makeWood (24, H, false, 9);
    woodTop    = makeWood (W - 48, 12, true, 4);
    woodBottom = makeWood (W - 48, 12, true, 6);
    panel      = makePanel (W - 48, H - 24);

    addAndMakeVisible (tabs);

    for (auto* b : { &mixerButton, &editorButton })
    {
        b->setClickingTogglesState (false);
        b->setColour (TextButton::buttonOnColourId, col::gold);
        addAndMakeVisible (b);
    }
    mixerButton.onClick  = [this] { setEditorView (false); };
    editorButton.onClick = [this] { setEditorView (true); };

    addAndMakeVisible (sourceStrip);
    addAndMakeVisible (choirStrip);
    for (int v = 0; v < kNumVoices; ++v)
    {
        addAndMakeVisible (cards.add (new VoiceCard (p, f, v)));
        addChildComponent (rows.add (new VoiceRow (p, f, v)));
    }
    addChildComponent (chordLane);
    addChildComponent (roll);

    // ---- ensemble (per section)
    timing.slider.setRange (0, 4, 1);
    timing.format = [] (double v) { static const char* n[] = { "AHEAD", "SLIGHTLY AHEAD", "BALANCED", "SLIGHTLY BEHIND", "BEHIND" }; return String (n[jlimit (0, 4, (int) v)]); };
    timing.slider.setDoubleClickReturnValue (true, 2);
    timing.slider.setTooltip ("Timing: where the choir sits against your lead - ahead, balanced or behind");
    timing.onChange = [this] (double v) { proc.editSection (proc.getActiveSection(), [v] (SectionState& s) { s.timing = (int) v; }); };

    auto setupPct = [this] (Knob& k, double def, const String& tip, std::function<void (SectionState&, float)> setter)
    {
        k.slider.setRange (0.0, 1.0, 0.001);
        k.slider.setDoubleClickReturnValue (true, def);
        k.format = [] (double v) { return String (roundToInt (v * 100)) + " %"; };
        k.slider.setTooltip (tip);
        k.onChange = [this, setter] (double v) { proc.editSection (proc.getActiveSection(), [&] (SectionState& s) { setter (s, (float) v); }); };
    };
    setupPct (variation, 0.35, "Variation: natural micro-timing differences on every note onset",
              [] (SectionState& s, float v) { s.variation = v; });
    setupPct (detune, 0.30, "Detune: pitch spread between singers (low / medium / high)",
              [] (SectionState& s, float v) { s.detune = v; });
    setupPct (reverb, 0.25, "Reverb: ensemble room on the choir",
              [] (SectionState& s, float v) { s.reverb = v; });
    detune.format = [] (double v) { return String (v < 0.02 ? "OFF" : (v < 0.34 ? "LOW " : (v < 0.67 ? "MEDIUM " : "HIGH "))) + (v < 0.02 ? String() : String (roundToInt (v * 14)) + " ct"); };

    for (auto* k : { &timing, &variation, &detune, &reverb, &harmonize, &smooth, &vibrato, &life, &width })
        addAndMakeVisible (k);

    // ---- harmony engine (automatable)
    for (int i = 0; i < 12; ++i) keyBox.addItem (keyName (i), i + 1);
    for (int i = 0; i < kNumScales; ++i) scaleBox.addItem (scaleName (i), i + 1);
    chordBox.addItem ("Chord Lane", 1);
    chordBox.addItem ("MIDI In", 2);
    chordBox.addItem ("Key Only", 3);
    keyBox.setTooltip ("Key of the song");
    scaleBox.setTooltip ("Scale used for in-tune voices and scale harmonies");
    chordBox.setTooltip ("Where chords come from: the Chord Lane, MIDI notes sent to the plugin, or only the key");
    for (auto* c : { &keyBox, &scaleBox, &chordBox })
    {
        c->setJustificationType (Justification::centred);
        addAndMakeVisible (c);
    }
    keyAtt   = std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, "key", keyBox);
    scaleAtt = std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, "scale", scaleBox);
    chordAtt = std::make_unique<APVTS::ComboBoxAttachment> (proc.apvts, "chordSource", chordBox);

    detectButton.setColour (TextButton::buttonOnColourId, col::gold);
    detectButton.setTooltip ("Guess the key from the last ~45 s of your vocal");
    detectButton.onClick = [this] { detectKey(); };
    addAndMakeVisible (detectButton);

    harmonizeAtt = std::make_unique<APVTS::SliderAttachment> (proc.apvts, "harmonize", harmonize.slider);
    smoothAtt    = std::make_unique<APVTS::SliderAttachment> (proc.apvts, "smooth", smooth.slider);
    vibratoAtt   = std::make_unique<APVTS::SliderAttachment> (proc.apvts, "vibrato", vibrato.slider);
    lifeAtt      = std::make_unique<APVTS::SliderAttachment> (proc.apvts, "life", life.slider);
    widthAtt     = std::make_unique<APVTS::SliderAttachment> (proc.apvts, "width", width.slider);
    harmonize.slider.setTooltip ("Harmonize: CHORD = voices land on chord tones, MELODY = voices move in parallel with your line");
    smooth.slider.setTooltip ("Smooth: how gently voices glide between notes");
    vibrato.slider.setTooltip ("Vibrato added to the choir voices");
    life.slider.setTooltip ("Life (auto-character): slowly varies each singer's tone and level so the stack never sounds mechanical");
    width.slider.setTooltip ("Stereo width of the choir");

    setEditorView (false);
}

Content::~Content() = default;

void Content::setEditorView (bool e)
{
    editorView = e;
    mixerButton.setToggleState (! e, dontSendNotification);
    editorButton.setToggleState (e, dontSendNotification);
    sourceStrip.setVisible (! e);
    choirStrip.setVisible (! e);
    for (auto* c : cards) c->setVisible (! e);
    for (auto* r : rows) r->setVisible (e);
    chordLane.setVisible (e);
    roll.setVisible (e);
    repaint();
}

void Content::detectKey()
{
    static const float major[12] = { 6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f };
    static const float minor[12] = { 6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f };

    float w[12], total = 0;
    for (int i = 0; i < 12; ++i) { w[i] = proc.engine.display.pcWeight[(size_t) i].load(); total += w[i]; }
    if (total < 1.0f)
    {
        detectButton.setButtonText ("SING FIRST...");
        detectFlash = 60;
        return;
    }

    auto corr = [&] (const float* prof, int root)
    {
        float mw = total / 12.0f, mp = 0;
        for (int i = 0; i < 12; ++i) mp += prof[i];
        mp /= 12.0f;
        float num = 0, dw = 0, dp = 0;
        for (int i = 0; i < 12; ++i)
        {
            const float a = w[(i + root) % 12] - mw, b = prof[i] - mp;
            num += a * b; dw += a * a; dp += b * b;
        }
        return num / std::sqrt (jmax (1.0e-9f, dw * dp));
    };

    float best = -2.0f; int bestKey = 0, bestScale = 0;
    for (int root = 0; root < 12; ++root)
    {
        const float cM = corr (major, root), cm = corr (minor, root);
        if (cM > best) { best = cM; bestKey = root; bestScale = 0; }
        if (cm > best) { best = cm; bestKey = root; bestScale = 1; }
    }

    auto setParam = [this] (const char* id, int index)
    {
        if (auto* prm = proc.apvts.getParameter (id))
        {
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) index));
            prm->endChangeGesture();
        }
    };
    setParam ("key", bestKey);
    setParam ("scale", bestScale);
    detectButton.setButtonText (String (keyName (bestKey)) + " " + scaleName (bestScale));
    detectFlash = 90;
}

void Content::tick()
{
    tabs.tick();
    const auto sec = proc.getSection (proc.getActiveSection());

    if (editorView)
    {
        for (auto* r : rows) { r->refresh (sec); r->tick(); }
        chordLane.tick();
        roll.repaint();
    }
    else
    {
        for (auto* c : cards) { c->refresh (sec); c->tick(); }
        sourceStrip.tick();
        choirStrip.tick();
    }

    timing.setValueQuiet (sec.timing);
    variation.setValueQuiet (sec.variation);
    detune.setValueQuiet (sec.detune);
    reverb.setValueQuiet (sec.reverb);

    if (detectFlash > 0 && --detectFlash == 0)
        detectButton.setButtonText ("DETECT KEY");

    const double bpm = proc.hostBpm.load();
    if (std::abs (bpm - lastBpm) > 0.01)
    {
        lastBpm = bpm;
        repaint (975, 50, 170, 34);
    }
}

void Content::paint (Graphics& g)
{
    g.drawImageAt (woodLeft, 0, 0);
    g.drawImageAt (woodRight, W - 24, 0);
    g.drawImageAt (woodTop, 24, 0);
    g.drawImageAt (woodBottom, 24, H - 12);
    g.drawImageAt (panel, 24, 12);

    // panel edge shading
    g.setColour (Colours::black.withAlpha (0.45f));
    g.drawRect (24, 12, W - 48, H - 24, 2);
    g.setColour (Colours::white.withAlpha (0.12f));
    g.drawHorizontalLine (14, 26.0f, (float) W - 26.0f);

    drawScrew (g, { 38.0f, 26.0f }, 6.0f, 0.6f);
    drawScrew (g, { (float) W - 38.0f, 26.0f }, 6.0f, 2.1f);
    drawScrew (g, { 38.0f, (float) H - 21.0f }, 6.0f, 1.3f);
    drawScrew (g, { (float) W - 38.0f, (float) H - 21.0f }, 6.0f, 0.2f);

    // header
    drawMLogo (g, { 86.0f, 49.0f }, 25.0f);
    g.setColour (Colours::black.withAlpha (0.35f));
    g.setFont (font (30.0f, true));
    g.drawText ("MATEO", 122, 24, 200, 32, Justification::centredLeft, false);
    g.setColour (col::text);
    g.drawText ("MATEO", 121, 22, 200, 32, Justification::centredLeft, false);
    g.setColour (col::gold);
    g.setFont (Font (FontOptions (30.0f)).withExtraKerningFactor (0.08f));
    g.drawText ("CHOIR", 228, 22, 120, 32, Justification::centredLeft, false);
    g.setColour (col::textDim);
    g.setFont (Font (FontOptions (10.5f, Font::bold)).withExtraKerningFactor (0.25f));
    g.drawText ("VOCAL ENSEMBLE  -  5 SINGERS", 122, 54, 240, 14, Justification::centredLeft, false);

    // BPM / host
    g.setColour (col::textDim);
    g.setFont (font (10.0f, true));
    g.drawText ("TEMPO", 984, 52, 60, 12, Justification::centredLeft, false);
    g.setColour (col::text);
    g.setFont (font (16.0f, true));
    g.drawText (String (lastBpm, 1) + " BPM", 984, 63, 150, 18, Justification::centredLeft, false);

    if (editorView)
    {
        auto keyRow = Rectangle<float> (306.0f, 92.0f, 838.0f, 26.0f);
        drawInset (g, keyRow, 6.0f);
        const int key = (int) proc.apvts.getRawParameterValue ("key")->load();
        const int scale = (int) proc.apvts.getRawParameterValue ("scale")->load();
        g.setColour (col::textDim);
        g.setFont (font (12.0f, true));
        g.drawText ("KEY", keyRow.withTrimmedLeft (10.0f), Justification::centredLeft, false);
        g.setColour (col::text);
        g.setFont (font (14.0f, true));
        g.drawText (String (keyName (key)) + " " + scaleName (scale), keyRow, Justification::centred, false);
        g.setColour (col::textDim);
        g.setFont (font (11.0f, true));
        g.drawText ("SECTION " + String::charToString ((juce_wchar) ('A' + proc.getActiveSection())) + "  " + proc.getSectionName (proc.getActiveSection()).toUpperCase(),
                    keyRow.withTrimmedRight (10.0f), Justification::centredRight, false);
    }

    // bottom modules
    auto module = [&] (Rectangle<float> r, const String& title)
    {
        drawInset (g, r, 10.0f);
        g.setColour (col::textDim);
        g.setFont (Font (FontOptions (11.0f, Font::bold)).withExtraKerningFactor (0.2f));
        g.drawText (title, r.withHeight (22.0f).translated (0, 4), Justification::centred, false);
        g.setColour (Colours::white.withAlpha (0.08f));
        g.drawHorizontalLine ((int) r.getY() + 26, r.getX() + 20.0f, r.getRight() - 20.0f);
    };
    module ({ 36.0f, 552.0f, 372.0f, 172.0f }, "ENSEMBLE  -  SECTION " + String::charToString ((juce_wchar) ('A' + proc.getActiveSection())));
    module ({ 418.0f, 552.0f, 404.0f, 172.0f }, "HARMONY ENGINE");
    module ({ 832.0f, 552.0f, 312.0f, 172.0f }, "PERFORMANCE");

    g.setColour (col::textDim);
    g.setFont (font (10.0f, true));
    g.drawText ("KEY", 432, 584, 60, 12, Justification::centredLeft, false);
    g.drawText ("SCALE", 516, 584, 80, 12, Justification::centredLeft, false);
    g.drawText ("CHORDS FROM", 432, 631, 120, 12, Justification::centredLeft, false);
    g.drawText ("CHORD", 646, 692, 40, 12, Justification::centredLeft, false);
    g.drawText ("MELODY", 700, 692, 50, 12, Justification::centredRight, false);
}

void Content::resized()
{
    tabs.setBounds (366, 24, 600, 50);
    mixerButton.setBounds (982, 22, 72, 26);
    editorButton.setBounds (1058, 22, 72, 26);

    // mixer view
    sourceStrip.setBounds (36, 92, 84, 450);
    int x = 130;
    for (auto* c : cards) { c->setBounds (x, 92, 176, 450); x += 186; }
    choirStrip.setBounds (1060, 92, 84, 450);

    // editor view
    int y = 92;
    for (auto* r : rows) { r->setBounds (36, y, 260, 84); y += 91; }
    chordLane.setBounds (306, 124, 838, 44);
    roll.setBounds (306, 174, 838, 368);

    // bottom row
    const int ky = 582, kw = 88, kh = 100;
    timing.setBounds    (44, ky, kw, kh);
    variation.setBounds (134, ky, kw, kh);
    detune.setBounds    (224, ky, kw, kh);
    reverb.setBounds    (314, ky, kw, kh);

    keyBox.setBounds (432, 598, 74, 26);
    scaleBox.setBounds (512, 598, 118, 26);
    chordBox.setBounds (432, 645, 198, 26);
    detectButton.setBounds (432, 680, 198, 28);
    harmonize.setBounds (636, ky, 96, kh + 8);
    smooth.setBounds (728, ky, 88, kh);

    vibrato.setBounds (846, ky, kw, kh);
    life.setBounds    (944, ky, kw, kh);
    width.setBounds   (1042, ky, kw, kh);
}

} // namespace mateo::ui
