#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

//==============================================================================
class MixKingLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MixKingLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStart, float rotaryEnd,
                           juce::Slider&) override;

    juce::Label* createSliderTextBox (juce::Slider&) override;
};

//==============================================================================
class MixKingEditor : public juce::AudioProcessorEditor,
                      private juce::Timer
{
public:
    explicit MixKingEditor (MixKingProcessor&);
    ~MixKingEditor() override;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        juce::Rectangle<int> cell;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    struct Panel
    {
        juce::String title;
        juce::Rectangle<int> bounds;
    };

    void timerCallback() override;
    void updateHover (juce::Point<int> p);
    void drawCrown (juce::Graphics&, juce::Rectangle<float> area);
    void drawMeters (juce::Graphics&);

    MixKingProcessor& proc;
    MixKingLookAndFeel lnf;

    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<Panel> panels;
    juce::ComboBox presetBox;

    juce::Image crownImage;
    juce::Rectangle<int> meterBounds;
    int hover = -1;
    float dispGr = 0.0f, dispPeak = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MixKingEditor)
};
