#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace slab;

namespace
{
    using APF   = juce::AudioParameterFloat;
    using Range = juce::NormalisableRange<float>;

    constexpr float kRatios[4] = { 1.5f, 2.f, 4.f, 10.f };

    inline float softClip (float t) noexcept
    {
        // t / (1 + t^4)^(1/4)  - smooth limiter curve, asymptote = +-1
        float a = t * t;
        a *= a;
        return t / std::sqrt (std::sqrt (1.0f + a));
    }
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout SlabAudioProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    auto addF = [&p] (const char* pid, const char* name, Range r, float def, const char* unit)
    {
        p.push_back (std::make_unique<APF> (juce::ParameterID { pid, 1 }, name, r, def,
                                            juce::AudioParameterFloatAttributes().withLabel (unit)));
    };

    addF (id::inGain,  "Input",        Range (-12.f, 12.f, 0.01f),        0.f,    "dB");
    addF (id::loGain,  "Low",          Range (-10.f, 10.f, 0.01f),        0.f,    "dB");
    addF (id::midGain, "Mid",          Range (-10.f, 10.f, 0.01f),        0.f,    "dB");
    addF (id::midFreq, "Mid Freq",     Range (200.f, 6000.f, 1.f, 0.4f),  1000.f, "Hz");
    addF (id::hiGain,  "High",         Range (-10.f, 10.f, 0.01f),        0.f,    "dB");
    addF (id::thresh,  "Threshold",    Range (-40.f, 0.f, 0.1f),          0.f,    "dB");

    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { id::ratio, 1 }, "Ratio",
        juce::StringArray { "1.5:1", "2:1", "4:1", "10:1" }, 1));

    addF (id::attack,  "Attack",       Range (0.1f, 30.f, 0.01f, 0.4f),   10.f,   "ms");
    addF (id::release, "Release",      Range (50.f, 1200.f, 1.f, 0.5f),   300.f,  "ms");
    addF (id::mix,     "Comp Mix",     Range (0.f, 100.f, 0.1f),          100.f,  "%");
    addF (id::heat,    "Heat",         Range (0.f, 100.f, 0.1f),          0.f,    "%");
    addF (id::width,   "Width",        Range (0.f, 200.f, 0.1f),          100.f,  "%");
    addF (id::push,    "Push",         Range (0.f, 100.f, 0.1f),          0.f,    "%");
    addF (id::ceiling, "Ceiling",      Range (-6.f, 0.f, 0.01f),          -0.3f,  "dB");
    addF (id::outGain, "Output",       Range (-12.f, 12.f, 0.01f),        0.f,    "dB");

    p.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id::bypass, 1 }, "Bypass", false));

    return { p.begin(), p.end() };
}

//==============================================================================
SlabAudioProcessor::SlabAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SLAB9_STATE", createLayout())
{
    pIn    = apvts.getRawParameterValue (id::inGain);
    pLo    = apvts.getRawParameterValue (id::loGain);
    pMid   = apvts.getRawParameterValue (id::midGain);
    pMidF  = apvts.getRawParameterValue (id::midFreq);
    pHi    = apvts.getRawParameterValue (id::hiGain);
    pThr   = apvts.getRawParameterValue (id::thresh);
    pRatio = apvts.getRawParameterValue (id::ratio);
    pAtk   = apvts.getRawParameterValue (id::attack);
    pRel   = apvts.getRawParameterValue (id::release);
    pMix   = apvts.getRawParameterValue (id::mix);
    pHeat  = apvts.getRawParameterValue (id::heat);
    pWidth = apvts.getRawParameterValue (id::width);
    pPush  = apvts.getRawParameterValue (id::push);
    pCeil  = apvts.getRawParameterValue (id::ceiling);
    pOut   = apvts.getRawParameterValue (id::outGain);

    bypassParam = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter (id::bypass));
}

bool SlabAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    if (in != out) return false;
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

//==============================================================================
void SlabAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    maxBlock = juce::jmax (1, samplesPerBlock);

    oversampling.reset();
    oversampling.initProcessing ((size_t) maxBlock);
    setLatencySamples (juce::roundToInt (oversampling.getLatencyInSamples()));

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) maxBlock, 1 };
    for (int c = 0; c < 2; ++c)
    {
        loF[c].prepare (spec);  midF[c].prepare (spec);  hiF[c].prepare (spec);
        loF[c].reset();         midF[c].reset();         hiF[c].reset();
    }
    updateEq (true);

    grState = 0.f;
    hpLp[0] = hpLp[1] = 0.f;
    hpA = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 100.0f / (float) sr);

    const double ramp = 0.03;
    inSm.reset (sr, ramp);    inSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pIn->load()));
    outSm.reset (sr, ramp);   outSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOut->load()));
    mixSm.reset (sr, ramp);   mixSm.setCurrentAndTargetValue (pMix->load() * 0.01f);
    widthSm.reset (sr, ramp); widthSm.setCurrentAndTargetValue (pWidth->load() * 0.01f);
    heatSm.reset (sr, ramp);  heatSm.setCurrentAndTargetValue (pHeat->load() * 0.01f);
    pushSm.reset (sr, ramp);  pushSm.setCurrentAndTargetValue (pPush->load() * 0.01f);
}

void SlabAudioProcessor::updateEq (bool force)
{
    const float lg = pLo->load(), mg = pMid->load(), mf = pMidF->load(), hg = pHi->load();
    if (! force && lg == lastLo && mg == lastMid && mf == lastMidF && hg == lastHi)
        return;

    lastLo = lg; lastMid = mg; lastMidF = mf; lastHi = hg;

    const float nyq = 0.45f * (float) sr;
    auto lc = Coeffs::makeLowShelf  (sr, juce::jmin (100.f, nyq),  0.7f, juce::Decibels::decibelsToGain (lg));
    auto mc = Coeffs::makePeakFilter(sr, juce::jmin (mf, nyq),     0.8f, juce::Decibels::decibelsToGain (mg));
    auto hc = Coeffs::makeHighShelf (sr, juce::jmin (9000.f, nyq), 0.7f, juce::Decibels::decibelsToGain (hg));

    for (int c = 0; c < 2; ++c)
    {
        loF[c].coefficients  = lc;
        midF[c].coefficients = mc;
        hiF[c].coefficients  = hc;
    }
}

//==============================================================================
void SlabAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int n = buffer.getNumSamples();

    for (int c = numCh; c < buffer.getNumChannels(); ++c)
        buffer.clear (c, 0, n);

    if (numCh == 0 || n == 0)
        return;

    updateEq (false);

    inSm.setTargetValue    (juce::Decibels::decibelsToGain (pIn->load()));
    outSm.setTargetValue   (juce::Decibels::decibelsToGain (pOut->load()));
    mixSm.setTargetValue   (pMix->load()   * 0.01f);
    widthSm.setTargetValue (pWidth->load() * 0.01f);
    heatSm.setTargetValue  (pHeat->load()  * 0.01f);
    pushSm.setTargetValue  (pPush->load()  * 0.01f);

    for (int start = 0; start < n; start += maxBlock)
    {
        const int len = juce::jmin (maxBlock, n - start);
        juce::AudioBuffer<float> chunk (buffer.getArrayOfWritePointers(), numCh, start, len);
        processChunk (chunk, numCh);
    }
}

void SlabAudioProcessor::processChunk (juce::AudioBuffer<float>& buf, int numCh)
{
    const int len = buf.getNumSamples();
    float* d[2] = { buf.getWritePointer (0), numCh > 1 ? buf.getWritePointer (1) : nullptr };

    // ---- compressor settings
    const float thr      = pThr->load();
    const int   ratioIdx = juce::jlimit (0, 3, (int) std::lround (pRatio->load()));
    const float ratio    = kRatios[ratioIdx];
    const float invR     = 1.0f / ratio;
    const float knob     = 6.0f; // soft knee width, dB
    const float atkCoef  = std::exp (-1.0f / (0.001f * pAtk->load() * (float) sr));
    const float relCoef  = std::exp (-1.0f / (0.001f * pRel->load() * (float) sr));
    const float makeup   = 0.4f * (-thr) * (1.0f - invR);

    float inPk = 0.f, maxGr = 0.f;

    // ---- stage 1: input -> EQ -> glue comp -> width (base rate)
    for (int i = 0; i < len; ++i)
    {
        const float g = inSm.getNextValue();
        float s[2] = { 0.f, 0.f };
        float det = 0.f;

        for (int c = 0; c < numCh; ++c)
        {
            float x = d[c][i] * g;
            inPk = juce::jmax (inPk, std::abs (x));

            x = loF[c].processSample (x);
            x = midF[c].processSample (x);
            x = hiF[c].processSample (x);
            s[c] = x;

            // detector: gentle 100 Hz high-pass so the 808 doesn't pump the whole mix
            hpLp[c] += hpA * (x - hpLp[c]);
            det = juce::jmax (det, std::abs (x - hpLp[c]));
        }

        const float lvDb = juce::Decibels::gainToDecibels (det, -120.0f);
        const float over = lvDb - thr;
        float gainDb;
        if (2.0f * over < -knob)            gainDb = 0.0f;
        else if (2.0f * std::abs (over) <= knob)
        {
            const float t = over + knob * 0.5f;
            gainDb = (invR - 1.0f) * t * t / (2.0f * knob);
        }
        else                                gainDb = (invR - 1.0f) * over;

        const float coef = gainDb < grState ? atkCoef : relCoef;
        grState = coef * grState + (1.0f - coef) * gainDb;
        maxGr = juce::jmax (maxGr, -grState);

        const float lin = juce::Decibels::decibelsToGain (grState + makeup);
        const float mixV = mixSm.getNextValue();
        const float wetGain = 1.0f + mixV * (lin - 1.0f); // dry*(1-mix) + dry*lin*mix

        for (int c = 0; c < numCh; ++c)
            s[c] *= wetGain;

        const float wd = widthSm.getNextValue();
        if (numCh == 2)
        {
            const float m  = 0.5f * (s[0] + s[1]);
            const float sd = 0.5f * (s[0] - s[1]) * wd;
            s[0] = m + sd;
            s[1] = m - sd;
        }

        for (int c = 0; c < numCh; ++c)
            d[c][i] = s[c];
    }

    // ---- stage 2: heat + maximizer at 2x oversampling
    {
        const float h0 = heatSm.getCurrentValue();
        const float h1 = heatSm.skip (len);
        const float p0 = pushSm.getCurrentValue();
        const float p1 = pushSm.skip (len);
        const float ceilLin = juce::Decibels::decibelsToGain (pCeil->load());

        juce::dsp::AudioBlock<float> block (buf);
        auto up = oversampling.processSamplesUp (block);
        const size_t upLen = up.getNumSamples();
        const float inv = 1.0f / (float) upLen;

        for (size_t c = 0; c < up.getNumChannels(); ++c)
        {
            float* x = up.getChannelPointer (c);
            for (size_t i = 0; i < upLen; ++i)
            {
                const float f = (float) i * inv;
                const float heat = h0 + (h1 - h0) * f;
                const float push = p0 + (p1 - p0) * f;

                float v = x[i];

                if (heat > 0.0001f)
                {
                    const float drive = 1.0f + 5.0f * heat;
                    const float bias  = 0.12f * heat;
                    const float wet   = (std::tanh (drive * v + bias) - std::tanh (bias)) / drive;
                    v += (wet - v) * heat;
                }

                const float pushGain = juce::Decibels::decibelsToGain (10.0f * push);
                v = ceilLin * softClip ((v * pushGain) / ceilLin);
                x[i] = juce::jlimit (-ceilLin, ceilLin, v);
            }
        }

        oversampling.processSamplesDown (block);
    }

    // ---- stage 3: output gain + meters
    float outPk = 0.f;
    for (int i = 0; i < len; ++i)
    {
        const float og = outSm.getNextValue();
        for (int c = 0; c < numCh; ++c)
        {
            d[c][i] *= og;
            outPk = juce::jmax (outPk, std::abs (d[c][i]));
        }
    }

    inPeak.store   (juce::jmax (inPeak.load   (std::memory_order_relaxed), inPk),  std::memory_order_relaxed);
    outPeak.store  (juce::jmax (outPeak.load  (std::memory_order_relaxed), outPk), std::memory_order_relaxed);
    grPeakDb.store (juce::jmax (grPeakDb.load (std::memory_order_relaxed), maxGr), std::memory_order_relaxed);
}

//==============================================================================
void SlabAudioProcessor::setCurrentProgram (int index)
{
    index = juce::jlimit (0, kNumPresets - 1, index);
    currentPreset = index;

    const auto& pr = kPresets[index];
    for (int i = 0; i < kNumPresetParams; ++i)
        if (auto* prm = apvts.getParameter (kPresetParamOrder[i]))
            prm->setValueNotifyingHost (prm->convertTo0to1 (pr.v[i]));
}

const juce::String SlabAudioProcessor::getProgramName (int index)
{
    if (index < 0 || index >= kNumPresets) return {};
    return kPresets[index].name;
}

void SlabAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void SlabAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            currentPreset = juce::jlimit (0, kNumPresets - 1, (int) vt.getProperty ("preset", 0));
            apvts.replaceState (vt);
        }
    }
}

juce::AudioProcessorEditor* SlabAudioProcessor::createEditor()
{
    return new SlabEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SlabAudioProcessor();
}
