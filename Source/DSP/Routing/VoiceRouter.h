#pragma once

#include "DSP/Filters/MultiModeFilter.h"
#include "DSP/Shaper/WaveShaper.h"

namespace graintable::dsp
{

struct RoutingParams
{
    bool oscAToFilterA = true;
    bool oscAToFilterB = false;
    bool oscBToFilterA = false;
    bool oscBToFilterB = true;
    bool filterBToFilterA = false;
};

struct VelocityModParams
{
    float levelA = 0.0f;   // -1..+1
    float levelB = 0.0f;   // -1..+1
    float filterEnv = 0.0f;// -1..+1
    float attack = 0.0f;   // -1..+1
    float shift = 0.0f;    // -1..+1
    float mod = 0.0f;      // -1..+1
    int targetAB = 1;      // 0 = A, 1 = Both, 2 = B
};

struct ModWheelParams
{
    float index = 0.0f;    // -1..+1
    float shift = 0.0f;    // -1..+1
    float filter = 0.0f;   // -1..+1
    float mod = 0.0f;      // -1..+1
    int targetAB = 1;      // 0 = A, 1 = Both, 2 = B
};

class VoiceRouter
{
public:
    static void routeSample(float sigA,
                            float sigB,
                            const RoutingParams& routing,
                            const ShaperParams& shaperParams,
                            const FilterParams& filterAParams,
                            const FilterParams& filterBParams,
                            float voiceMidiNote,
                            float filterEnvOctaves,
                            float modBToFilterAOctaves,
                            float modBToFilterBOctaves,
                            float modWheelToFilterAOctaves,
                            float modWheelToFilterBOctaves,
                            WaveShaper& shaper,
                            MultiModeFilter& filterA,
                            MultiModeFilter& filterB,
                            float& outChannelA,
                            float& outChannelB) noexcept;
};

} // namespace graintable::dsp
