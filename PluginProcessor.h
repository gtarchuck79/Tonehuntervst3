#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>

class ToneHunterProcessor final : public juce::AudioProcessor, private juce::Timer
{
public:
    ToneHunterProcessor();
    ~ToneHunterProcessor() override = default;
    void prepareToPlay(double, int) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override;
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorValueTreeState parameters;

private:
    static constexpr int bands = 10;
    static constexpr std::array<float, bands> centres { 60, 120, 250, 500, 1000, 2000, 4000, 6000, 9000, 14000 };
    using Filter = juce::dsp::IIR::Filter<float>;
    std::array<std::array<Filter, 2>, bands> analyzers;
    std::array<std::array<Filter, 2>, bands> equalizers;
    std::array<std::atomic<float>, bands> captured;
    std::array<float, bands> targetEnergy {};
    std::array<float, bands> smoothedGain {};
    juce::File profileFile;
    double sampleRate = 44100.0;
    int timerTicks = 0;
    void timerCallback() override;
    void loadProfile();
    void saveProfile();
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameters();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ToneHunterProcessor)
};
