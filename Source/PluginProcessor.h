#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/SynthEngine.h"
#include "dsp/Presets.h"
#include "dsp/fx/FxChain.h"
#include <atomic>

class LibellaProcessor : public juce::AudioProcessor
{
public:
    LibellaProcessor();
    ~LibellaProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Libella"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return (int) libella::factoryPresets().size(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // tempo for the effects: host tempo (plugin) or MIDI clock (standalone, else 120)
    std::atomic<double> currentBpm { 120.0 };
    std::atomic<bool> midiClockRunning { false };
    std::atomic<int> tempoSource { 0 }; // 0 internal, 1 host, 2 MIDI clock

    // MIDI learn: right-click a control -> startLearn(index), then move a controller
    void startLearn (int paramIndex) { learnParam.store (paramIndex); }
    void cancelLearn() { learnParam.store (-1); }
    void clearLearn (int paramIndex);
    int learningParam() const { return learnParam.load(); }
    int ccForParam (int paramIndex) const;

private:
    libella::SynthEngine engine;
    libella::fx::FxChain fx;
    int currentProgram = 0;
    std::array<std::atomic<int>, 128> ccMap;   // CC -> parameter index, -1 = none
    std::atomic<int> learnParam { -1 };
    std::array<std::atomic<float>*, libella::NUM_PARAMS> raw {};
    libella::SynthParams params;

    // MIDI clock (24 ppqn) -> tempo
    double clockSamples = 0.0, lastClockSample = -1.0, clockPeriodAvg = 0.0;
    int64_t sampleCounter = 0;
    double sampleRate = 48000.0;

    void handleMidi (const juce::MidiMessage& m, int64_t absSample);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LibellaProcessor)
};
