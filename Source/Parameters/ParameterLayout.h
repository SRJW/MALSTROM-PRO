#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/GraintableEngine/GraintableLibrary.h"

namespace graintable::params
{

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout(
    const graintable::dsp::GraintableLibrary& library);

} // namespace graintable::params
