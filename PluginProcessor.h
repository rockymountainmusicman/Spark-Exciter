#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Adaa.h"

// Spark Exciter - harmonic exciter.
// Signal flow:  input -> high-pass (Frequency) -> Drive -> saturator (Character: odd <-> even harmonics; alias-suppressed with ADAA, no oversampling)
//               -> DC removed -> Amount -> added to the untouched (phase-matched) input -> Output
// The high-pass is one gentle 12 dB per octave filter, as in the classic hardware exciters. It turns the phase so little
// that the sum with the dry signal only dips gently below Frequency (1.5 dB at the default settings). The original filter (the "steep" parameter) is a
// 48 dB per octave pair around the saturator; it turns the phase far enough to cancel the dry signal above Frequency
// (28 dB deep near 5.6 kHz at the default settings). It stays only so songs saved with it sound the same.
class SparkProcessor : public juce::AudioProcessor
{
public:
    SparkProcessor();
    ~SparkProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Spark Exciter"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // factory presets (applied by the editor; they start from the default values and never touch the output trim)
    int getNumPresets() const;
    juce::String getPresetName (int index) const;
    void applyPreset (int index);
    juce::AudioProcessorValueTreeState apvts;

    std::atomic<float> wetPeak { 0.0f };   // for the editor's activity meter

private:
    void processChunk (juce::dsp::AudioBlock<float> block);

    static constexpr int kMaxChannels = 2;

    // second-order high-pass (12 dB per octave), topology-preserving. The Q was fitted to captures of a hardware exciter.
    struct GentleHighPass
    {
        static constexpr double kQ = 0.61;
        double g = 0.0, k = 1.0 / kQ, a1 = 1.0, s1 = 0.0, s2 = 0.0;
        void set (double hz, double fs) { g = std::tan (juce::MathConstants<double>::pi * hz / fs); a1 = 1.0 / (1.0 + g * (g + k)); }
        void reset() { s1 = s2 = 0.0; }
        double process (double x)
        {
            const double hp = (x - (g + k) * s1 - s2) * a1;
            const double bp = g * hp + s1;  s1 = g * hp + bp;
            const double lp = g * bp + s2;  s2 = g * bp + lp;
            return hp;
        }
    };
    // removes the saturator's DC without turning the phase of anything audible
    struct DcBlocker
    {
        double r = 0.997, x1 = 0.0, y1 = 0.0;
        void set (double fs) { r = std::exp (-juce::MathConstants<double>::twoPi * 20.0 / fs); }
        void reset() { x1 = y1 = 0.0; }
        double process (double x) { y1 = x - x1 + r * y1; x1 = x; return y1; }
    };
    GentleHighPass gentle[kMaxChannels];
    DcBlocker dcBlock[kMaxChannels];
    juce::dsp::LinkwitzRileyFilter<float> hpIn, hpOut;       // the original steep pair
    bool steepNow = false;
    // tanh (x + b) - tanh (b): the saturator with the character's bias, its resting point at zero
    struct BiasedTanh
    {
        double b = 0.0, tb = 0.0;
        void set (double bias) { b = bias; tb = std::tanh (bias); }
        double f  (double x) const { return std::tanh (x + b) - tb; }
        double F1 (double x) const { return ufx::adaa::logCosh (x + b) - tb * x; }
        double F2 (double x) const { return ufx::adaa::logCoshIntegral (x + b) - 0.5 * tb * x * x; }
    };
    // The saturator, alias-suppressed without oversampling (see Adaa.h): ADAA on the band below kSplitHz, whose new
    // harmonics are the ones that can be heard; above it, where every new harmonic would land past 20 kHz and fold
    // back as aliasing, the band is only squashed as the saturator would squash it.
    static constexpr double kSplitHz = 8000.0;
    ufx::adaa::SplitShaper<BiasedTanh> sat[kMaxChannels];
    double satBias = -1.0;                                    // the bias the saturator curves were built for
    ufx::adaa::LinearMatch dryMatch[kMaxChannels];           // the dry side through the saturator's linear response

    juce::AudioBuffer<float> dryBuf, wetBuf;
    juce::SmoothedValue<float> driveSm, amountSm, outSm, biasSm;

    std::atomic<float>* pFreq = nullptr;
    std::atomic<float>* pDrive = nullptr;
    std::atomic<float>* pChar = nullptr;
    std::atomic<float>* pAmount = nullptr;
    std::atomic<float>* pOut = nullptr;
    std::atomic<float>* pListen = nullptr;
    std::atomic<float>* pSteep = nullptr;

    double sr = 44100.0;
    int maxBlock = 512;
    float lastFreq = -1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SparkProcessor)
};
