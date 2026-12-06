#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "DSP.h"
#include "Params.h"

class MixKingProcessor : public juce::AudioProcessor
{
public:
    MixKingProcessor();
    ~MixKingProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Mix King"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    // Host-facing programs stay at 1 so hosts never overwrite saved settings.
    // Factory presets are applied from the editor's preset menu instead.
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    int getNumPresets() const { return (int) mk::presets().size(); }
    juce::String getPresetName (int i) const { return mk::presets()[(size_t) i].name; }
    void applyPreset (int index);

    juce::AudioProcessorValueTreeState apvts;

    // Read by the editor's meters
    std::atomic<float> grMeter { 0.0f };   // compressor gain reduction in dB (<= 0)
    std::atomic<float> outPeak { 0.0f };   // output peak, linear

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    mk::Biquad hpfA, hpfB, eqMud, eqBass, eqPres, eqTreb, eqAir;
    mk::Biquad dsHP, distLP, dlyLP, revHP;
    mk::DelayLine delayLine, preDelay;
    juce::Reverb reverb;

    juce::AudioBuffer<float> work, dry, wet;
    juce::SmoothedValue<float> inSm, outSm, mixSm, dlySm;

    double sampleRate = 44100.0;
    float grState = 0.0f;
    float dsHEnv = 0.0f, dsFEnv = 0.0f;
    float limGain = 1.0f;
    float crushPhase = 0.0f, holdL = 0.0f, holdR = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MixKingProcessor)
};
