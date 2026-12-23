#include "DSP/Routing/VoiceRouter.h"
#include "Utilities/DSPMath.h"

namespace graintable::dsp
{

void VoiceRouter::routeSample(float sigA,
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
                                float& outChannelB) noexcept
{
    // Osc B cannot feed both filters in parallel (series via Filter B -> Filter A only)
    const bool effectiveOscBToA = routing.oscBToFilterA && !routing.oscBToFilterB;

    const bool hasFeedToB = routing.oscAToFilterB || routing.oscBToFilterB;
    float outB = 0.0f;
    if (hasFeedToB)
    {
        const float inB = (routing.oscAToFilterB ? sigA : 0.0f)
                        + (routing.oscBToFilterB ? sigB : 0.0f);
        outB = filterB.processSample(inB,
                                     filterBParams,
                                     voiceMidiNote,
                                     filterEnvOctaves,
                                     modBToFilterBOctaves + modWheelToFilterBOctaves);
    }

    const bool hasFeedToA = routing.oscAToFilterA
                         || effectiveOscBToA
                         || (routing.filterBToFilterA && hasFeedToB);
    float outA = 0.0f;
    if (hasFeedToA)
    {
        const float inBusA = (routing.oscAToFilterA ? sigA : 0.0f)
                           + (effectiveOscBToA ? sigB : 0.0f)
                           + (routing.filterBToFilterA ? outB : 0.0f);

        const float afterShaper = shaper.processSample(inBusA, shaperParams);
        outA = filterA.processSample(afterShaper,
                                     filterAParams,
                                     voiceMidiNote,
                                     filterEnvOctaves,
                                     modBToFilterAOctaves + modWheelToFilterAOctaves);
    }

    const bool oscABypassed = !routing.oscAToFilterA && !routing.oscAToFilterB;
    const bool oscBBypassed = !routing.oscBToFilterB && !effectiveOscBToA;

    outChannelA = sanitizeSample(outA + (oscABypassed ? sigA : 0.0f));
    outChannelB = sanitizeSample((routing.filterBToFilterA ? 0.0f : outB)
                               + (oscBBypassed ? sigB : 0.0f));
}

} // namespace graintable::dsp
