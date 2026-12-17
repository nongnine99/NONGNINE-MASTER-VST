#pragma once

#include "PluginProcessor.h"
#include "SlabLookAndFeel.h"

//==============================================================================
// One rotary knob with its title (drawn in Bebas) and an attached parameter.
class SlabKnob : public juce::Component
{
public:
    SlabKnob (juce::AudioProcessorValueTreeState& apvts, const char* paramId, const juce::String& titleText,
              juce::Colour capColour, std::function<juce::String (double)> textFn);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::String title;
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::AudioProcessorValueTreeState::SliderAttachment attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SlabKnob)
};

//==============================================================================
// Segmented LED ladder. Level mode = peak dB meter, GR mode = gain reduction.
class LedMeter : public juce::Component
{
public:
    enum Mode { Level, GainReduction };
    explicit LedMeter (Mode m) : mode (m) {}

    void push (float valueDb);   // Level: peak in dBFS.  GR: reduction in dB (positive)
    void paint (juce::Graphics&) override;

private:
    Mode mode;
    float shown = -100.f, hold = -100.f;
    int holdFrames = 0;
};

//==============================================================================
class SlabEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SlabEditor (SlabAudioProcessor&);
    ~SlabEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void buildGrain();
    void stepPreset (int delta);

    SlabAudioProcessor& proc;
    SlabLook look;

    SlabKnob kIn, kLo, kMid, kMidF, kHi, kThr, kRatio, kAtk, kRel, kMix, kHeat, kWidth, kPush, kCeil, kOut;
    LedMeter mIn { LedMeter::Level }, mOut { LedMeter::Level }, mGr { LedMeter::GainReduction };

    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, bypassBtn { "BYPASS" };
    juce::AudioProcessorValueTreeState::ButtonAttachment bypassAtt;

    struct Section { juce::String title; juce::Rectangle<int> bounds; };
    std::array<Section, 6> sections;

    juce::Rectangle<int> presetLabelRect;
    juce::Image grain;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SlabEditor)
};
