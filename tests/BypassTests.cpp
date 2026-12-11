#include "PluginProcessor.h"
#include "AllocationGuard.h"
#include "TestHelpers.h"

#include <catch2/catch_test_macros.hpp>

// The plugin reports latency, so host bypass has to delay by the same amount.
namespace
{
    constexpr int blockSize = 64; // shorter than the latency at every rate

    // Sample `index` of an endless, non-periodic-looking ramp pattern.
    float programme (int index)
    {
        return 0.001f * static_cast<float> (index % 997) - 0.4f;
    }

    void fillProgramme (juce::AudioBuffer<float>& buffer, int startIndex)
    {
        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                buffer.setSample (channel, i, programme (startIndex + i));
    }
}

TEST_CASE ("Bypassed audio is the input delayed by the reported latency", "[latency][bypass]")
{
    for (const double sampleRate : { 44100.0, 48000.0, 192000.0 })
    {
        CAPTURE (sampleRate);

        AureateAudioProcessor processor;
        processor.prepareToPlay (sampleRate, blockSize);
        const auto latency = processor.getLatencySamples();
        REQUIRE (latency > blockSize);

        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;

        // Active first, then bypassed: the switch must continue from the
        // history gathered while active.
        int position = 0;
        const int switchAt = ((latency / blockSize) + 2) * blockSize;

        for (; position < switchAt + 4 * latency; position += blockSize)
        {
            fillProgramme (buffer, position);

            if (position < switchAt)
            {
                processor.processBlock (buffer, midi);
                continue;
            }

            processor.processBlockBypassed (buffer, midi);

            for (int channel = 0; channel < 2; ++channel)
                for (int i = 0; i < blockSize; ++i)
                    REQUIRE (juce::exactlyEqual (buffer.getSample (channel, i), programme (position + i - latency)));
        }
    }
}

TEST_CASE ("Leaving bypass does not replay audio from before it", "[latency][bypass]")
{
    AureateAudioProcessor processor;
    processor.prepareToPlay (48000.0, 512);

    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;

    TestHelpers::fillWithSine (buffer, 48000.0, 220.0, 0.8f);
    processor.processBlock (buffer, midi);

    for (int i = 0; i < 4; ++i)
    {
        buffer.clear();
        processor.processBlockBypassed (buffer, midi);
    }

    buffer.clear();
    processor.processBlock (buffer, midi);
    CHECK (TestHelpers::peakAbsolute (buffer) < 1.0e-4f);
}

TEST_CASE ("Bypass processing allocates no memory", "[latency][bypass][rt-safety][alloc]")
{
    AureateAudioProcessor processor;
    processor.prepareToPlay (48000.0, 512);

    juce::AudioBuffer<float> buffer (2, 512);
    juce::MidiBuffer midi;
    buffer.clear();
    processor.processBlock (buffer, midi);

    const TestAlloc::AllocationGuard guard;
    processor.processBlockBypassed (buffer, midi);
    processor.processBlock (buffer, midi);
    CHECK (guard.count() == 0);
}
