// Settings, factory presets and colour schemes from the original plugin
// (MIT, (c) 2008-2015 Max Mikhailov).
#pragma once

namespace sa {

enum Index
{
    inputChannel,

    peakEnable,
    peakDecay,

    avrgEnable,
    avrgTime,
    avrgBarType,
    avrgBarSize,

    holdEnable,
    holdInfinite,
    holdTime,
    holdDecay,
    holdBarType,
    holdBarSize,

    levelCeil,
    levelRange,
    levelGrid,

    freqGridType,
    bandsPerOctave,

    avrgSlope,

    peakBarColor,
    holdBarColor,
    avrgBarColor,
    gridBorderColor,
    gridLineColor,
    gridLabelColor,
    bkgTopColor,
    bkgBottomColor,

    Count
};

constexpr int ColorsIndex = peakBarColor;
constexpr int ColorsCount = Count - ColorsIndex;

struct Descriptor
{
    Index index;
    int min, max, step, def;
    const char* unit;
    const char* label;
};

// stable keys used in saved state
inline const char* const keys[Count] =
{
    "inputChannel", "peakEnable", "peakDecay", "avrgEnable", "avrgTime", "avrgBarType", "avrgBarSize", "holdEnable", "holdInfinite", "holdTime", "holdDecay", "holdBarType", "holdBarSize", "levelCeil", "levelRange", "levelGrid", "freqGridType", "bandsPerOctave", "avrgSlope", "peakBarColor", "holdBarColor", "avrgBarColor", "gridBorderColor", "gridLineColor", "gridLabelColor", "bkgTopColor", "bkgBottomColor"
};

inline const Descriptor descriptor[Count] =
{
    {inputChannel,  0,  3, 1,  2, "Left, Right, Both, Mix", "Channel"},

    {peakEnable,    0,  1, 1,  1,        "bool", "On"},
    {peakDecay,     1, 60, 1, 15,        "dB/s", "Decay"},

    {avrgEnable,    0,  1, 1,  1,        "bool", "On"},
    {avrgTime,    100, 20000, 100, 3000,    "s", "Time"},
    {avrgBarType,   0,  2, 1,  1, "Bars, Curve, Curve Fill", "Show As"},
    {avrgBarSize,   1,  4, 1,  3,          "px", "Size"},

    {holdEnable,    0,  1, 1,  1,        "bool", "On"},
    {holdInfinite,  0,  1, 1,  0,        "bool", "Infinite"},
    {holdTime,      0, 20000, 100, 2000,    "s", "Time"},
    {holdDecay,     1, 60, 1,  3,        "dB/s", "Decay"},
    {holdBarType,   0,  2, 1,  1, "Bars, Curve, Curve Fill", "Show As"},
    {holdBarSize,   1,  4, 1,  2,          "px", "Size"},

    {levelCeil,   -80, 20, 1,  3,          "dB", "Ceiling"},
    {levelRange,  10, 120, 1, 51,          "dB", "Range"},
    {levelGrid,     2, 12, 1,  5,          "dB", "Grid"},
    {freqGridType,   0, 1, 1,  0, "Decade, Octave", "Freq. Grid"},
    {bandsPerOctave, 0, 2, 1,  2,     "3, 4, 6", "Bands/Octave"},

    {avrgSlope,    -6, 12, 1,  0,      "dB/oct", "Slope"},

    #define SA_C int(0x80000000u), 0x7FFFFFFF, 0x202020,
    {peakBarColor,    SA_C int(0xCC2080F0u), "argb", "Peak"},
    {holdBarColor,    SA_C int(0x99FFFFFFu), "argb", "Peak Hold"},
    {avrgBarColor,    SA_C int(0xEBC0C0C0u), "argb", "Average"},
    {gridBorderColor, SA_C int(0x5EFFFFFFu), "argb", "Grid Border"},
    {gridLineColor,   SA_C int(0x21FFFFFFu), "argb", "Grid Line"},
    {gridLabelColor,  SA_C int(0x8FFFFFFFu), "argb", "Grid Label"},
    {bkgTopColor,     SA_C int(0xFF505050u),  "rgb", "Background A"},
    {bkgBottomColor,  SA_C int(0xFF101010u),  "rgb", "Background B"},
    #undef SA_C
};

struct Preset { const char* name; int value[ColorsIndex]; };

inline const Preset preset[] =
{

    {"Ancient", {0, 1, 12, 0, 6000, 0, 4, 1, 0, 3000,  3, 0, 4,  0, 42, 10, 1, 0, 0}},
    {"Medieval", {0, 1, 18, 1, 2000, 0, 4, 1, 0, 6000,  2, 0, 3, -3, 48,  6, 1, 1, 0}},
    {"Modern 1", {2, 1, 15, 1, 3000, 1, 3, 1, 0, 2000,  3, 1, 2, -2, 52,  5, 0, 2, 0}},
    {"Modern 2", {2, 1, 20, 1,  500, 1, 3, 1, 0,    0,  2, 1, 2, -2, 52,  5, 0, 2, 0}},
    {".2 Short RMS, Slow Peak", {2, 0, 18, 1,  500, 1, 2, 1, 0,    0,  2, 1, 2, -3, 48,  6, 1, 2, 0}},
    {".2 Long RMS, Fast Peak", {2, 0, 15, 1, 6000, 1, 2, 1, 0,    0, 15, 1, 2, -3, 48,  6, 1, 2, 0}},
    {"Broken Pixels", {3, 0, 12, 1,  500, 0, 4, 1, 0, 4000, 48, 0, 4, -3, 54, 12, 1, 2, 0}},
    {"Modern Fill Me", {2, 0, 24, 1, 4000, 2, 2, 1, 0,    0, 12, 2, 2, -2, 52,  5, 0, 2, 3}},
};

struct Scheme { const char* name; int value[ColorsCount]; };

inline const Scheme scheme[] =
{
    {"7th Fashion", {int(0xabffffffu), int(0xe1f7b333u), int(0xabffffffu), int(0x54ffffffu), int(0x1cffffffu), int(0xabffffffu), int(0xff5a8296u), int(0xff1e4664u)}},
    {"Blues", {int(0x666699ffu), int(0xeb6699ffu), int(0x7f66cc99u), int(0x99f3f3f3u), int(0x0ff3f3f3u), int(0x99f3f3f3u), int(0xff0c0c0cu), int(0xff33547du)}},
    {"Brassica Oleracea", {int(0x5416a085u), int(0xa816a085u), int(0xffffffffu), int(0x5434495eu), int(0x1c34495eu), int(0xa834495eu), int(0xffd3ede9u), int(0xffc4e7e0u)}},
    {"Contrast", {int(0xb300ff00u), int(0xb3ffff00u), int(0xb3ff3c3cu), int(0xff909090u), int(0x4c909090u), int(0xff909090u), int(0xff303030u), int(0xff202020u)}},
    {"Contrast, Not So", {int(0xe6669933u), int(0xe6c03349u), int(0x99ffff66u), int(0xff909090u), int(0x4c909090u), int(0xff909090u), int(0xff303030u), int(0xff202020u)}},
    {"Crimson Cloudy", {int(0x66ff6699u), int(0x99ff6699u), int(0x54ffcc33u), int(0x99f3f3f3u), int(0x0ff3f3f3u), int(0x99f3f3f3u), int(0xff0c0c0cu), int(0xff7d3354u)}},
    {"Dirty Milk", {int(0xffbdc3c7u), int(0xff27ae60u), int(0xff9b59b6u), int(0xff7f8c8du), int(0x007f8c8du), int(0xff7f8c8du), int(0xffecf0f1u), int(0xffecf0f1u)}},
    {"Dull Day", {int(0xa8144664u), int(0xbfffac33u), int(0xbfffffffu), int(0xa8ffffffu), int(0x54ffffffu), int(0x54144664u), int(0xffccd8e4u), int(0xffffffffu)}},
    {"Fire Drill", {int(0xccff8033u), int(0x8fffffffu), int(0x8fffcc33u), int(0x5effffffu), int(0x21ffffffu), int(0x8fffffffu), int(0xff606060u), int(0xff202020u)}},
    {"Fre(a)ko", {int(0xe1666666u), int(0xa8ffffffu), int(0xffe0a060u), int(0xffc08040u), int(0xffe0a060u), int(0xff806040u), int(0xffffcc99u), int(0xffdd9966u)}},
    {"Haze", {int(0xbf000810u), int(0x99000000u), int(0xbff4faffu), int(0x7f000810u), int(0x14000810u), int(0x99000810u), int(0xfff4faffu), int(0xffd0e8ffu)}},
    {"Hominoids", {int(0xccebd2ceu), int(0xccc02020u), int(0xff206990u), int(0xff808080u), int(0x54808080u), int(0xff808080u), int(0xff2f2f2fu), int(0xff202020u)}},
    {"Ichtiandr Estate", {int(0x5433ccc0u), int(0xff33ccc0u), int(0xff34495eu), int(0x54f3f3f3u), int(0x1cf3f3f3u), int(0xa8f3f3f3u), int(0xff34495eu), int(0xff3d5a6du)}},
    {"Immersion", {int(0x6633ccc0u), int(0xeb33ccc0u), int(0x9933ccffu), int(0x99f3f3f3u), int(0x0ff3f3f3u), int(0x99f3f3f3u), int(0xff0c0c0cu), int(0xff336666u)}},
    {"Molecule", {int(0xbf0688c4u), int(0xff7bb042u), int(0xffcf9a26u), int(0xff677b74u), int(0xff3a403fu), int(0xff677b74u), int(0xff1e2523u), int(0xff101010u)}},
    {"Tropics", {int(0x5466cc99u), int(0xa833cc66u), int(0xa8ccff66u), int(0x54ffffffu), int(0x0fffffffu), int(0xa8ffffffu), int(0xff111312u), int(0xff345846u)}},
    {"Vegetable", {int(0xffb2b8bcu), int(0xffffc53fu), int(0xffa5e346u), int(0xff828a8eu), int(0xff828a8eu), int(0xff828a8eu), int(0xff434c51u), int(0xff434c51u)}},
    {"Water In Charcoal", {int(0xcc2080f0u), int(0x99ffffffu), int(0xebc0c0c0u), int(0x5effffffu), int(0x21ffffffu), int(0x8fffffffu), int(0xff505050u), int(0xff101010u)}},
};

// grid frequencies, Hz, (second value specifies if the grid line is labeled)
// "decimal" grid:
inline const double freqGridDec[][2] =
{
                   {25, 1},    {40, 0},    {50, 1},
        {60, 0},   {70, 0},    {80, 0},    {90, 0},
       {100, 1},  {200, 1},   {300, 0},   {400, 0},
       {500, 1},  {600, 0},   {700, 0},   {800, 0},
       {900, 0}, {1000, 1},  {2000, 1},  {3000, 0},
      {4000, 0}, {5000, 1},  {6000, 0},  {7000, 0},
      {8000, 0}, {9000, 0}, {10000, 1}, {20000, 1}
};

// plain "octave" grid:
inline const double freqGridLin[][2] =
{
    {31.25, 1}, {62.5, 1},  {125, 1},  {250, 1},   {500, 1},
     {1000, 1}, {2000, 1}, {4000, 1}, {8000, 1}, {16000, 1}
};


} // namespace sa
