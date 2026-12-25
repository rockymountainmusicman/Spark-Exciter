#pragma once
#include "PluginProcessor.h"
#include "Engraved.h"

// The panel, after the plugin's icon: a spark jumping between two brass balls on a laboratory bench. The spark is the exciter's
// level, and so is the gauge.
class SparkEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SparkEditor (SparkProcessor&);
    ~SparkEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    engraved::Look look { { engraved::colour::salmon, engraved::colour::steel,
                            juce::Colour (0xff7c4a38), juce::Colour (0xff9a6249), 0 } };   // brown bakelite knobs; must stay the first member

    static constexpr int baseW = 760, baseH = 536;
    juce::Component content;     // all controls live here and are scaled to the window size
    engraved::Still scene;
    juce::Typeface::Ptr nameFace;

    juce::ComboBox presetBox;

    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };

    void setupKnob (Knob&, const juce::String& id, const juce::String& title, const juce::String& suffix, int decimals);
    void drawStill (juce::Graphics&);
    void drawSpark (juce::Graphics&);

    SparkProcessor& proc;
    Knob freq, drive, character, amount, output;
    juce::ToggleButton listen { "Listen (exciter only)" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> listenAtt;
    float meter = 0.0f;
    juce::Random flicker;
    int sparkSeed = 1;
};
