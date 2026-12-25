#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Analyzer.h"
#include "Settings.h"

class AnalyzerProcessor : public juce::AudioProcessor,
                          public juce::ChangeBroadcaster
{
public:
    AnalyzerProcessor();

    void prepareToPlay(double rate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer&) override  { run(b); }
    void processBlock(juce::AudioBuffer<double>& b, juce::MidiBuffer&) override { run(b); }
    bool supportsDoublePrecisionProcessing() const override { return true; }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Spectrum Analyzer"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    int  get(int i) const { return values[i].load(); }
    void set(int i, int v);
    void saveAsDefault();

    juce::PropertiesFile& properties() { return *store.getUserSettings(); }

    sa::Analyzer analyzer;
    std::atomic<int> width { 653 }, height { 261 };

private:
    std::atomic<int> values[sa::Count];
    double sampleRate = 44100;
    int program = 0;
    juce::ApplicationProperties store;

    void updateAnalyzer();

    template <typename T> void run(juce::AudioBuffer<T>& buffer)
    {
        // audio passes through untouched
        const int ch = buffer.getNumChannels();
        if (ch == 0 || buffer.getNumSamples() == 0)
            return;
        analyzer.process(buffer.getReadPointer(0), buffer.getReadPointer(ch > 1 ? 1 : 0),
                         buffer.getNumSamples(), get(sa::inputChannel));
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AnalyzerProcessor)
};
