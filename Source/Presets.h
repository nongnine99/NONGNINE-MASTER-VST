#pragma once

// SLAB-9 by NONGNINE
// Parameter IDs + factory presets.

namespace slab
{
namespace id
{
    inline constexpr const char* inGain  = "in_gain";
    inline constexpr const char* loGain  = "lo_gain";
    inline constexpr const char* midGain = "mid_gain";
    inline constexpr const char* midFreq = "mid_freq";
    inline constexpr const char* hiGain  = "hi_gain";
    inline constexpr const char* thresh  = "comp_thresh";
    inline constexpr const char* ratio   = "comp_ratio";
    inline constexpr const char* attack  = "comp_attack";
    inline constexpr const char* release = "comp_release";
    inline constexpr const char* mix     = "comp_mix";
    inline constexpr const char* heat    = "heat";
    inline constexpr const char* width   = "width";
    inline constexpr const char* push    = "push";
    inline constexpr const char* ceiling = "ceiling";
    inline constexpr const char* outGain = "out_gain";
    inline constexpr const char* bypass  = "bypass";
}

constexpr int kNumPresetParams = 15;

// Order of the values inside every Preset below.
inline constexpr const char* kPresetParamOrder[kNumPresetParams] = {
    id::inGain, id::loGain, id::midGain, id::midFreq, id::hiGain,
    id::thresh, id::ratio,  id::attack,  id::release, id::mix,
    id::heat,   id::width,  id::push,    id::ceiling, id::outGain
};

struct Preset
{
    const char* name;
    //  in    lo    mid   midHz  hi   thr   ratio atk   rel   mix  heat  width push  ceil  out
    //  dB    dB    dB    Hz     dB   dB    idx   ms    ms    %    %     %     %     dB    dB
    float v[kNumPresetParams];
};

// ratio idx: 0 = 1.5:1   1 = 2:1   2 = 4:1   3 = 10:1
inline constexpr Preset kPresets[] = {
    { "INIT FLAT",        {  0.f,  0.f,  0.f, 1000.f,  0.f,   0.f, 1,  10.f,  300.f, 100.f,   0.f, 100.f,   0.f, -0.3f,  0.f } },
    { "808 KNOCK",        {  0.f,  3.5f,-1.5f, 400.f,  1.f, -16.f, 2,  30.f,  200.f,  70.f,  25.f, 100.f,  25.f, -0.3f,  0.f } },
    { "TRAP HEAT",        {  0.f,  2.5f,-1.f, 2500.f,  2.f, -18.f, 2,  10.f,  150.f,  75.f,  45.f, 110.f,  35.f, -0.3f,  0.f } },
    { "DRILL GLUE",       {  0.f,  2.f, -2.f,  350.f, 1.5f, -15.f, 1,  20.f,  250.f,  60.f,  20.f, 105.f,  30.f, -0.3f,  0.f } },
    { "BOOM BAP DUST",    {  0.f,  2.5f, 1.f,  800.f,-1.5f, -14.f, 1,  30.f,  400.f,  60.f,  35.f,  90.f,  10.f, -0.5f,  0.f } },
    { "PHONK CRUSH",      {  0.f,  3.f,  2.f, 1800.f,-0.5f, -22.f, 3,   3.f,  120.f,  85.f,  70.f, 100.f,  55.f, -0.2f, -1.f } },
    { "LO-FI TAPE",       {  0.f,  1.5f, 0.5f, 600.f, -3.f, -12.f, 0,  30.f,  600.f,  50.f,  50.f,  85.f,   5.f, -0.8f,  0.f } },
    { "MELODIC WIDE",     {  0.f,  1.f, -1.f, 3000.f, 2.5f, -14.f, 1,  15.f,  300.f,  65.f,  15.f, 145.f,  20.f, -0.3f,  0.f } },
    { "CLUB LOUD",        {  0.f,  2.f, -0.5f,1200.f, 1.5f, -20.f, 2,   5.f,  100.f,  80.f,  30.f, 110.f,  65.f, -0.2f,  0.f } },
    { "VOCAL ON BEAT",    {  0.f,  1.f, -2.f, 3500.f, 1.5f, -16.f, 1,  10.f,  200.f,  60.f,  10.f, 100.f,  25.f, -0.3f,  0.f } },
    { "SOFT GLUE",        {  0.f,  0.5f, 0.f, 1000.f, 0.5f, -10.f, 0,  30.f,  500.f,  50.f,   5.f, 100.f,   0.f, -0.5f,  0.f } },
    { "AIR AND SPARKLE",  {  0.f,  0.f, -0.5f,5000.f,  4.f,  -8.f, 0,  20.f,  400.f,  40.f,  10.f, 125.f,  10.f, -0.3f,  0.f } },
    { "WARM VINTAGE BUS", {  0.f,  2.f,  0.f,  500.f, -1.f, -12.f, 1,  30.f,  300.f,  55.f,  40.f,  95.f,  10.f, -0.5f,  0.f } },
    { "MONO PUNCH",       {  0.f,  2.f,  1.5f, 900.f,  1.f, -18.f, 2,  10.f,  150.f,  70.f,  25.f,  60.f,  35.f, -0.3f,  0.f } },
    { "SMASH 9",          {  0.f,  3.f,  1.f, 1500.f,  2.f, -26.f, 3,   1.f,   80.f,  90.f,  60.f, 105.f,  80.f, -0.1f, -2.f } },
};

inline constexpr int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));
} // namespace slab
