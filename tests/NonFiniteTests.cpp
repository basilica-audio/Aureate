#include "PluginProcessor.h"
#include "AllocationGuard.h"
#include "TestHelpers.h"
#include "dsp/GlueCompressor.h"
#include "params/ParameterIds.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <limits>

// Issues #52/#53: NaN/Inf must not latch in recursive state. None of these
// tests calls reset() after the poison - that is the whole point.
namespace
{
    constexpr double testSampleRate = 48000.0;
    constexpr int testBlockSize = 512;

    void setParam (AureateAudioProcessor& processor, const char* id, float realValue)
    {
        auto* param = processor.apvts.getParameter (id);
        REQUIRE (param != nullptr);
        param->setValueNotifyingHost (param->convertTo0to1 (realValue));
    }

    void configureColoured (AureateAudioProcessor& processor, int compressorLaw)
    {
        setParam (processor, ParamIDs::drive, 12.0f);
        setParam (processor, ParamIDs::warmth, 70.0f);
        setParam (processor, ParamIDs::mix, 100.0f);
        setParam (processor, ParamIDs::iron, 65.0f);
        setParam (processor, ParamIDs::quality, 1.0f);
        setParam (processor, ParamIDs::compEnable, 1.0f);
        setParam (processor, ParamIDs::compModel, static_cast<float> (compressorLaw));
        setParam (processor, ParamIDs::compThreshold, -12.0f);
        setParam (processor, ParamIDs::compScHpf, 150.0f);
        processor.prepareToPlay (testSampleRate, testBlockSize);
    }

    void fillBlock (juce::AudioBuffer<float>& buffer, int blockIndex)
    {
        TestHelpers::fillWithSine (buffer, testSampleRate, 220.0, 0.25f,
                                   static_cast<juce::int64> (blockIndex) * testBlockSize);
    }
}

TEST_CASE ("NaN/Inf input samples are treated as silence and leave no trace", "[robustness][nonfinite]")
{
    const float poisons[] = { std::numeric_limits<float>::quiet_NaN(),
                              std::numeric_limits<float>::infinity(),
                              -std::numeric_limits<float>::infinity() };

    for (const int law : { 0, 1 })
    {
        CAPTURE (law);

        AureateAudioProcessor poisoned, reference;
        configureColoured (poisoned, law);
        configureColoured (reference, law);

        juce::AudioBuffer<float> a (2, testBlockSize), b (2, testBlockSize);
        juce::MidiBuffer midi;

        // 20 blocks is more than 200 ms.
        for (int block = 0; block < 20; ++block)
        {
            fillBlock (a, block);
            fillBlock (b, block);

            if (block == 2)
            {
                for (int channel = 0; channel < 2; ++channel)
                {
                    for (int i = 0; i < 3; ++i)
                    {
                        a.setSample (channel, 100 + i, poisons[i]);
                        b.setSample (channel, 100 + i, 0.0f);
                    }
                }
            }

            poisoned.processBlock (a, midi);
            reference.processBlock (b, midi);

            CAPTURE (block);
            REQUIRE (TestHelpers::allSamplesFinite (a));
            REQUIRE (TestHelpers::maxAbsoluteDifference (a, b) <= 1.0e-6f);
        }

        CHECK (TestHelpers::peakAbsolute (a) > 0.01f);
    }
}

TEST_CASE ("Input that overflows inside the chain clears the block and recovers", "[robustness][nonfinite]")
{
    for (const int law : { 0, 1 })
    {
        CAPTURE (law);

        AureateAudioProcessor processor;
        configureColoured (processor, law);

        juce::AudioBuffer<float> buffer (2, testBlockSize);
        juce::MidiBuffer midi;

        for (int channel = 0; channel < 2; ++channel)
            juce::FloatVectorOperations::fill (buffer.getWritePointer (channel),
                                               std::numeric_limits<float>::max(), testBlockSize);

        processor.processBlock (buffer, midi);
        CHECK (TestHelpers::allSamplesFinite (buffer));

        for (int block = 0; block < 20; ++block)
        {
            fillBlock (buffer, block);
            processor.processBlock (buffer, midi);
            CAPTURE (block);
            REQUIRE (TestHelpers::allSamplesFinite (buffer));
        }

        CHECK (TestHelpers::peakAbsolute (buffer) > 0.01f);
    }
}

TEST_CASE ("Recovering from a non-finite block allocates no memory", "[robustness][nonfinite][rt-safety][alloc]")
{
    AureateAudioProcessor processor;
    configureColoured (processor, 1);

    juce::AudioBuffer<float> buffer (2, testBlockSize);
    juce::MidiBuffer midi;

    fillBlock (buffer, 0);
    processor.processBlock (buffer, midi);

    for (int channel = 0; channel < 2; ++channel)
        juce::FloatVectorOperations::fill (buffer.getWritePointer (channel),
                                           std::numeric_limits<float>::max(), testBlockSize);

    const TestAlloc::AllocationGuard guard;
    processor.processBlock (buffer, midi);
    CHECK (guard.count() == 0);
}

TEST_CASE ("GlueCompressor detector recovers from NaN/Inf without reset()", "[glue][nonfinite]")
{
    for (const auto law : { GlueCompressor::Law::vca, GlueCompressor::Law::variMu })
    {
        for (const float highPassHz : { 20.0f, 150.0f })
        {
            CAPTURE (static_cast<int> (law), highPassHz);

            GlueCompressor poisoned, reference;

            for (auto* compressor : { &poisoned, &reference })
            {
                compressor->setEnabled (true);
                compressor->setLaw (law);
                compressor->setThresholdDb (-12.0f);
                compressor->setSidechainHpfHz (highPassHz);
                compressor->prepare ({ testSampleRate, static_cast<juce::uint32> (testBlockSize), 2 });
            }

            juce::AudioBuffer<float> a (2, testBlockSize), b (2, testBlockSize);

            for (int block = 0; block < 40; ++block)
            {
                fillBlock (a, block);
                fillBlock (b, block);

                if (block == 1)
                {
                    for (int channel = 0; channel < 2; ++channel)
                    {
                        a.setSample (channel, 10, std::numeric_limits<float>::quiet_NaN());
                        a.setSample (channel, 11, std::numeric_limits<float>::infinity());
                        b.setSample (channel, 10, 0.0f);
                        b.setSample (channel, 11, 0.0f);
                    }
                }

                juce::dsp::AudioBlock<float> blockA (a), blockB (b);
                poisoned.process (blockA);
                reference.process (blockB);
            }

            REQUIRE (TestHelpers::allSamplesFinite (a));
            CHECK (reference.getCurrentGrDb() > 0.5f);
            CHECK (std::abs (poisoned.getCurrentGrDb() - reference.getCurrentGrDb()) <= 1.0e-3f);
        }
    }
}

TEST_CASE ("Vari-Mu gain cell stays inside its table for any control voltage", "[glue][nonfinite]")
{
    GlueCompressor compressor;
    compressor.prepare ({ testSampleRate, static_cast<juce::uint32> (testBlockSize), 2 });

    const auto atZero = compressor.gainCellGain (0.0);
    const auto atMaximum = compressor.gainCellGain (1.0e9);

    CHECK (juce::exactlyEqual (compressor.gainCellGain (std::numeric_limits<double>::quiet_NaN()), atZero));
    CHECK (juce::exactlyEqual (compressor.gainCellGain (-std::numeric_limits<double>::infinity()), atZero));
    CHECK (juce::exactlyEqual (compressor.gainCellGain (std::numeric_limits<double>::infinity()), atMaximum));
}
