#include "PluginProcessor.h"

namespace
{
constexpr float minDb = -18.0f;
constexpr float maxDb = 18.0f;
}

juce::AudioProcessorValueTreeState::ParameterLayout ToneHunterProcessor::createParameters()
{
    juce::AudioProcessorValueTreeState::ParameterLayout p;
#if TONEHUNTER_REFERENCE
    p.add(std::make_unique<juce::AudioParameterBool>("capture", "Capture Reference", true));
    p.add(std::make_unique<juce::AudioParameterFloat>("analysis", "Analysis Speed", 0.05f, 1.0f, 0.25f));
#else
    p.add(std::make_unique<juce::AudioParameterFloat>("strength", "Match Strength", 0.0f, 1.0f, 0.75f));
    p.add(std::make_unique<juce::AudioParameterFloat>("limit", "Max Boost / Cut (dB)", 1.0f, 12.0f, 6.0f));
    p.add(std::make_unique<juce::AudioParameterBool>("match", "Matching Enabled", true));
#endif
    return p;
}

ToneHunterProcessor::ToneHunterProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "ToneHunter", createParameters())
{
    for (auto& v : captured) v.store(0.00001f);
    profileFile = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                      .getChildFile("ToneHunter").getChildFile("reference_profile.thp");
    startTimerHz(1);
#if !TONEHUNTER_REFERENCE
    loadProfile();
#endif
}

const juce::String ToneHunterProcessor::getName() const
{
#if TONEHUNTER_REFERENCE
    return "ToneHunter Reference";
#else
    return "ToneHunter Matcher";
#endif
}

bool ToneHunterProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo()) && in == out;
}

void ToneHunterProcessor::prepareToPlay(double sr, int)
{
    sampleRate = sr;
    juce::dsp::ProcessSpec spec { sr, 512, static_cast<juce::uint32>(getTotalNumInputChannels()) };
    for (int b = 0; b < bands; ++b)
    {
        const auto freq = juce::jlimit(25.0f, static_cast<float>(sr * 0.45), centres[(size_t)b]);
        auto bp = juce::dsp::IIR::Coefficients<float>::makeBandPass(sr, freq, 1.0f);
        auto peak = juce::dsp::IIR::Coefficients<float>::makePeakFilter(sr, freq, 1.0f, 1.0f);
        for (int ch = 0; ch < 2; ++ch)
        {
            analyzers[(size_t)b][(size_t)ch].coefficients = bp;
            analyzers[(size_t)b][(size_t)ch].reset();
            equalizers[(size_t)b][(size_t)ch].coefficients = peak;
            equalizers[(size_t)b][(size_t)ch].reset();
        }
    }
    targetEnergy.fill(0.00001f);
    smoothedGain.fill(0.0f);
}

void ToneHunterProcessor::releaseResources() {}

void ToneHunterProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin(2, buffer.getNumChannels());
    const int samples = buffer.getNumSamples();
    std::array<float, bands> blockEnergy {};

    for (int b = 0; b < bands; ++b)
    {
        float sum = 0.0f;
        for (int ch = 0; ch < channels; ++ch)
        {
            auto* data = buffer.getWritePointer(ch);
            for (int n = 0; n < samples; ++n)
            {
                const float analyzed = analyzers[(size_t)b][(size_t)ch].processSample(data[n]);
                sum += analyzed * analyzed;
            }
        }
        blockEnergy[(size_t)b] = sum / static_cast<float>(juce::jmax(1, samples * channels));
    }

#if TONEHUNTER_REFERENCE
    if (parameters.getRawParameterValue("capture")->load() > 0.5f)
    {
        const float speed = parameters.getRawParameterValue("analysis")->load();
        const float coeff = juce::jlimit(0.001f, 0.5f, speed * 0.08f);
        for (int b = 0; b < bands; ++b)
        {
            const float old = captured[(size_t)b].load();
            captured[(size_t)b].store(old + coeff * (blockEnergy[(size_t)b] - old));
        }
    }
#else
    const float strength = parameters.getRawParameterValue("strength")->load();
    const float limit = parameters.getRawParameterValue("limit")->load();
    const bool enabled = parameters.getRawParameterValue("match")->load() > 0.5f;
    for (int b = 0; b < bands; ++b)
    {
        targetEnergy[(size_t)b] += 0.04f * (blockEnergy[(size_t)b] - targetEnergy[(size_t)b]);
        const float ref = juce::jmax(0.000001f, captured[(size_t)b].load());
        const float tgt = juce::jmax(0.000001f, targetEnergy[(size_t)b]);
        const float wanted = juce::jlimit(-limit, limit, 10.0f * std::log10(ref / tgt)) * strength;
        smoothedGain[(size_t)b] += 0.025f * (wanted - smoothedGain[(size_t)b]);
        const float gain = enabled ? juce::Decibels::decibelsToGain(smoothedGain[(size_t)b]) : 1.0f;
        auto coeff = juce::dsp::IIR::Coefficients<float>::makePeakFilter(sampleRate, centres[(size_t)b], 1.0f, gain);
        for (int ch = 0; ch < channels; ++ch)
            equalizers[(size_t)b][(size_t)ch].coefficients = coeff;
    }
    for (int b = 0; b < bands; ++b)
        for (int ch = 0; ch < channels; ++ch)
        {
            auto* data = buffer.getWritePointer(ch);
            for (int n = 0; n < samples; ++n)
                data[n] = equalizers[(size_t)b][(size_t)ch].processSample(data[n]);
        }
#endif
}

void ToneHunterProcessor::timerCallback()
{
#if TONEHUNTER_REFERENCE
    if (++timerTicks % 2 == 0) saveProfile();
#else
    if (++timerTicks % 2 == 0) loadProfile();
#endif
}

void ToneHunterProcessor::saveProfile()
{
    profileFile.getParentDirectory().createDirectory();
    juce::String content = "TONEHUNTER_PROFILE_1\n";
    for (auto& value : captured) content += juce::String(value.load(), 9) + "\n";
    profileFile.replaceWithText(content);
}

void ToneHunterProcessor::loadProfile()
{
    if (!profileFile.existsAsFile()) return;
    const auto lines = juce::StringArray::fromLines(profileFile.loadFileAsString());
    if (lines.size() < bands + 1 || lines[0] != "TONEHUNTER_PROFILE_1") return;
    for (int b = 0; b < bands; ++b)
    {
        const float v = lines[b + 1].getFloatValue();
        if (std::isfinite(v) && v > 0.0f) captured[(size_t)b].store(v);
    }
}

juce::AudioProcessorEditor* ToneHunterProcessor::createEditor()
{
    return new juce::GenericAudioProcessorEditor(*this);
}

void ToneHunterProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}

void ToneHunterProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ToneHunterProcessor();
}
