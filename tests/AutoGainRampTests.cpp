#include "PluginProcessor.h"
#include "TestHelpers.h"
#include "params/ParameterIds.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>

TEST_CASE ("Switching Auto Gain on and off does not step the level", "[dsp][engine][autogain]")
{
    constexpr int blockSize = 512;

    AureateAudioProcessor processor;

    auto setParam = [&processor] (const char* id, float realValue)
    {
        auto* param = processor.apvts.getParameter (id);
        REQUIRE (param != nullptr);
        param->setValueNotifyingHost (param->convertTo0to1 (realValue));
    };

    setParam (ParamIDs::drive, 18.0f);
    setParam (ParamIDs::mix, 100.0f);
    processor.prepareToPlay (48000.0, blockSize);

    juce::AudioBuffer<float> buffer (2, blockSize);
    juce::MidiBuffer midi;
    float previous = 0.0f;
    int blockIndex = 0;

    // Renders `blocks` blocks and returns the largest sample-to-sample step,
    // block boundaries included.
    auto render = [&] (int blocks)
    {
        float largest = 0.0f;

        for (int i = 0; i < blocks; ++i, ++blockIndex)
        {
            TestHelpers::fillWithSine (buffer, 48000.0, 220.0, 0.25f,
                                       static_cast<juce::int64> (blockIndex) * blockSize);
            processor.processBlock (buffer, midi);

            for (int sample = 0; sample < blockSize; ++sample)
            {
                const auto current = buffer.getSample (0, sample);
                largest = juce::jmax (largest, std::abs (current - previous));
                previous = current;
            }
        }

        return largest;
    };

    render (20);
    const auto steadyStep = render (20); // Auto Gain off: the louder state

    // Several toggles at different phases of the tone, so at least some land
    // away from a zero crossing.
    for (int toggle = 0; toggle < 8; ++toggle)
    {
        CAPTURE (toggle);
        setParam (ParamIDs::autoGain, toggle % 2 == 0 ? 1.0f : 0.0f);
        CHECK (render (9) <= steadyStep * 1.5f);
    }
}
