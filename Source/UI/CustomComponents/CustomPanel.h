#pragma once

#include "UI/MalstromLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace graintable::ui
{

class CustomPanel
{
public:
    static void drawTexturedRackBackground(juce::Graphics& g,
                                           int totalW,
                                           int totalH,
                                           float rackHeight);

    static void drawModuleSection(juce::Graphics& g,
                                  juce::Rectangle<int> bounds,
                                  const juce::String& verticalTitle,
                                  bool hasPowerSquare);

    static void drawRecessedGreenWell(juce::Graphics& g,
                                      juce::Rectangle<int> bounds,
                                      std::uint32_t seed = 0x4482u);

    static void drawPlaySubDividers(juce::Graphics& g,
                                    juce::Rectangle<int> panelPlay,
                                    int dividerX,
                                    int velTopY,
                                    int mwTopY,
                                    juce::Rectangle<int> velPocket,
                                    juce::Rectangle<int> mwPocket);

    static void drawSlantedShaperPipe(juce::Graphics& g,
                                      juce::Rectangle<int> pipeArea);

    static void drawFilterDiagonalPod(juce::Graphics& g,
                                      juce::Rectangle<int> resBounds, float resDialRadius,
                                      juce::Rectangle<int> freqBounds, float freqDialRadius);

    static void drawRoutingSpineLines(juce::Graphics& g,
                                      juce::Point<int> pOscA,
                                      juce::Point<int> pAToB,
                                      juce::Point<int> pOscB,
                                      int leftX, int rightX,
                                      bool aToA, bool aToB, bool bToB);

    static void drawFilterBridgeUpArrow(juce::Graphics& g,
                                        juce::Point<int> btnCentre,
                                        int topY, int bottomY,
                                        int seamLeftX, int seamRightX,
                                        bool lit);
};

} // namespace graintable::ui
