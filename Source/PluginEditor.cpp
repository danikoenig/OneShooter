#include "PluginEditor.h"
#include "Colours.h"
#include "NoteValues.h"
#include <cmath>

using namespace ShooterColours;

//==============================================================================
// LookAndFeel
OneShooterLookAndFeel::OneShooterLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, accent.withAlpha (0.4f));
    setColour (juce::Label::textColourId, text);
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, text);
    setColour (juce::TextEditor::highlightColourId, accent.withAlpha (0.35f));
    setColour (juce::CaretComponent::caretColourId, accent);
    setColour (juce::PopupMenu::backgroundColourId, card);
}

void OneShooterLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                        float startAngle, float endAngle, juce::Slider& s)
{
    const auto col = juce::Colour::fromString (s.getProperties().getWithDefault ("accent", accent.toString()).toString());
    auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat();
    const float size = juce::jmin (bounds.getWidth(), bounds.getHeight()) - 6.0f;
    auto r = juce::Rectangle<float> (size, size).withCentre (bounds.getCentre());
    const auto c = r.getCentre();
    const float radius = size * 0.5f;
    const float lineW = juce::jmax (3.0f, size * 0.075f);
    const float arcR = radius - lineW * 0.5f;
    const float angle = startAngle + pos * (endAngle - startAngle);
    const bool hover = s.isMouseOverOrDragging();

    // Track
    juce::Path track;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, endAngle, true);
    g.setColour (knobTrack);
    g.strokePath (track, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Wert (bipolar von der Mitte)
    const bool bipolar = (bool) s.getProperties().getWithDefault ("bipolar", false);
    const float from = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    if (std::abs (angle - from) > 0.001f)
    {
        juce::Path val;
        val.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, juce::jmin (from, angle), juce::jmax (from, angle), true);
        g.setColour (col.withAlpha (0.25f));
        g.strokePath (val, juce::PathStrokeType (lineW * 2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (col);
        g.strokePath (val, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Body
    const float bodyR = arcR - lineW * 1.6f;
    auto body = juce::Rectangle<float> (bodyR * 2.0f, bodyR * 2.0f).withCentre (c);
    g.setGradientFill (juce::ColourGradient (knobBody.brighter (hover ? 0.25f : 0.15f), body.getX(), body.getY(),
                                             knobBody.darker (0.3f), body.getRight(), body.getBottom(), false));
    g.fillEllipse (body);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawEllipse (body.reduced (0.5f), 1.0f);

    // Zeiger
    const float px = c.x + std::sin (angle) * bodyR * 0.72f;
    const float py = c.y - std::cos (angle) * bodyR * 0.72f;
    const float qx = c.x + std::sin (angle) * bodyR * 0.25f;
    const float qy = c.y - std::cos (angle) * bodyR * 0.25f;
    g.setColour (text);
    g.drawLine (qx, qy, px, py, 2.2f);
}

juce::Label* OneShooterLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = LookAndFeel_V4::createSliderTextBox (s);
    l->setFont (juce::FontOptions (11.5f));
    l->setColour (juce::Label::textColourId, text.withAlpha (0.9f));
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::TextEditor::backgroundColourId, inset);
    l->setColour (juce::TextEditor::textColourId, text);
    l->setColour (juce::TextEditor::outlineColourId, accent);
    return l;
}

void OneShooterLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                            bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    if ((bool) b.getProperties().getWithDefault ("chip", false))
    {
        const bool on = b.getToggleState();
        g.setColour (on ? accent : (highlighted ? cardBorder : inset));
        g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        if (! on)
        {
            g.setColour (cardBorder.brighter (0.15f));
            g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
        }
        juce::ignoreUnused (down);
        return;
    }
    const bool primary = (bool) b.getProperties().getWithDefault ("primary", false);
    if (primary)
    {
        g.setGradientFill (juce::ColourGradient (accent2, r.getX(), r.getY(), accent, r.getRight(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 6.0f);
        if (highlighted || down)
        {
            g.setColour (juce::Colours::white.withAlpha (down ? 0.2f : 0.1f));
            g.fillRoundedRectangle (r, 6.0f);
        }
        b.setColour (juce::TextButton::textColourOffId, bgBottom);
        return;
    }
    g.setColour (down ? cardBorder.brighter (0.2f) : highlighted ? cardBorder : inset);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (cardBorder.brighter (0.15f));
    g.drawRoundedRectangle (r, 6.0f, 1.0f);
}

void OneShooterLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const auto col = juce::Colour::fromString (b.getProperties().getWithDefault ("accent", accent.toString()).toString());
    const auto style = b.getProperties().getWithDefault ("style", "power").toString();
    const bool on = b.getToggleState();

    if (style == "segment")
    {
        // SOFT | HARD
        g.setColour (inset);
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (cardBorder);
        g.drawRoundedRectangle (r, 6.0f, 1.0f);
        auto left = r.withWidth (r.getWidth() * 0.5f).reduced (2.0f);
        auto right = left.withX (r.getCentreX() + 2.0f);
        g.setColour (col.withAlpha (0.9f));
        g.fillRoundedRectangle (on ? right : left, 4.0f);
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        g.setColour (on ? textDim : bgBottom);
        g.drawText (b.getProperties().getWithDefault ("left", "SOFT").toString(), left, juce::Justification::centred);
        g.setColour (on ? bgBottom : textDim);
        g.drawText (b.getProperties().getWithDefault ("right", "HARD").toString(), right, juce::Justification::centred);
        return;
    }

    if (style == "sidebar")
    {
        g.setColour (on ? col.withAlpha (0.18f) : inset);
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (on ? col : (highlighted ? textDim : cardBorder.brighter (0.2f)));
        g.drawRoundedRectangle (r, 6.0f, 1.2f);
        auto ic = juce::Rectangle<float> (18.0f, 14.0f).withCentre (r.getCentre());
        g.setColour (on ? text : textDim);
        g.drawRoundedRectangle (ic, 2.0f, 1.5f);
        g.fillRoundedRectangle (ic.withWidth (6.0f), 2.0f);
        return;
    }

    if (style == "keys")
    {
        // Mini-Keyboard wie in Bitwig
        g.setColour (on ? col.withAlpha (0.2f) : inset);
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (on ? col : (highlighted ? textDim : cardBorder.brighter (0.2f)));
        g.drawRoundedRectangle (r, 5.0f, 1.2f);

        auto kb = juce::Rectangle<float> (26.0f, 14.0f).withCentre ({ r.getX() + 19.0f, r.getCentreY() });
        const float kw = kb.getWidth() / 5.0f;
        for (int i = 0; i < 5; ++i)
        {
            g.setColour (on ? text : textDim);
            g.fillRect (kb.getX() + (float) i * kw + 0.5f, kb.getY(), kw - 1.0f, kb.getHeight());
        }
        g.setColour (on ? bgBottom : inset);
        for (int i : { 1, 2, 4 })
            g.fillRect (kb.getX() + (float) i * kw - kw * 0.3f, kb.getY(), kw * 0.6f, kb.getHeight() * 0.6f);

        g.setColour (on ? text : textDim);
        g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
        g.drawText (on ? "CHROMATIC" : "ONE KEY", r.withTrimmedLeft (36.0f), juce::Justification::centredLeft);
        return;
    }

    // Power-Pill
    g.setColour (on ? col.withAlpha (0.18f) : inset);
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (on ? col : (highlighted ? textDim : cardBorder.brighter (0.2f)));
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.2f);
    auto dot = juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ r.getX() + 14.0f, r.getCentreY() });
    g.setColour (on ? col : textDim.withAlpha (0.5f));
    g.fillEllipse (dot);
    g.setColour (on ? text : textDim);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    const auto label = b.getProperties().getWithDefault ("label", "").toString();
    g.drawText (label.isNotEmpty() ? label : juce::String (on ? "ON" : "OFF"), r.withTrimmedLeft (22.0f), juce::Justification::centred);
}

void RootPill::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const bool hover = isMouseOver();
    g.setColour (highlighted ? accent.withAlpha (0.16f) : (hover ? cardBorder : inset));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (highlighted ? accent : cardBorder.brighter (hover ? 0.3f : 0.0f));
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, highlighted ? 1.4f : 1.0f);
    auto t = getLocalBounds().reduced (10, 0);
    g.setColour (highlighted ? text : textDim);
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.drawText (title, t.removeFromLeft (34), juce::Justification::centredLeft);
    g.setColour (noteText == "--" ? textDim : accent2);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText (noteText, t.removeFromLeft (40), juce::Justification::centredLeft);
    g.setColour (textDim);
    g.setFont (juce::FontOptions (10.0f));
    g.drawText (modeText, t, juce::Justification::centredRight);
}

void OneShooterLookAndFeel::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical,
                                     int thumbStart, int thumbSize, bool over, bool down)
{
    auto thumb = vertical ? juce::Rectangle<int> (x, thumbStart, w, thumbSize)
                          : juce::Rectangle<int> (thumbStart, y, thumbSize, h);
    g.setColour (textDim.withAlpha (over || down ? 0.6f : 0.3f));
    g.fillRoundedRectangle (thumb.reduced (1).toFloat(), 3.0f);
}

//==============================================================================
void Meter::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (textDim);
    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.drawText (caption, r.withHeight (12.0f).expanded (10.0f, 0.0f), juce::Justification::centred);
    auto bar = r.withTrimmedTop (16.0f).withTrimmedBottom (16.0f);
    g.setColour (inset);
    g.fillRoundedRectangle (bar, 3.0f);

    float frac;
    juce::String label;
    if (isReduction)
    {
        frac = juce::jlimit (0.0f, 1.0f, value / 12.0f);
        label = value > 0.05f ? "-" + juce::String (value, 1) : "0.0";
        // von oben nach unten
        auto fill = bar.withHeight (bar.getHeight() * frac);
        g.setColour (colour);
        g.fillRoundedRectangle (fill, 3.0f);
    }
    else
    {
        const float db = juce::Decibels::gainToDecibels (value, -60.0f);
        frac = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 66.0f);
        label = value > 0.0001f ? juce::String (db, 1) : "-inf";
        auto fill = bar.withTrimmedTop (bar.getHeight() * (1.0f - frac));
        g.setGradientFill (juce::ColourGradient (value > 1.0f ? clip : colour, 0.0f, bar.getY(),
                                                 colour.darker (0.4f), 0.0f, bar.getBottom(), false));
        g.fillRoundedRectangle (fill, 3.0f);
        // 0-dB-Linie
        const float y0 = bar.getBottom() - bar.getHeight() * (60.0f / 66.0f);
        g.setColour (juce::Colours::white.withAlpha (0.3f));
        g.drawHorizontalLine ((int) y0, bar.getX(), bar.getRight());
    }

    g.setColour (textDim);
    g.setFont (juce::FontOptions (10.0f));
    g.drawText (label, r.withTop (r.getBottom() - 14.0f).expanded (12.0f, 0.0f), juce::Justification::centred);
}

//==============================================================================
void LengthCard::clear()
{
    if (hasValue) { hasValue = false; repaint(); }
}

void LengthCard::set (double s16, double b, double m, const juce::String& n, int pb)
{
    if (! hasValue || std::abs (s16 - sixteenths) > 0.005 || n != note || pb != perBar || std::abs (m - ms) > 0.5)
    {
        hasValue = true; sixteenths = s16; beats = b; ms = m; note = n; perBar = juce::jmax (1, pb);
        repaint();
    }
}

void LengthCard::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (card);
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (cardBorder);
    g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);

    auto inner = getLocalBounds().reduced (16, 14);
    g.setColour (env);
    g.fillEllipse ((float) inner.getX(), (float) inner.getY() + 5.0f, 7.0f, 7.0f);
    g.setColour (text);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("LENGTH", inner.removeFromTop (18).withTrimmedLeft (14), juce::Justification::centredLeft);

    inner.removeFromTop (6);
    g.setColour (accent2);
    g.setFont (juce::FontOptions (34.0f, juce::Font::bold));
    g.drawText (hasValue ? juce::String::fromUTF8 ("\xe2\x89\x88 ") + note : juce::String ("--"),
                inner.removeFromTop (42), juce::Justification::centredLeft);

    // 16tel-Raster (ein Takt), gefuellt bis zur Laenge
    inner.removeFromTop (4);
    auto grid = inner.removeFromTop (18).toFloat();
    const int cells = perBar;
    const float gap = 2.0f;
    const float cw = (grid.getWidth() - gap * (float) (cells - 1)) / (float) cells;
    const double inBar = hasValue ? std::fmod (sixteenths, (double) cells) : 0.0;
    const int fullBars = hasValue ? (int) (sixteenths / cells) : 0;
    for (int i = 0; i < cells; ++i)
    {
        auto c = juce::Rectangle<float> (grid.getX() + (float) i * (cw + gap), grid.getY(), cw, grid.getHeight());
        g.setColour (i % 4 == 0 ? knobTrack.brighter (0.15f) : knobTrack);
        g.fillRoundedRectangle (c, 2.0f);
        const double fill = (fullBars > 0 && inBar < 0.01) ? 1.0 : juce::jlimit (0.0, 1.0, inBar - i);
        if (fill > 0.0)
        {
            g.setColour (accent);
            g.fillRoundedRectangle (c.withWidth (c.getWidth() * (float) fill), 2.0f);
        }
    }
    inner.removeFromTop (3);
    g.setColour (textDim);
    g.setFont (juce::FontOptions (10.0f));
    auto lbl = inner.removeFromTop (14);
    g.drawText ("1 bar in 1/16", lbl, juce::Justification::centredLeft);
    if (fullBars > 0)
    {
        g.setColour (accent2);
        g.drawText ("+" + juce::String (fullBars) + (fullBars == 1 ? " bar" : " bars"), lbl, juce::Justification::centredRight);
    }

    inner.removeFromTop (8);
    g.setFont (juce::FontOptions (13.0f));
    auto row = [&] (const juce::String& k, const juce::String& v)
    {
        auto rr = inner.removeFromTop (21);
        g.setColour (textDim);
        g.drawText (k, rr, juce::Justification::centredLeft);
        g.setColour (text);
        g.drawText (v, rr, juce::Justification::centredRight);
    };
    row ("Sixteenths", hasValue ? juce::String (sixteenths, 1) : "--");
    row ("Beats",      hasValue ? juce::String (beats, 2) : "--");
    row ("Duration",   hasValue ? juce::String (juce::roundToInt (ms)) + " ms" : "--");
}

OneShooterEditor::OneShooterEditor (OneShooterProcessor& p)
    : AudioProcessorEditor (&p), processor (p), library (p), waveform (p),
      clipMeter (clip, true), outMeter (accent, false), limMeter (accent2, true, "LIM")
{
    setLookAndFeel (&lnf);

    addAndMakeVisible (library);
    addAndMakeVisible (waveform);
    addAndMakeVisible (lengthCard);

    loadButton.getProperties().set ("primary", true);
    loadButton.onClick = [this] { openFileChooser(); };
    addAndMakeVisible (loadButton);

    sampleName.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    sampleName.setColour (juce::Label::textColourId, text);
    sampleName.setJustificationType (juce::Justification::centredLeft);
    sampleName.setMinimumHorizontalScale (1.0f);
    addAndMakeVisible (sampleName);

    sampleFolder.setFont (juce::FontOptions (11.0f));
    sampleFolder.setColour (juce::Label::textColourId, textDim);
    sampleFolder.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (sampleFolder);

    prevButton.setTooltip ("Previous sample in this folder");
    nextButton.setTooltip ("Next sample in this folder");
    prevButton.onClick = [this] { library.step (-1); };
    nextButton.onClick = [this] { library.step (+1); };
    addAndMakeVisible (prevButton);
    addAndMakeVisible (nextButton);

    chromaticButton.getProperties().set ("style", "keys");
    chromaticButton.getProperties().set ("accent", accent.toString());
    chromaticButton.setTooltip ("Chromatic mode: play the sample pitched across the keyboard (C3 = original pitch). "
                                "Off: every key plays the sample at the same pitch.");
    addAndMakeVisible (chromaticButton);

    libraryButton.getProperties().set ("style", "sidebar");
    libraryButton.getProperties().set ("accent", accent.toString());
    libraryButton.setTooltip ("Show / hide library");
    libraryButton.setToggleState (processor.showLibrary, juce::dontSendNotification);
    libraryButton.onClick = [this] { setLibraryVisible (libraryButton.getToggleState()); };
    addAndMakeVisible (libraryButton);
    chromaticAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, ParamIDs::chromatic, chromaticButton);

    mSample = { "SAMPLE",    accent, {} };
    mPitch  = { "PITCH ENV", pitch,  {} };
    mAmp    = { "AMP ENV",   env,    {} };
    mSub    = { "SUB",       sub,    {} };
    mDuck   = { "GATE",      duck,   {} };
    mClip   = { "CLIPPER",   clip,   {} };
    mTone   = { "TONE",      toneCol, {} };
    mOut    = { "OUTPUT",    accent2, {} };

    setupKnob (kStart,      ParamIDs::start,      "Start",     accent);
    setupKnob (kLength,     ParamIDs::length,     "Length",    accent);
    setupKnob (kTranspose,  ParamIDs::transpose,  "Transpose", accent);
    setupKnob (kPitchAmt,   ParamIDs::pitchAmt,   "Amount",    pitch);
    setupKnob (kPitchDecay, ParamIDs::pitchDecay, "Decay",     pitch);
    setupKnob (kAttack,     ParamIDs::attack,     "Attack",    env);
    setupKnob (kHold,       ParamIDs::hold,       "Hold",      env);
    setupKnob (kDecay,      ParamIDs::decay,      "Decay",     env);
    setupKnob (kRelease,    ParamIDs::release,    "Release",   env);
    setupKnob (kSubVol,     ParamIDs::subVol,     "Volume",    sub);
    setupKnob (kSubTune,    ParamIDs::subTune,    "Tune",      sub);
    setupKnob (kSubDecay,   ParamIDs::subDecay,   "Decay",     sub);
    setupKnob (kClipDrive,  ParamIDs::clipDrive,  "Drive",     clip);
    setupKnob (kTone,       ParamIDs::tone,       "Tone",      toneCol);
    setupKnob (kLowCut,     ParamIDs::lowCut,     "Low Cut",   toneCol);
    setupKnob (kHighCut,    ParamIDs::highCut,    "High Cut",  toneCol);
    kTone.slider.getProperties().set ("bipolar", true);
    kTone.slider.setTooltip ("Tilt: left = darker, right = brighter");
    kLowCut.slider.setTooltip ("Low cut (high-pass). Off = all the way left");
    kHighCut.slider.setTooltip ("High cut (low-pass). Off = all the way right");

    auto setupPill = [this] (juce::ToggleButton& b, const char* label, juce::Colour c, const juce::String& tip)
    {
        b.getProperties().set ("label", label);
        b.getProperties().set ("accent", c.toString());
        b.setTooltip (tip);
        addAndMakeVisible (b);
    };
    polyButton.getProperties().set ("style", "segment");
    polyButton.getProperties().set ("left", "MONO");
    polyButton.getProperties().set ("right", "POLY");
    polyButton.getProperties().set ("accent", env.toString());
    polyButton.setTooltip ("Mono: every hit chokes the previous one (kicks, 808). Poly: notes ring out together (chords).");
    addAndMakeVisible (polyButton);
    setupPill (clipAutoButton, "AUTO", clip, "Auto Gain: matches the loudness after the clipper, so you hear the saturation, not just more level");
    setupPill (limiterButton, "LIMIT", accent2, "Output limiter, ceiling -1 dB");
    polyAtt     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, ParamIDs::poly, polyButton);
    clipAutoAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, ParamIDs::clipAuto, clipAutoButton);
    limiterAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, ParamIDs::limiter, limiterButton);

    rootPill.setTooltip ("Root note of the sample (detected automatically). Click: choose, double-click: type. "
                         "In chromatic mode this key plays the original pitch.");
    rootPill.setRepaintsOnMouseActivity (true);
    rootPill.onClick = [this] { showRootMenu(); };
    rootPill.onDoubleClick = [this] { juce::PopupMenu::dismissAllActiveMenus(); showRootEditor(); };
    addAndMakeVisible (rootPill);

    keyPill.title = "LOCK";
    keyPill.setRepaintsOnMouseActivity (true);
    keyPill.setTooltip ("Key Lock: tunes every pitched sample to one key, also in drum mode. "
                        "Browse the library while your pattern plays and every sound stays in tune. "
                        "Samples without a pitch (hats, claps) stay as they are.");
    keyPill.onClick = [this] { showKeyLockMenu(); };
    addAndMakeVisible (keyPill);
    addAndMakeVisible (limMeter);
    setupKnob (kDuckSync,   ParamIDs::duckSync,   "Length",    duck);
    setupKnob (kDuckFade,   ParamIDs::duckFade,   "Fade",      duck);
    setupKnob (kDuckCurve,  ParamIDs::duckCurve,  "Curve",     duck);
    kDuckSync.slider.setTooltip ("Cuts every hit to a tempo-synced length (follows the DAW tempo). Off = full length.");
    kDuckFade.slider.setTooltip ("How much of the length is faded out");
    kDuckCurve.slider.setTooltip ("Fade shape: 0 % = linear, 100 % = fast drop");
    setupKnob (kVelocity,   ParamIDs::velocity,   "Velocity",  accent2);
    setupKnob (kGain,       ParamIDs::gain,       "Gain",      accent2);

    kTranspose.slider.getProperties().set ("bipolar", true);
    kPitchAmt.slider.getProperties().set ("bipolar", true);

    clipOn.getProperties().set ("accent", clip.toString());
    clipHard.getProperties().set ("accent", clip.toString());
    clipHard.getProperties().set ("style", "segment");
    addAndMakeVisible (clipOn);
    addAndMakeVisible (clipHard);
    clipOnAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, ParamIDs::clipOn, clipOn);
    clipHardAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, ParamIDs::clipHard, clipHard);

    addAndMakeVisible (clipMeter);
    addAndMakeVisible (outMeter);

    processor.addChangeListener (this);

    setResizable (true, true);
    library.setVisible (processor.showLibrary);
    setResizeLimits (processor.showLibrary ? 1240 : 936, 700, 1900, 1100);
    setSize (processor.showLibrary ? 1400 : 1096, 740);

    updateTimelineIfNeeded (true);
    updateInfo();
    startTimerHz (30);
}

OneShooterEditor::~OneShooterEditor()
{
    processor.removeChangeListener (this);
    setLookAndFeel (nullptr);
}

void OneShooterEditor::setupKnob (Knob& k, const char* paramID, const juce::String& name, juce::Colour c)
{
    k.slider.setName (name);
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 18);
    k.slider.getProperties().set ("accent", c.toString());
    k.slider.setMouseDragSensitivity (180);
    k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    k.slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (k.slider);

    k.label.setText (name.toUpperCase(), juce::dontSendNotification);
    k.label.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    k.label.setColour (juce::Label::textColourId, textDim);
    k.label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (k.label);

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, paramID, k.slider);

    auto* param = processor.apvts.getParameter (paramID);
    k.slider.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

void OneShooterEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (bgTop, 0.0f, 0.0f, bgBottom, 0.0f, (float) getHeight(), false));
    g.fillAll();

    // Logo
    auto header = logoArea;
    {
        // Fadenkreuz-Logo
        const auto lc = juce::Point<float> ((float) header.getX() + 12.0f, (float) header.getY() + 20.0f);
        g.setColour (accent);
        g.drawEllipse (juce::Rectangle<float> (22.0f, 22.0f).withCentre (lc), 2.2f);
        g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre (lc));
        for (auto d : { juce::Point<float> (0, -1), juce::Point<float> (0, 1), juce::Point<float> (-1, 0), juce::Point<float> (1, 0) })
            g.drawLine (lc.x + d.x * 7.0f, lc.y + d.y * 7.0f, lc.x + d.x * 14.0f, lc.y + d.y * 14.0f, 2.2f);
    }
    g.setColour (text);
    g.setFont (juce::FontOptions (19.0f, juce::Font::bold));
    g.drawText ("ONE SHOOTER", header.getX() + 34, header.getY() + 4, 200, 22, juce::Justification::centredLeft);
    g.setColour (textDim);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText (juce::String::fromUTF8 ("by Dani Koenig  \xc2\xb7  v") + JucePlugin_VersionString, header.getX() + 34, header.getY() + 24, 200, 14, juce::Justification::centredLeft);

    // Modul-Karten
    for (auto* m : { &mSample, &mPitch, &mAmp, &mTone, &mSub, &mDuck, &mClip, &mOut })
    {
        auto r = m->bounds.toFloat();
        g.setColour (card);
        g.fillRoundedRectangle (r, 10.0f);
        g.setColour (cardBorder);
        g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
        g.setColour (m->colour);
        g.fillEllipse (r.getX() + 14.0f, r.getY() + 15.0f, 7.0f, 7.0f);
        g.setColour (text);
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (m->title, (int) r.getX() + 28, (int) r.getY() + 10, 160, 18, juce::Justification::centredLeft);
    }

    // Sample-Name- und Tempo-Pill
    for (auto pill : { namePill.toFloat(), tempoBounds.toFloat() })
    {
        g.setColour (inset);
        g.fillRoundedRectangle (pill, 6.0f);
        g.setColour (cardBorder);
        g.drawRoundedRectangle (pill.reduced (0.5f), 6.0f, 1.0f);
    }
    g.setColour (env);
    g.fillEllipse ((float) tempoBounds.getX() + 12.0f, (float) tempoBounds.getCentreY() - 3.5f, 7.0f, 7.0f);
    g.setColour (text);
    g.setFont (juce::FontOptions (12.5f, juce::Font::bold));
    g.drawText (tempoText, tempoBounds.withTrimmedLeft (26), juce::Justification::centredLeft);
}

void OneShooterEditor::layoutKnobs (juce::Rectangle<int> area, std::initializer_list<Knob*> knobs)
{
    const int w = area.getWidth() / (int) knobs.size();
    for (auto* k : knobs)
    {
        auto col = area.removeFromLeft (w);
        k->label.setBounds (col.removeFromTop (16));
        k->slider.setBounds (col);
    }
}

void OneShooterEditor::setLibraryVisible (bool show)
{
    if (show == processor.showLibrary)
        return;
    processor.showLibrary = show;
    library.setVisible (show);
    constexpr int libWidth = 290 + 14;
    setResizeLimits (show ? 1240 : 936, 700, 1900, 1100);
    setSize (juce::jlimit (show ? 1240 : 936, 1900, getWidth() + (show ? libWidth : -libWidth)), getHeight());
    resized();
    repaint();
}

void OneShooterEditor::resized()
{
    frameOverlay.attach (*this, 0.0f);
    auto r = getLocalBounds().reduced (14);

    if (library.isVisible())
    {
        library.setBounds (r.removeFromLeft (290));
        r.removeFromLeft (14);
    }

    // Header
    auto header = r.removeFromTop (40);
    libraryButton.setBounds (header.removeFromLeft (36).reduced (0, 4));
    header.removeFromLeft (12);
    logoArea = header.removeFromLeft (190);
    header.removeFromLeft (10);
    loadButton.setBounds (header.removeFromRight (78).reduced (0, 4));
    header.removeFromRight (10);
    tempoBounds = header.removeFromRight (126).reduced (0, 4);
    header.removeFromRight (10);
    keyBounds = header.removeFromRight (112).reduced (0, 4);
    keyPill.setBounds (keyBounds);
    header.removeFromRight (8);
    rootBounds = header.removeFromRight (132).reduced (0, 4);
    rootPill.setBounds (rootBounds);
    if (rootEditor != nullptr) rootEditor->setBounds (rootBounds);
    header.removeFromRight (12);
    nextButton.setBounds (header.removeFromRight (30).reduced (0, 4));
    header.removeFromRight (4);
    prevButton.setBounds (header.removeFromRight (30).reduced (0, 4));
    header.removeFromRight (8);
    namePill = header.reduced (0, 4);
    auto np = namePill.reduced (12, 0);
    sampleFolder.setBounds (np.removeFromRight (np.getWidth() * 2 / 5));
    sampleName.setBounds (np);

    r.removeFromTop (12);

    // Module (zwei Reihen)
    const int rowH = (r.getHeight() - 12 - 12 - 200) / 2;
    auto rowB = r.removeFromBottom (juce::jmax (150, rowH));
    r.removeFromBottom (12);
    auto rowA = r.removeFromBottom (juce::jmax (150, rowH));
    r.removeFromBottom (12);

    // Waveform + Laengen-Karte
    lengthCard.setBounds (r.removeFromRight (250));
    r.removeFromRight (12);
    waveform.setBounds (r);

    auto inner = [] (juce::Rectangle<int> b) { return b.reduced (10, 8).withTrimmedTop (26); };

    // Reihe A: Sample 3 | Pitch 2 | Amp 4 | Tone 3
    {
        const int gap = 12;
        const int unit = (rowA.getWidth() - 3 * gap) / 12;
        mSample.bounds = rowA.removeFromLeft (unit * 3); rowA.removeFromLeft (gap);
        mPitch.bounds  = rowA.removeFromLeft (unit * 2); rowA.removeFromLeft (gap);
        mAmp.bounds    = rowA.removeFromLeft (unit * 4); rowA.removeFromLeft (gap);
        mTone.bounds   = rowA;
        layoutKnobs (inner (mSample.bounds), { &kStart, &kLength, &kTranspose });
        chromaticButton.setBounds (mSample.bounds.getRight() - 122, mSample.bounds.getY() + 8, 110, 24);
        layoutKnobs (inner (mPitch.bounds),  { &kPitchAmt, &kPitchDecay });
        layoutKnobs (inner (mAmp.bounds),    { &kAttack, &kHold, &kDecay, &kRelease });
        polyButton.setBounds (mAmp.bounds.getRight() - 122, mAmp.bounds.getY() + 8, 110, 24);
        layoutKnobs (inner (mTone.bounds),   { &kTone, &kLowCut, &kHighCut });
    }

    // Reihe B: Sub 3 | Gate 3 | Clip 3 | Out 3
    {
        const int gap = 12;
        const float unit = (float) (rowB.getWidth() - 3 * gap) / 12.0f;
        mSub.bounds  = rowB.removeFromLeft ((int) (unit * 3)); rowB.removeFromLeft (gap);
        mDuck.bounds = rowB.removeFromLeft ((int) (unit * 3)); rowB.removeFromLeft (gap);
        mClip.bounds = rowB.removeFromLeft ((int) (unit * 3)); rowB.removeFromLeft (gap);
        mOut.bounds  = rowB;
        layoutKnobs (inner (mSub.bounds), { &kSubVol, &kSubTune, &kSubDecay });
        layoutKnobs (inner (mDuck.bounds), { &kDuckSync, &kDuckFade, &kDuckCurve });

        auto c = inner (mClip.bounds);
        clipMeter.setBounds (c.removeFromRight (22).withTrimmedTop (4));
        c.removeFromRight (12);
        auto toggles = c.removeFromRight (juce::jmin (100, c.getWidth() / 2));
        const int ty = toggles.getCentreY();
        clipOn.setBounds (toggles.getX(), ty - 36, toggles.getWidth(), 28);
        clipHard.setBounds (toggles.getX(), ty + 6, toggles.getWidth(), 28);
        c.removeFromRight (8);
        layoutKnobs (c, { &kClipDrive });
        clipAutoButton.setBounds (mClip.bounds.getRight() - 92, mClip.bounds.getY() + 8, 80, 24);

        auto o = inner (mOut.bounds);
        outMeter.setBounds (o.removeFromRight (22).withTrimmedTop (4));
        o.removeFromRight (8);
        limMeter.setBounds (o.removeFromRight (22).withTrimmedTop (4));
        o.removeFromRight (10);
        layoutKnobs (o, { &kVelocity, &kGain });
        limiterButton.setBounds (mOut.bounds.getRight() - 92, mOut.bounds.getY() + 8, 80, 24);
    }

    // Titel in der Clip-Karte zeigt GR an: Meter-Label
}

bool OneShooterEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (auto& f : files)
    {
        juce::File file (f);
        if (file.isDirectory() || OneShooterProcessor::isSupportedFile (file))
            return true;
    }
    return false;
}

void OneShooterEditor::filesDropped (const juce::StringArray& files, int, int)
{
    waveform.setDragHover (false);
    bool loaded = false;
    for (auto& f : files)
    {
        juce::File file (f);
        if (file.isDirectory())
            processor.getLibrary().addFolder (file);   // Ordner -> One-Shot-Index
        else if (! loaded && OneShooterProcessor::isSupportedFile (file))
            loaded = processor.loadSample (file);
    }
}

void OneShooterEditor::openFileChooser()
{
    chooser = std::make_unique<juce::FileChooser> ("Load sample", juce::File(),
                                                   "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg;*.m4a;*.caf");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              auto file = fc.getResult();
                              if (file.existsAsFile())
                                  processor.loadSample (file);
                          });
}

void OneShooterEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    waveform.setPeaks (processor.getPeaks());
    updateTimelineIfNeeded (true);
    updateInfo();
    library.repaint();
}

void OneShooterEditor::timerCallback()
{
    waveform.refresh();
    updateTimelineIfNeeded (false);
    updateInfo();
    clipMeter.setValue (processor.getClipReductionDb());
    limMeter.setValue (processor.getLimitReductionDb());
    outMeter.setValue (processor.getOutputPeak());
    library.refreshStatus();
}

void OneShooterEditor::updateTimelineIfNeeded (bool force)
{
    const char* ids[] = { ParamIDs::start, ParamIDs::length, ParamIDs::transpose, ParamIDs::pitchAmt,
                          ParamIDs::pitchDecay, ParamIDs::attack, ParamIDs::hold, ParamIDs::decay,
                          ParamIDs::subVol, ParamIDs::subDecay, ParamIDs::duckSync, ParamIDs::duckFade,
                          ParamIDs::duckCurve, ParamIDs::keyLock, ParamIDs::chromatic };
    juce::int64 h = (juce::int64) (processor.getHostBpm() * 1000.0) * 31 + processor.getTimeSigNumerator();
    for (auto* id : ids)
        h = h * 1000003 + (juce::int64) (processor.apvts.getRawParameterValue (id)->load() * 100000.0f);
    h = h * 7 + processor.getPeaks().numSourceSamples;
    h = h * 31 + (juce::int64) (processor.getEffectiveRoot() * 100.0f);

    if (! force && h == lastTimelineHash)
        return;

    lastTimelineHash = h;
    timeline = processor.computeTimeline();
    waveform.setTimeline (timeline);
}

void OneShooterEditor::updateInfo()
{
    {
        // Root-Pill
        const int ov = processor.getRootOverride();
        const float root = processor.getEffectiveRoot();
        const bool hasSample = ! processor.getPeaks().isEmpty();
        juce::String note = "--", mode;
        if (ov == rootNone)                    mode = "off (C3)";
        else if (root > noPitch + 1.0f)
        {
            const int n = (int) std::round (root);
            note = PitchDetector::noteName (n);
            const int cents = (int) std::round ((root - (float) n) * 100.0f);
            mode = ov >= 0 ? juce::String ("manual")
                 : processor.isRootFromFileName() ? juce::String ("name")
                 : (std::abs (cents) >= 5 ? (cents > 0 ? "+" : "") + juce::String (cents) + " ct" : juce::String ("auto"));
        }
        else if (hasSample)                    mode = "no pitch";
        rootPill.set (note, mode);

        // Key-Lock-Pill
        const int lock = (int) std::round (processor.apvts.getRawParameterValue (ParamIDs::keyLock)->load());
        const bool chrom = processor.apvts.getRawParameterValue (ParamIDs::chromatic)->load() > 0.5f;
        static const char* pcs[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        if (lock <= 0)        keyPill.set ("Off", {});
        else
        {
            const float shift = processor.getKeyLockShift();
            juce::String info;
            if (chrom)                          info = "keys";
            else if (root <= noPitch + 1.0f)    info = "--";
            else if (std::abs (shift) < 0.05f)  info = "0 st";
            else
            {
                const bool whole = std::abs (shift - std::round (shift)) < 0.05f;
                info = (shift > 0 ? "+" : "") + (whole ? juce::String ((int) std::round (shift)) : juce::String (shift, 1)) + " st";
            }
            keyPill.set (pcs[lock - 1], info);
        }
        keyPill.setHighlighted (lock > 0);
    }

    const auto peaks = processor.getPeaks();
    sampleName.setText (peaks.isEmpty() ? juce::String ("No sample loaded") : peaks.name, juce::dontSendNotification);
    {
        auto folder = library.folderOfLoaded();
        if (folder.isEmpty() && ! peaks.isEmpty())
            folder = processor.getLoadedFile().getParentDirectory().getFileName();
        sampleFolder.setText (folder.replace ("/", " / "), juce::dontSendNotification);
    }

    const double bpm = processor.getHostBpm();
    const int num = processor.getTimeSigNumerator();
    const int den = processor.getTimeSigDenominator();
    const juce::String tempo = processor.hasHostTempo()
        ? (std::abs (bpm - std::round (bpm)) < 0.005 ? juce::String (juce::roundToInt (bpm)) : juce::String (bpm, 1))
              + " BPM  " + juce::String (num) + "/" + juce::String (den)
        : juce::String ("120 BPM");

    if (tempo != tempoText) { tempoText = tempo; repaint (tempoBounds); }

    const double sec = timeline.totalSeconds();
    if (sec <= 0.0)
    {
        lengthCard.clear();
        return;
    }

    const double quarters = sec * bpm / 60.0;
    const double barQuarters = num * 4.0 / den;
    lengthCard.set (quarters * 4.0, quarters, sec * 1000.0, NoteValues::nearest (quarters, barQuarters),
                    juce::jmax (1, (int) std::round (num * 16.0 / den)));
}

//==============================================================================
// Root-Note
void OneShooterEditor::showRootMenu()
{
    const auto det = processor.getDetectedPitch();
    const int ov = processor.getRootOverride();
    const bool hasSample = ! processor.getPeaks().isEmpty();

    juce::PopupMenu m;
    m.addSectionHeader ("Root note (chromatic mode: this key = original pitch)");
    m.addItem (1, det.tonal ? (processor.isRootFromFileName() ? "Auto (from file name: " : "Auto (detected ")
                              + PitchDetector::noteName ((int) std::round (det.midi)) + ")"
                            : juce::String (hasSample ? "Auto (no pitch detected)" : "Auto"), true, ov == rootAuto);
    m.addItem (2, "Off (C3 = original pitch)", true, ov == rootNone);
    m.addItem (3, "Type root note...  (or double-click)");
    m.addSeparator();
    for (int oct = -1; oct <= 6; ++oct)
    {
        juce::PopupMenu sub;
        for (int n = 0; n < 12; ++n)
        {
            const int midi = (oct + 2) * 12 + n;
            sub.addItem (100 + midi, PitchDetector::noteName (midi), true, ov == midi);
        }
        m.addSubMenu ("Octave " + juce::String (oct), sub, true, nullptr, ov >= (oct + 2) * 12 && ov < (oct + 3) * 12);
    }

    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&rootPill),
                     [safe = juce::Component::SafePointer<OneShooterEditor> (this)] (int res)
                     {
                         if (safe == nullptr || res == 0) return;
                         auto& self = *safe;
                         if (res == 1)        self.processor.setRootOverride (rootAuto);
                         else if (res == 2)   self.processor.setRootOverride (rootNone);
                         else if (res == 3)   self.showRootEditor();
                         else if (res >= 100) self.processor.setRootOverride (res - 100);
                     });
}

void OneShooterEditor::showRootEditor()
{
    if (rootEditor == nullptr)
    {
        rootEditor = std::make_unique<juce::TextEditor>();
        rootEditor->setFont (juce::FontOptions (13.0f, juce::Font::bold));
        rootEditor->setColour (juce::TextEditor::backgroundColourId, inset);
        rootEditor->setColour (juce::TextEditor::textColourId, text);
        rootEditor->setColour (juce::TextEditor::outlineColourId, accent2);
        rootEditor->setColour (juce::TextEditor::focusedOutlineColourId, accent2);
        rootEditor->setJustification (juce::Justification::centredLeft);
        rootEditor->setIndents (8, 4);
        rootEditor->setTextToShowWhenEmpty ("e.g. F#2, Eb1, auto", textDim);
        rootEditor->onReturnKey = [this] { applyRootText(); };
        rootEditor->onEscapeKey = [this] { rootEditor->setVisible (false); };
        rootEditor->onFocusLost = [this] { rootEditor->setVisible (false); };
        addChildComponent (*rootEditor);
    }
    const float root = processor.getEffectiveRoot();
    rootEditor->setText (root > noPitch + 1.0f ? PitchDetector::noteName ((int) std::round (root)) : juce::String(),
                         juce::dontSendNotification);
    rootEditor->setBounds (rootBounds);
    rootEditor->setVisible (true);
    rootEditor->grabKeyboardFocus();
    rootEditor->selectAll();
}

void OneShooterEditor::applyRootText()
{
    const auto t = rootEditor->getText().trim().toLowerCase();
    if (t == "auto" || t.isEmpty())
        processor.setRootOverride (rootAuto);
    else if (t == "off" || t == "-" || t == "none")
        processor.setRootOverride (rootNone);
    else
    {
        const int midi = PitchDetector::parseNoteName (t);
        if (midi < 0)
        {
            rootEditor->setColour (juce::TextEditor::outlineColourId, clip);   // ungueltig
            rootEditor->repaint();
            return;
        }
        processor.setRootOverride (midi);
    }
    rootEditor->setColour (juce::TextEditor::outlineColourId, accent2);
    rootEditor->setVisible (false);
}

void OneShooterEditor::showKeyLockMenu()
{
    const int lock = (int) std::round (processor.apvts.getRawParameterValue (ParamIDs::keyLock)->load());
    juce::PopupMenu m;
    m.addSectionHeader ("Key Lock: every pitched sample plays in this key");
    m.addItem (1, "Off", true, lock == 0);
    m.addSeparator();
    static const char* pcs[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    for (int i = 0; i < 12; ++i)
        m.addItem (2 + i, pcs[i], true, lock == i + 1);
    m.addSeparator();
    m.addItem (20, "Use the root of this sample", processor.getEffectiveRoot() > noPitch + 1.0f);

    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&keyPill),
                     [safe = juce::Component::SafePointer<OneShooterEditor> (this)] (int res)
                     {
                         if (safe == nullptr || res == 0) return;
                         auto* prm = safe->processor.apvts.getParameter (ParamIDs::keyLock);
                         int idx = -1;
                         if (res == 1)                  idx = 0;
                         else if (res >= 2 && res < 14) idx = res - 1;
                         else if (res == 20)
                         {
                             const float root = safe->processor.getEffectiveRoot();
                             idx = 1 + ((int) std::round (root) % 12 + 12) % 12;
                         }
                         if (idx >= 0)
                         {
                             prm->beginChangeGesture();
                             prm->setValueNotifyingHost (prm->convertTo0to1 ((float) idx));
                             prm->endChangeGesture();
                         }
                     });
}
