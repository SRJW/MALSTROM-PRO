#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace graintable::ui
{

struct NormRect
{
    float nx = 0.0f;
    float ny = 0.0f;
    float nw = 0.0f;
    float nh = 0.0f;

    [[nodiscard]] juce::Rectangle<int> toPixels(int totalW = 1400, int totalH = 520) const noexcept
    {
        return {
            static_cast<int>(nx * static_cast<float>(totalW) + 0.5f),
            static_cast<int>(ny * static_cast<float>(totalH) + 0.5f),
            static_cast<int>(nw * static_cast<float>(totalW) + 0.5f),
            static_cast<int>(nh * static_cast<float>(totalH) + 0.5f)
        };
    }

    [[nodiscard]] juce::Rectangle<float> toFloatPixels(float totalW = 1400.0f, float totalH = 520.0f) const noexcept
    {
        return { nx * totalW, ny * totalH, nw * totalW, nh * totalH };
    }
};

// Exact normalized [nx, ny, nw, nh] map aligned via 50% overlay verification against 700x259 Malström reference -> 1400x520
namespace spec
{
    inline constexpr int kDesignWidth  = 1400;
    inline constexpr int kDesignHeight = 520;
    inline constexpr int kExpandedHeight = 588;

    constexpr NormRect px(float x, float y, float w, float h) noexcept
    {
        return { x / 1400.0f, y / 520.0f, w / 1400.0f, h / 520.0f };
    }

    // Outer frame & rack ears (aligned to reference MALSTROM 1 tape)
    inline constexpr NormRect leftEar         = px(0,    0,  54, 520);
    inline constexpr NormRect rightEar        = px(1336, 0,  64, 520);
    inline constexpr NormRect tapeLabel       = px(28, 152,  22, 224);
    inline constexpr NormRect mainPlate       = px(54,   6, 1282, 496);

    // Top-level module regions (Header -> Play seam measured at y=156)
    inline constexpr NormRect panelHeader     = px(54,    6, 358, 150);
    inline constexpr NormRect panelPlay       = px(54,  156, 358, 346);
    inline constexpr NormRect panelModA       = px(412,   6, 324, 146);
    inline constexpr NormRect panelModB       = px(736,   6, 356, 146);
    inline constexpr NormRect panelFilterEnv  = px(1092,  6, 244, 184);
    inline constexpr NormRect panelOscA       = px(412, 152, 464, 174);
    inline constexpr NormRect panelOscB       = px(412, 326, 464, 176);
    inline constexpr NormRect panelRouting    = px(876, 152,  48, 350);
    inline constexpr NormRect panelShaper     = px(924, 152, 150, 184);
    inline constexpr NormRect panelShaperPipe = px(1074, 190, 18, 146);
    inline constexpr NormRect panelFilterA    = px(1092, 190, 244, 172);
    inline constexpr NormRect panelFilterB    = px(924, 336, 264, 166);
    inline constexpr NormRect panelOutput     = px(1188, 362, 148, 140);

    // Header controls (logo x=106..383 y=34..74, preset LCD x=99..287 + step/load/save)
    inline constexpr NormRect logoZone        = px(96,  26, 304,  54);
    inline constexpr NormRect dispPreset      = px(99, 110, 188,  26);
    inline constexpr NormRect btnPresetStep   = px(291, 110,  24,  26);
    inline constexpr NormRect btnPresetLoad   = px(320, 110,  28,  26);
    inline constexpr NormRect btnPresetSave   = px(354, 110,  28,  26);

    // Play / Velocity / Mod Wheel controls (aligned to 50% overlay)
    inline constexpr NormRect dispPoly        = px(88,  170,  72,  36);
    inline constexpr NormRect knobPorta       = px(98,  233,  50,  52);
    inline constexpr NormRect dispPBRange     = px(88,  306,  72,  36);
    inline constexpr NormRect wheelPB         = px(105, 368,  24, 122);
    inline constexpr NormRect wheelMod        = px(152, 368,  24, 122);

    inline constexpr NormRect btnLegato       = px(206, 162,  84,  24);
    inline constexpr NormRect ledNoteOn       = px(302, 162,  80,  24);

    inline constexpr NormRect velPocketTop    = px(211, 210, 152,  56);
    inline constexpr NormRect knobVelLvlA     = px(215, 216,  44,  48);
    inline constexpr NormRect knobVelLvlB     = px(263, 216,  44,  48);
    inline constexpr NormRect knobVelFEnv     = px(311, 216,  44,  48);
    inline constexpr NormRect knobVelAtk      = px(215, 284,  44,  48);
    inline constexpr NormRect knobVelShift    = px(263, 284,  44,  48);
    inline constexpr NormRect knobVelMod      = px(311, 284,  44,  48);
    inline constexpr NormRect selVelTarget    = px(368, 294,  34,  52);

    inline constexpr NormRect mwPocketTop     = px(211, 356,  52,  54);
    inline constexpr NormRect knobMWIndex     = px(215, 361,  44,  48);
    inline constexpr NormRect knobMWShift     = px(215, 422,  44,  48);
    inline constexpr NormRect knobMWFilter    = px(263, 422,  44,  48);
    inline constexpr NormRect knobMWMod       = px(311, 422,  44,  48);
    inline constexpr NormRect selMWTarget     = px(368, 412,  34,  52);

    // Mod A
    inline constexpr NormRect btnModAOn       = px(415,  10,  14,  14);
    inline constexpr NormRect dispModACurve   = px(438,  18, 102,  58);
    inline constexpr NormRect btnModA1Shot    = px(548,  40,  48,  36);
    inline constexpr NormRect btnModASync     = px(604,  40,  46,  36);
    inline constexpr NormRect selModATarget   = px(692,  24,  34,  54);
    inline constexpr NormRect knobModARate    = px(452,  97,  50,  52);
    inline constexpr NormRect knobModAPitch   = px(512, 101,  44,  48);
    inline constexpr NormRect knobModAIndex   = px(562, 101,  44,  48);
    inline constexpr NormRect knobModAShift   = px(612, 101,  44,  48);

    // Mod B
    inline constexpr NormRect btnModBOn       = px(739,  10,  14,  14);
    inline constexpr NormRect dispModBCurve   = px(762,  18, 102,  58);
    inline constexpr NormRect btnModB1Shot    = px(882,  40,  48,  36);
    inline constexpr NormRect btnModBSync     = px(944,  40,  46,  36);
    inline constexpr NormRect selModBTarget   = px(1048, 24,  34,  54);
    inline constexpr NormRect knobModBRate    = px(775,  97,  50,  52);
    inline constexpr NormRect knobModBMotion  = px(838, 101,  44,  48);
    inline constexpr NormRect knobModBVol     = px(886, 101,  44,  48);
    inline constexpr NormRect knobModBFilter  = px(936, 101,  44,  48);
    inline constexpr NormRect knobModBModA    = px(984, 101,  44,  48);

    // Filter Env (fader slots measured at x=1144.5, 1176, 1207, 1238)
    inline constexpr NormRect envFilterEnv    = px(1126, 12, 134, 170);
    inline constexpr NormRect btnFEnvInv      = px(1274, 62,  46,  36);
    inline constexpr NormRect knobFEnvAmt     = px(1274, 116, 48,  56);

    // Osc A (y=152..326; Osc B adds +174px Y; vol track measured at x=848)
    inline constexpr NormRect btnOscAOn       = px(415, 158,  14,  14);
    inline constexpr NormRect dispOscATable   = px(440, 162, 224,  32);
    inline constexpr NormRect knobOscAMotion  = px(448, 200,  52,  54);
    inline constexpr NormRect slOscAIndex     = px(518, 212, 150,  38);
    inline constexpr NormRect knobOscAShift   = px(448, 266,  48,  54);
    inline constexpr NormRect knobOscAOct     = px(508, 266,  46,  54);
    inline constexpr NormRect knobOscASemi    = px(562, 266,  46,  54);
    inline constexpr NormRect knobOscACent    = px(616, 266,  46,  54);
    inline constexpr NormRect envOscAADSR     = px(682, 158, 124, 160);
    inline constexpr NormRect slOscAVol       = px(832, 172,  32, 140);

    // Routing spine & Filter B->A bridge
    inline constexpr NormRect btnRouteAToA    = px(884, 232,  20,  20);
    inline constexpr NormRect btnRouteAToB    = px(884, 384,  20,  20);
    inline constexpr NormRect btnRouteBToB    = px(884, 424,  20,  20);
    inline constexpr NormRect btnRouteFBToA   = px(1006, 324, 20,  20);

    // Shaper
    inline constexpr NormRect btnShaperOn     = px(927, 158,  14,  14);
    inline constexpr NormRect selShaperMode   = px(952, 172,  62, 138);
    inline constexpr NormRect knobShaperAmt   = px(1010, 254, 48,  56);

    // Filter A (res measured at (1226, 309.5))
    inline constexpr NormRect btnFltAOn       = px(1095, 196, 14,  14);
    inline constexpr NormRect selFltAMode     = px(1118, 208, 60, 138);
    inline constexpr NormRect btnFltAEnv      = px(1204, 222, 44,  36);
    inline constexpr NormRect btnFltAKbd      = px(1254, 222, 44,  36);
    inline constexpr NormRect knobFltARes     = px(1202, 294, 48,  54);
    inline constexpr NormRect knobFltAFreq    = px(1252, 278, 66,  72);

    // Filter B
    inline constexpr NormRect btnFltBOn       = px(927, 342,  14,  14);
    inline constexpr NormRect selFltBMode     = px(950, 366,  60, 128);
    inline constexpr NormRect btnFltBEnv      = px(1034, 360, 44,  36);
    inline constexpr NormRect btnFltBKbd      = px(1086, 360, 44,  36);
    inline constexpr NormRect knobFltBRes     = px(1046, 432, 48,  54);
    inline constexpr NormRect knobFltBFreq    = px(1096, 412, 68,  74);

    // Output (meter x=1200..1216 y=428..484, volume center (1265, 456.5))
    inline constexpr NormRect ledOutputMeter  = px(1200, 428, 17,  57);
    inline constexpr NormRect knobMasterSpread= px(1240, 384, 50,  52);
    inline constexpr NormRect knobMasterVol   = px(1237, 436, 56,  60);
} // namespace spec

} // namespace graintable::ui
