#include "PluginEditor.h"
#include "NameFont.h"

using namespace engraved;
using namespace engraved::colour;

namespace
{
    constexpr float cabTop = 262.0f, shelfTop = 482.0f, railY = 54.0f, w = 760.0f, h = 536.0f;
    const P ballL (262.0f, 146.0f), ballR (498.0f, 146.0f);
    constexpr float ballSize = 40.0f;
    const juce::Rectangle<int> picture (70, 58, 620, 204);          // what the spark can light up
    const juce::Rectangle<float> gauge (454.0f, 280.0f, 250.0f, 32.0f);

    // a Leyden jar: glass with foil round the lower part, a cork and a rod with a small ball
    void leydenJar (juce::Graphics& g, float cx, float foot)
    {
        inked (g, box ({ cx - 2.5f, foot - 142.0f, 5.0f, 50.0f }), brass, 1.6f, 0.4f);
        drawBall (g, { cx, foot - 146.0f }, 9.0f, brass, 2.0f);
        juce::Path glass;
        glass.startNewSubPath (cx - 17.0f, foot - 104.0f);
        glass.lineTo (cx + 17.0f, foot - 104.0f);
        glass.quadraticTo (cx + 16.0f, foot - 94.0f, cx + 30.0f, foot - 84.0f);
        glass.lineTo (cx + 30.0f, foot);
        glass.lineTo (cx - 30.0f, foot);
        glass.lineTo (cx - 30.0f, foot - 84.0f);
        glass.quadraticTo (cx - 16.0f, foot - 94.0f, cx - 17.0f, foot - 104.0f);
        glass.closeSubPath();
        inked (g, glass, paper, 2.6f, 0.25f, 4.5f);
        inked (g, box ({ cx - 30.0f, foot - 56.0f, 60.0f, 56.0f }), steel, 2.2f, 0.62f, 4.0f);
        inked (g, box ({ cx - 14.0f, foot - 112.0f, 28.0f, 12.0f }), wood, 2.2f, 0.5f, 3.4f);
        g.setColour (juce::Colours::white.withAlpha (0.75f));
        g.fillRoundedRectangle (cx - 23.0f, foot - 80.0f, 4.0f, 70.0f, 2.0f);
    }

    void wire (juce::Graphics& g, P a, P b, float sag)
    {
        juce::Path p;
        p.startNewSubPath (a);
        p.quadraticTo ((a.x + b.x) * 0.5f, juce::jmax (a.y, b.y) + sag, b.x, b.y);
        g.setColour (ink);   g.strokePath (p, juce::PathStrokeType (4.4f));
        g.setColour (brass); g.strokePath (p, juce::PathStrokeType (1.6f));
    }

    void stand (juce::Graphics& g, P ball, float foot, bool left)
    {
        inked (g, box ({ ball.x - 5.0f, ball.y + ballSize - 4.0f, 10.0f, foot - ball.y - ballSize - 10.0f }), brass, 2.2f, 0.5f, 3.4f);
        inked (g, box ({ ball.x - 11.0f, ball.y + ballSize + 12.0f, 22.0f, 9.0f }, 2.0f), paper, 2.2f, 0.45f, 3.0f);   // porcelain
        inked (g, box ({ ball.x - 13.0f, ball.y + ballSize + 21.0f, 26.0f, 9.0f }, 2.0f), paper, 2.2f, 0.45f, 3.0f);
        inked (g, box ({ ball.x - 17.0f, foot - 12.0f, 34.0f, 12.0f }, 2.0f), brass, 2.2f, 0.5f, 3.4f);
        // the handle that sets the gap
        const float out = left ? -1.0f : 1.0f;
        const R rod = left ? R (ball.x - ballSize - 26.0f, ball.y - 3.0f, 30.0f, 6.0f) : R (ball.x + ballSize - 4.0f, ball.y - 3.0f, 30.0f, 6.0f);
        inked (g, box (rod), brass, 1.8f, 0.0f);
        drawBall (g, ball.translated (out * (ballSize + 28.0f), 0.0f), 8.0f, juce::Colour (0xff7c4a38), 2.0f);
        drawBall (g, ball, ballSize, brass, 3.0f);
        g.setColour (paper.withAlpha (0.9f));
        g.fillEllipse (R (13.0f, 8.0f).withCentre ({ 0, 0 }).transformedBy (juce::AffineTransform::translation (ball.x - 16.0f, ball.y - 18.0f)));
    }
}

SparkEditor::SparkEditor (SparkProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    nameFace = juce::Typeface::createSystemTypefaceFor (nameplate::font, sizeof nameplate::font);
    setLookAndFeel (&look);
    content.setLookAndFeel (&look);     // so the controls have it as they are made
    content.setInterceptsMouseClicks (false, true);

    for (int i = 0; i < proc.getNumPresets(); ++i)
        presetBox.addItem (proc.getPresetName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("Presets");
    presetBox.onChange = [this] { proc.applyPreset (presetBox.getSelectedId() - 1); };
    content.addAndMakeVisible (presetBox);

    setupKnob (freq,      "freq",      "Frequency", " Hz", 0);
    setupKnob (drive,     "drive",     "Drive",     " dB", 1);
    setupKnob (character, "character", "Character", " %",  0);
    setupKnob (amount,    "amount",    "Amount",    " %",  0);
    setupKnob (output,    "output",    "Output",    " dB", 1);

    content.addAndMakeVisible (listen);
    listenAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "listen", listen);

    setOpaque (true);
    addAndMakeVisible (content);
    setResizable (true, true);
    setResizeLimits (baseW * 2 / 3, baseH * 2 / 3, baseW * 2, baseH * 2);
    getConstrainer()->setFixedAspectRatio ((double) baseW / (double) baseH);
    setSize (baseW, baseH);
    startTimerHz (30);
}

SparkEditor::~SparkEditor()
{
    stopTimer();
    content.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void SparkEditor::setupKnob (Knob& k, const juce::String& id, const juce::String& title,
                             const juce::String& suffix, int decimals)
{
    content.addAndMakeVisible (k.slider);      // first, so its value box is made with our colours
    k.slider.setTextValueSuffix (suffix);
    k.slider.setNumDecimalPlacesToDisplay (decimals);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 20);

    k.label.setText (title, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (look.fonts->titleFont (17.0f));
    content.addAndMakeVisible (k.label);

    k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.slider);
}

void SparkEditor::drawStill (juce::Graphics& g)
{
    const Room room { w, h, railY, shelfTop };
    drawWall (g, look.theme, room);
    drawShelf (g, *look.fonts, room, "Harmonic Exciter");
    g.setColour (ink);
    g.setFont (juce::Font (juce::FontOptions (nameFace).withHeight (36.0f)));
    g.drawText ("Spark Exciter", R (20, 5, 340, 44), juce::Justification::centredLeft, false);

    // the bench
    const float bench = cabTop - 4.0f;
    wire (g, { 128.0f, bench - 146.0f }, ballL.translated (-ballSize - 28.0f, 0.0f), 30.0f);
    wire (g, { w - 128.0f, bench - 146.0f }, ballR.translated (ballSize + 28.0f, 0.0f), 30.0f);
    leydenJar (g, 128.0f, bench);
    leydenJar (g, w - 128.0f, bench);
    inked (g, box ({ ballL.x - 44.0f, bench - 24.0f, ballR.x - ballL.x + 88.0f, 24.0f }, 3.0f), wood, 2.8f, 0.35f, 4.6f);
    stand (g, ballL, bench - 24.0f, true);
    stand (g, ballR, bench - 24.0f, false);

    drawCabinet (g, look.theme.cabinet, { 34.0f, cabTop, w - 68.0f, shelfTop - cabTop });

    // the gauge
    g.setColour (ink);
    g.setFont (look.fonts->titleFont (15.5f));
    g.drawText ("Exciter Level", gauge.translated (-108.0f, 0.0f).withWidth (100.0f), juce::Justification::centredRight, false);
    g.fillRect (gauge);
    g.setColour (ivory);
    g.fillRect (gauge.reduced (2.5f));
    g.setColour (ink);
    g.fillRect (54.0f, 326.0f, w - 108.0f, 1.0f);
}

void SparkEditor::drawSpark (juce::Graphics& g)
{
    // the gauge: -60 dB to 0 dB
    const auto in = gauge.reduced (16.0f, 2.5f);
    const float level = juce::jlimit (0.0f, 1.0f, meter), x = in.getX() + level * in.getWidth(), base = in.getBottom() - 13.0f;
    g.setColour (light);
    g.fillRect (in.getX() - 13.5f, in.getY(), x - in.getX() + 13.5f, base - in.getY());
    g.setColour (ink);
    g.setFont (look.fonts->labelFont (12.5f));
    for (int i = 0; i <= 12; ++i)
    {
        const float tx = in.getX() + in.getWidth() * (float) i / 12.0f;
        const bool named = i % 4 == 0;
        const float tall = named ? 5.0f : 3.0f;
        g.fillRect (tx - (named ? 0.9f : 0.5f), base - tall, named ? 1.8f : 1.0f, tall);
        if (named) g.drawText (juce::String (i * 5 - 60), R (34.0f, 12.0f).withCentre ({ tx, base + 6.5f }), juce::Justification::centred, false);
    }
    g.fillRect (in.getX() - 13.5f, base, in.getWidth() + 27.0f, 1.0f);
    g.fillRect (x - 1.4f, in.getY(), 2.8f, base - in.getY());

    // the spark: thicker, brighter and wilder as the exciter works harder
    if (level < 0.03f) return;
    const P a = ballL.translated (ballSize + 2.0f, 0.0f), b = ballR.translated (-ballSize - 2.0f, 0.0f), mid = (a + b) * 0.5f;
    {
        juce::Graphics::ScopedSaveState save (g);
        for (auto ball : { ballL, ballR })      // the glow falls on the wall behind, not on the balls
        {
            juce::Path around;
            around.setUsingNonZeroWinding (false);
            around.addRectangle (picture.expanded (20));
            around.addEllipse (disc (ball, ballSize + 1.0f));
            g.reduceClipRegion (around);
        }
        const float reach = 80.0f + 50.0f * level;
        g.addTransform (juce::AffineTransform::scale (1.0f, 0.68f).translated (mid.x, mid.y));
        g.setGradientFill (juce::ColourGradient (light.withAlpha (0.9f * level), P(), light.withAlpha (0.0f), P (reach, 0.0f), true));
        g.fillEllipse (disc ({}, reach));
    }

    juce::Random rnd (sparkSeed);
    auto bolt = [&] (float wild, int corners)
    {
        juce::Path p;
        p.startNewSubPath (a);
        for (int i = 1; i < corners; ++i)
        {
            const float t = (float) i / (float) corners, swing = std::sin (t * juce::MathConstants<float>::pi);
            p.lineTo (a.x + (b.x - a.x) * t + (rnd.nextFloat() - 0.5f) * 8.0f,
                      a.y + (i % 2 == 0 ? 1.0f : -1.0f) * swing * wild * (0.55f + 0.6f * rnd.nextFloat()));
        }
        p.lineTo (b);
        return p;
    };
    const auto main = bolt (12.0f + 26.0f * level, 8);
    const float thick = 3.0f + 5.0f * level;
    if (level > 0.45f)
    {
        g.setColour (paper);
        for (int i = 0; i < 2; ++i) g.strokePath (bolt (26.0f + 26.0f * level, 6), juce::PathStrokeType (1.5f));
    }
    g.setColour (ink);   g.strokePath (main, juce::PathStrokeType (thick + 4.4f));
    g.setColour (light); g.strokePath (main, juce::PathStrokeType (thick));
    g.setColour (juce::Colours::white.withAlpha (0.85f)); g.strokePath (main, juce::PathStrokeType (thick * 0.28f));
}

void SparkEditor::paint (juce::Graphics& g)
{
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseW));
    scene.paint (g, baseW, baseH, [this] (juce::Graphics& ig) { drawStill (ig); });
    drawSpark (g);
}

void SparkEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseW));
    content.setBounds (0, 0, baseW, baseH);

    presetBox.setBounds (baseW - 236, 12, 216, 28);
    auto r = juce::Rectangle<int> (34, (int) cabTop, baseW - 68, (int) (shelfTop - cabTop)).reduced (20, 0);
    listen.setBounds (r.getX(), 282, 190, 28);
    r = r.withTrimmedTop (74).withTrimmedBottom (8);

    const int cellW = r.getWidth() / 5;
    for (auto* k : { &freq, &drive, &character, &amount, &output })
    {
        auto cell = r.removeFromLeft (cellW);
        k->label.setBounds (cell.removeFromTop (20));
        k->slider.setBounds (cell);
    }
}

void SparkEditor::timerCallback()
{
    const float v = proc.wetPeak.load();
    const float shown = juce::jlimit (0.0f, 1.0f, juce::Decibels::gainToDecibels (v + 1.0e-6f, -60.0f) / 60.0f + 1.0f);
    const bool moved = std::abs (shown - meter) > 0.002f;
    if (! moved && shown < 0.03f) return;      // nothing to show, nothing to draw
    meter = shown;
    sparkSeed = flicker.nextInt();
    const auto toWindow = juce::AffineTransform::scale ((float) getWidth() / (float) baseW);
    repaint (juce::Rectangle<int> (picture).withTrimmedLeft (160).withTrimmedRight (160).transformedBy (toWindow));
    if (moved) repaint (gauge.toNearestInt().transformedBy (toWindow));
}
