#include "PluginProcessor.h"
#include "TestHelpers.h"
#include "params/ParameterIds.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <random>
#include <vector>

// setStateInformation() takes untrusted bytes from session files.
namespace
{
    std::vector<float> rawValues (AureateAudioProcessor& processor)
    {
        std::vector<float> values;

        for (auto* parameter : processor.getParameters())
            values.push_back (parameter->getValue());

        return values;
    }

    void checkProcessesFinite (AureateAudioProcessor& processor)
    {
        processor.prepareToPlay (48000.0, 512);

        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;

        for (int block = 0; block < 4; ++block)
        {
            TestHelpers::fillWithSine (buffer, 48000.0, 220.0, 0.25f, static_cast<juce::int64> (block) * 512);
            processor.processBlock (buffer, midi);
            REQUIRE (TestHelpers::allSamplesFinite (buffer));
        }

        CHECK (TestHelpers::peakAbsolute (buffer) > 1.0e-3f);
    }
}

TEST_CASE ("Unparseable state data leaves the parameters alone", "[state][robustness]")
{
    AureateAudioProcessor processor;

    auto* drive = processor.apvts.getParameter (ParamIDs::drive);
    drive->setValueNotifyingHost (0.75f);
    const auto before = rawValues (processor);

    juce::MemoryBlock valid;
    processor.getStateInformation (valid);

    std::mt19937 random (1);
    std::vector<char> noise (4096);

    for (auto& byte : noise)
        byte = static_cast<char> (random() & 0xFFu);

    juce::XmlElement wrongRoot ("SomethingElse");
    juce::MemoryBlock wrongRootData;
    juce::AudioProcessor::copyXmlToBinary (wrongRoot, wrongRootData);

    processor.setStateInformation (nullptr, 0);
    processor.setStateInformation (valid.getData(), -1);
    processor.setStateInformation (noise.data(), static_cast<int> (noise.size()));
    processor.setStateInformation (valid.getData(), static_cast<int> (valid.getSize() / 2));
    processor.setStateInformation (wrongRootData.getData(), static_cast<int> (wrongRootData.getSize()));

    CHECK (rawValues (processor) == before);
    checkProcessesFinite (processor);
}

TEST_CASE ("State with non-finite or non-numeric parameter values loads as finite parameters", "[state][robustness]")
{
    for (const auto* text : { "nan", "inf", "-inf", "1e999", "abc", "1e30", "-1e30" })
    {
        for (const bool legacy : { false, true })
        {
            CAPTURE (text, legacy);

            AureateAudioProcessor source;
            juce::MemoryBlock data;
            source.getStateInformation (data);

            auto xml = juce::AudioProcessor::getXmlFromBinary (data.getData(), static_cast<int> (data.getSize()));
            REQUIRE (xml != nullptr);

            for (auto* child : xml->getChildIterator())
                child->setAttribute ("value", text);

            if (legacy)
            {
                xml->removeAttribute ("stateSchema");
                auto* wowFlutter = xml->createNewChildElement ("PARAM");
                wowFlutter->setAttribute ("id", ParamIDs::legacyWowFlutter);
                wowFlutter->setAttribute ("value", text);
            }

            juce::MemoryBlock corrupt;
            juce::AudioProcessor::copyXmlToBinary (*xml, corrupt);

            AureateAudioProcessor processor;
            processor.setStateInformation (corrupt.getData(), static_cast<int> (corrupt.getSize()));

            for (const auto value : rawValues (processor))
            {
                REQUIRE (std::isfinite (value));
                CHECK (value >= 0.0f);
                CHECK (value <= 1.0f);
            }

            // Output trim pinned at either end of its range would only change
            // the level, so it does not make the render silent.
            checkProcessesFinite (processor);
        }
    }
}
