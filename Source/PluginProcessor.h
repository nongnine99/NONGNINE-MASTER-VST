#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>
#include "Presets.h"

//==============================================================================
// SLAB-9  -  Mastering Console  -  by NONGNINE
//
// Signal flow:
//   INPUT -> 3-band TONE EQ -> GLUE COMP (stereo linked, parallel mix)
//         -> WIDTH (M/S) -> [2x oversampled: HEAT saturation -> PUSH/CEILING maximizer]
//         -> OUTPUT
//==============================================================================
class SlabAudioProcessor : public juce::AudioProcessor
{
public:
    SlabAudioProcessor();
    ~SlabAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SLAB-9"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override                         { return slab::kNumPresets; }
    int getCurrentProgram() override                      { return currentPreset; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    juce::AudioProcessorValueTreeState apvts;

    // Meters (linear peak / dB reduction). The editor reads and resets them.
    std::atomic<float> inPeak { 0.f }, outPeak { 0.f }, grPeakDb { 0.f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    void processChunk (juce::AudioBuffer<float>& buffer, int numCh);
    void updateEq (bool force);

    // parameter handles
    std::atomic<float> *pIn = nullptr, *pLo = nullptr, *pMid = nullptr, *pMidF = nullptr, *pHi = nullptr,
                       *pThr = nullptr, *pRatio = nullptr, *pAtk = nullptr, *pRel = nullptr, *pMix = nullptr,
                       *pHeat = nullptr, *pWidth = nullptr, *pPush = nullptr, *pCeil = nullptr, *pOut = nullptr;
    juce::AudioParameterBool* bypassParam = nullptr;

    int currentPreset = 0;
    double sr = 44100.0;
    int maxBlock = 512;

    // EQ
    using Coeffs = juce::dsp::IIR::Coefficients<float>;
    juce::dsp::IIR::Filter<float> loF[2], midF[2], hiF[2];
    float lastLo = -999.f, lastMid = -999.f, lastMidF = -999.f, lastHi = -999.f;

    // compressor state
    float grState = 0.f;       // smoothed gain (dB, <= 0)
    float hpLp[2] { 0.f, 0.f };
    float hpA = 0.01f;

    // smoothers
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> inSm, outSm, mixSm, widthSm, heatSm, pushSm;

    juce::dsp::Oversampling<float> oversampling { 2, 1,
        juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SlabAudioProcessor)
};
