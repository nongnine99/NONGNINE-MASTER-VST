#include "PluginEditor.h"

using namespace slab;

namespace
{
    constexpr int kW = 1020, kH = 520;

    juce::String dbTxt (double v)
    {
        return (v > 0.04 ? "+" : "") + juce::String (v, 1) + " dB";
    }
    juce::String msTxt (double v)
    {
        return v < 10.0 ? juce::String (v, 1) + " ms" : juce::String (juce::roundToInt (v)) + " ms";
    }
    juce::String pctTxt (double v)  { return juce::String (juce::roundToInt (v)) + " %"; }
    juce::String freqTxt (double v)
    {
        return v >= 1000.0 ? juce::String (v / 1000.0, 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
    }
    juce::String ratioTxt (double v)
    {
        static const char* names[] = { "1.5 : 1", "2 : 1", "4 : 1", "10 : 1" };
        return names[juce::jlimit (0, 3, juce::roundToInt (v))];
    }
}

//==============================================================================
// SlabKnob
//==============================================================================
SlabKnob::SlabKnob (juce::AudioProcessorValueTreeState& apvts, const char* paramId, const juce::String& titleText,
                    juce::Colour capColour, std::function<juce::String (double)> textFn)
    : title (titleText), attachment (apvts, paramId, slider)
{
    addAndMakeVisible (slider);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 18);
    slider.setColour (juce::Slider::rotarySliderFillColourId, capColour);
    slider.setColour (juce::Slider::textBoxTextColourId, col::ink);
    slider.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour (juce::Slider::textBoxHighlightColourId, col::orange.withAlpha (0.4f));
    slider.setMouseDragSensitivity (180);

    // The attachment installs its own text function, so override it afterwards.
    slider.textFromValueFunction = std::move (textFn);
    slider.updateText();
}

void SlabKnob::paint (juce::Graphics& g)
{
    if (auto* l = dynamic_cast<SlabLook*> (&getLookAndFeel()))
    {
        g.setColour (col::ink);
        g.setFont (l->bebas (19.f, 0.10f));
        g.drawText (title, getLocalBounds().removeFromTop (22), juce::Justification::centred, false);
    }
}

void SlabKnob::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (22);
    slider.setBounds (r.withTrimmedBottom (4));
}

//==============================================================================
// LedMeter
//==============================================================================
void LedMeter::push (float v)
{
    if (mode == Level)
    {
        shown = v > shown ? v : juce::jmax (v, shown - 2.2f);
        if (v >= hold)            { hold = v; holdFrames = 28; }
        else if (holdFrames > 0)  { --holdFrames; }
        else                      { hold -= 1.2f; }
    }
    else
    {
        shown = v > shown ? v : juce::jmax (v, shown - 0.7f);
    }
    repaint();
}

void LedMeter::paint (juce::Graphics& g)
{
    auto* look = dynamic_cast<SlabLook*> (&getLookAndFeel());
    auto area = getLocalBounds().toFloat();

    // recessed window
    g.setColour (juce::Colour (0xff14110e));
    g.fillRoundedRectangle (area, 3.f);
    g.setColour (col::brown.withAlpha (0.8f));
    g.drawRoundedRectangle (area.reduced (0.5f), 3.f, 1.2f);

    auto inner = area.reduced (5.f);
    const int numSeg = (mode == Level) ? 24 : 12;
    const float gap = 2.f;
    const float segH = (inner.getHeight() - gap * (float) (numSeg - 1)) / (float) numSeg;
    const float barW = (mode == Level) ? inner.getWidth() * 0.62f : inner.getWidth();
    const float barX = inner.getX();

    for (int i = 0; i < numSeg; ++i)
    {
        float y, dbTop;
        bool lit;
        juce::Colour c;

        if (mode == Level)
        {
            y = inner.getBottom() - (float) (i + 1) * segH - (float) i * gap;
            dbTop = -48.f + (float) (i + 1) * 2.f;
            lit = shown >= dbTop - 2.f + 0.01f;
            c = dbTop <= -12.f ? col::green.brighter (0.35f)
              : dbTop <= -4.f  ? col::yellow
              : dbTop <= -1.f  ? col::orange
                               : juce::Colour (0xffd8402e);
        }
        else
        {
            y = inner.getY() + (float) i * (segH + gap);
            dbTop = (float) (i + 1) * 1.5f;
            lit = shown >= dbTop - 1.5f + 0.01f;
            c = dbTop <= 6.f ? col::orange : juce::Colour (0xffd8402e);
        }

        auto seg = juce::Rectangle<float> (barX, y, barW, segH);
        g.setColour (lit ? c : juce::Colour (0xff2c261f));
        g.fillRoundedRectangle (seg, 1.2f);
        if (lit)
        {
            g.setColour (c.withAlpha (0.22f));
            g.fillRoundedRectangle (seg.expanded (1.5f), 2.f);
        }
    }

    if (mode == Level)
    {
        // peak-hold tick
        const float hy = inner.getBottom() - juce::jlimit (0.f, 1.f, (hold + 48.f) / 48.f) * inner.getHeight();
        g.setColour (col::cream.withAlpha (0.9f));
        g.fillRect (juce::Rectangle<float> (barX, hy - 1.f, barW, 2.f));

        // dB scale
        if (look != nullptr)
        {
            g.setFont (look->barlow (12.f, 0.04f));
            g.setColour (col::sand);
            const int marks[] = { 0, -6, -12, -24, -36, -48 };
            for (int m : marks)
            {
                const float ty = inner.getBottom() - ((float) m + 48.f) / 48.f * inner.getHeight();
                g.drawText (juce::String (m), juce::Rectangle<float> (barX + barW + 3.f, ty - 7.f, inner.getWidth() - barW - 3.f, 14.f),
                            juce::Justification::centredLeft, false);
            }
        }
    }
}

//==============================================================================
// SlabEditor
//==============================================================================
SlabEditor::SlabEditor (SlabAudioProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p),
      kIn    (p.apvts, id::inGain,  "INPUT",     col::black,  dbTxt),
      kLo    (p.apvts, id::loGain,  "LOW",       col::brown,  dbTxt),
      kMid   (p.apvts, id::midGain, "MID",       col::green,  dbTxt),
      kMidF  (p.apvts, id::midFreq, "MID FREQ",  col::blue,   freqTxt),
      kHi    (p.apvts, id::hiGain,  "HIGH",      col::red,    dbTxt),
      kThr   (p.apvts, id::thresh,  "THRESHOLD", col::orange, dbTxt),
      kRatio (p.apvts, id::ratio,   "RATIO",     col::black,  ratioTxt),
      kAtk   (p.apvts, id::attack,  "ATTACK",    col::yellow, msTxt),
      kRel   (p.apvts, id::release, "RELEASE",   col::yellow, msTxt),
      kMix   (p.apvts, id::mix,     "MIX",       col::black,  pctTxt),
      kHeat  (p.apvts, id::heat,    "HEAT",      col::red,    pctTxt),
      kWidth (p.apvts, id::width,   "WIDTH",     col::blue,   pctTxt),
      kPush  (p.apvts, id::push,    "PUSH",      col::green,  pctTxt),
      kCeil  (p.apvts, id::ceiling, "CEILING",   col::orange, dbTxt),
      kOut   (p.apvts, id::outGain, "OUTPUT",    col::black,  dbTxt),
      bypassAtt (p.apvts, id::bypass, bypassBtn)
{
    setLookAndFeel (&look);
    setSize (kW, kH);
    setResizable (false, false);

    for (auto* k : { &kIn, &kLo, &kMid, &kMidF, &kHi, &kThr, &kRatio, &kAtk, &kRel, &kMix,
                     &kHeat, &kWidth, &kPush, &kCeil, &kOut })
        addAndMakeVisible (*k);

    addAndMakeVisible (mIn);
    addAndMakeVisible (mOut);
    addAndMakeVisible (mGr);

    for (int i = 0; i < kNumPresets; ++i)
        presetBox.addItem (juce::String (i + 1).paddedLeft ('0', 2) + "   " + juce::String (juce::CharPointer_UTF8 (kPresets[i].name)), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.setJustificationType (juce::Justification::centredLeft);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedId() - 1); };
    addAndMakeVisible (presetBox);

    prevBtn.onClick = [this] { stepPreset (-1); };
    nextBtn.onClick = [this] { stepPreset (+1); };
    addAndMakeVisible (prevBtn);
    addAndMakeVisible (nextBtn);

    bypassBtn.setClickingTogglesState (true);
    bypassBtn.setColour (juce::TextButton::buttonOnColourId, col::red);
    bypassBtn.setColour (juce::TextButton::textColourOnId, col::cream);
    addAndMakeVisible (bypassBtn);

    buildGrain();
    startTimerHz (30);
}

SlabEditor::~SlabEditor()
{
    setLookAndFeel (nullptr);
}

void SlabEditor::stepPreset (int delta)
{
    int idx = presetBox.getSelectedId() - 1;
    if (idx < 0) idx = 0;
    idx = (idx + delta + kNumPresets) % kNumPresets;
    presetBox.setSelectedId (idx + 1, juce::sendNotificationSync);
}

void SlabEditor::timerCallback()
{
    mIn.push  (juce::Decibels::gainToDecibels (proc.inPeak.exchange  (0.f), -100.f));
    mOut.push (juce::Decibels::gainToDecibels (proc.outPeak.exchange (0.f), -100.f));
    mGr.push  (proc.grPeakDb.exchange (0.f));
}

void SlabEditor::buildGrain()
{
    grain = juce::Image (juce::Image::ARGB, kW, kH, true);
    juce::Image::BitmapData bd (grain, juce::Image::BitmapData::writeOnly);
    juce::Random rng (9);

    for (int y = 0; y < kH; ++y)
        for (int x = 0; x < kW; ++x)
        {
            const int r = rng.nextInt (100);
            if (r < 20)
                bd.setPixelColour (x, y, juce::Colour::fromRGBA (40, 28, 14, (juce::uint8) (5 + rng.nextInt (26))));
            else if (r > 95)
                bd.setPixelColour (x, y, juce::Colour::fromRGBA (255, 250, 230, (juce::uint8) (6 + rng.nextInt (14))));
        }
}

//==============================================================================
void SlabEditor::resized()
{
    const int headerH = 96;
    const int footerH = 34;
    const int bodyTop = headerH + 9 + 10;

    // header controls
    prevBtn.setBounds   (400, 34, 36, 36);
    presetBox.setBounds (442, 34, 290, 36);
    nextBtn.setBounds   (738, 34, 36, 36);
    bypassBtn.setBounds (getWidth() - 150, 34, 120, 36);
    presetLabelRect = { 442, 14, 290, 18 };

    // body sections
    const int widths[6] = { 104, 200, 320, 108, 108, 104 };
    const char* names[6] = { "INPUT", "TONE", "GLUE COMPRESSOR", "COLOR", "MAXIMIZER", "OUTPUT" };
    const int gap = 8;
    int total = gap * 5;
    for (int w : widths) total += w;

    int x = (getWidth() - total) / 2;
    const int bodyH = getHeight() - bodyTop - footerH;

    for (int i = 0; i < 6; ++i)
    {
        sections[(size_t) i].title  = names[i];
        sections[(size_t) i].bounds = { x, bodyTop, widths[i], bodyH };
        x += widths[i] + gap;
    }

    auto content = [this] (int s)
    {
        return sections[(size_t) s].bounds.withTrimmedTop (28).reduced (4, 4);
    };
    auto cell = [] (juce::Rectangle<int> c, int cols, int col, int row)
    {
        const int cw = c.getWidth() / cols, ch = c.getHeight() / 2;
        return juce::Rectangle<int> (c.getX() + col * cw, c.getY() + row * ch, cw, ch);
    };

    // INPUT
    { auto c = content (0); kIn.setBounds (cell (c, 1, 0, 0)); mIn.setBounds (cell (c, 1, 0, 1).withTrimmedTop (22).reduced (18, 8)); }

    // TONE (2 x 2)
    {
        auto c = content (1);
        kLo.setBounds   (cell (c, 2, 0, 0));
        kMid.setBounds  (cell (c, 2, 1, 0));
        kHi.setBounds   (cell (c, 2, 0, 1));
        kMidF.setBounds (cell (c, 2, 1, 1));
    }

    // GLUE (3 x 2)
    {
        auto c = content (2);
        kThr.setBounds   (cell (c, 3, 0, 0));
        kRatio.setBounds (cell (c, 3, 1, 0));
        kMix.setBounds   (cell (c, 3, 2, 0));
        kAtk.setBounds   (cell (c, 3, 0, 1));
        kRel.setBounds   (cell (c, 3, 1, 1));
        mGr.setBounds    (cell (c, 3, 2, 1).withTrimmedTop (22).reduced (26, 8));
    }

    // COLOR / MAXIMIZER
    { auto c = content (3); kHeat.setBounds  (cell (c, 1, 0, 0)); kWidth.setBounds (cell (c, 1, 0, 1)); }
    { auto c = content (4); kPush.setBounds  (cell (c, 1, 0, 0)); kCeil.setBounds  (cell (c, 1, 0, 1)); }

    // OUTPUT
    { auto c = content (5); kOut.setBounds (cell (c, 1, 0, 0)); mOut.setBounds (cell (c, 1, 0, 1).withTrimmedTop (22).reduced (18, 8)); }
}

//==============================================================================
void SlabEditor::paint (juce::Graphics& g)
{
    auto* l = &look;
    const int W = getWidth(), H = getHeight();

    // aged cream body + grain + vignette
    g.fillAll (col::panel);
    g.drawImageAt (grain, 0, 0);
    g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, W * 0.5f, H * 0.55f,
                                             juce::Colour (0x40301e08), 0.f, 0.f, true));
    g.fillRect (getLocalBounds());

    // header
    g.setColour (col::header);
    g.fillRect (0, 0, W, 96);
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.fillRect (0, 0, W, 2);

    // console colour stripes
    g.setColour (col::orange); g.fillRect (0, 96, W, 3);
    g.setColour (col::yellow); g.fillRect (0, 99, W, 3);
    g.setColour (col::red);    g.fillRect (0, 102, W, 3);

    // logo
    {
        auto f = l->bebas (66.f, 0.05f);
        g.setFont (f);
        const juce::String a = "SLAB", b = "-9";
        juce::GlyphArrangement ga;
        ga.addLineOfText (f, a, 0.f, 0.f);
        const float aw = ga.getBoundingBox (0, -1, true).getWidth();
        g.setColour (col::cream);
        g.drawText (a, juce::Rectangle<float> (26.f, 4.f, aw + 4.f, 70.f), juce::Justification::centredLeft, false);
        g.setColour (col::orange);
        g.drawText (b, juce::Rectangle<float> (26.f + aw, 4.f, 100.f, 70.f), juce::Justification::centredLeft, false);

        g.setColour (col::sand);
        g.setFont (l->barlow (17.f, 0.32f));
        g.drawText ("BY  NONGNINE", juce::Rectangle<int> (30, 68, 210, 20), juce::Justification::centredLeft, false);

        g.setColour (col::cream.withAlpha (0.55f));
        g.setFont (l->barlow (13.f, 0.22f));
        g.drawText ("MASTERING CONSOLE", juce::Rectangle<int> (205, 22, 190, 18), juce::Justification::centredLeft, false);
        g.setColour (col::brown);
        g.drawLine (206.f, 44.f, 380.f, 44.f, 1.f);
    }

    g.setColour (col::sand);
    g.setFont (l->barlow (13.f, 0.30f));
    g.drawText ("PRESET", presetLabelRect, juce::Justification::centredLeft, false);

    // sections
    for (const auto& s : sections)
    {
        auto b = s.bounds.toFloat();

        g.setColour (juce::Colours::white.withAlpha (0.18f));
        g.fillRoundedRectangle (b.translated (0.f, 1.5f), 5.f);          // engraved highlight
        g.setColour (col::panelDk.withAlpha (0.55f));
        g.fillRoundedRectangle (b, 5.f);
        g.setColour (col::ink.withAlpha (0.65f));
        g.drawRoundedRectangle (b.reduced (0.5f), 5.f, 1.4f);

        auto bar = b.withHeight (26.f).reduced (3.f, 3.f);
        g.setColour (col::ink);
        g.fillRoundedRectangle (bar, 3.f);
        g.setColour (col::cream);
        g.setFont (l->bebas (17.f, 0.16f));
        g.drawText (s.title, bar, juce::Justification::centred, false);
    }

    // meter titles (same style as the knob titles)
    {
        g.setColour (col::ink);
        g.setFont (l->bebas (19.f, 0.10f));
        auto title = [&g] (const juce::String& txt, juce::Rectangle<int> b)
        {
            g.drawText (txt, b.getX() - 30, b.getY() - 30, b.getWidth() + 60, 22, juce::Justification::centred, false);
        };
        title ("IN",        mIn.getBounds());
        title ("GAIN RED.", mGr.getBounds());
        title ("OUT",       mOut.getBounds());
    }

    // corner screws
    auto screw = [&g] (float cx, float cy, float rot)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb9b09a), cx - 4.f, cy - 4.f,
                                                 juce::Colour (0xff4b4538), cx + 4.f, cy + 5.f, false));
        g.fillEllipse (cx - 6.f, cy - 6.f, 12.f, 12.f);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawEllipse (cx - 6.f, cy - 6.f, 12.f, 12.f, 1.f);
        const float dx = std::cos (rot) * 4.f, dy = std::sin (rot) * 4.f;
        g.drawLine (cx - dx, cy - dy, cx + dx, cy + dy, 1.6f);
    };
    const float ye = (float) H - 17.f;
    screw (14.f, 118.f, 0.6f);          screw ((float) W - 14.f, 118.f, 2.1f);
    screw (14.f, ye, 1.9f);             screw ((float) W - 14.f, ye, 0.2f);

    // footer
    g.setColour (col::ink.withAlpha (0.75f));
    g.setFont (l->barlow (14.f, 0.26f));
    g.drawText ("SLAB-9  /  NONGNINE  /  VST3  /  2X OVERSAMPLED", 40, H - 30, 520, 22, juce::Justification::centredLeft, false);
    g.drawText ("V1.0", W - 120, H - 30, 80, 22, juce::Justification::centredRight, false);
}
