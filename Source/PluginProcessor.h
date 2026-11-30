#pragma once
#include <JuceHeader.h>
#include <array>
#include <vector>

class R2RResynthAudioProcessor final : public juce::AudioProcessor,
                                       public juce::ChangeBroadcaster {
public:
    R2RResynthAudioProcessor();
    ~R2RResynthAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "R2R RESYNTH"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    bool loadSample(const juce::File& file);
    juce::String getSampleName() const { return sampleName; }
    juce::String getStatusText() const { return statusText; }
    const juce::AudioBuffer<float>& getSample() const { return sample; }
    int getRootKey() const { return rootKey; }
    void setRootKey(int key);
    void setTune(float semitones) { tuneSemitones = juce::jlimit(-24.0f, 24.0f, semitones); }
    float getTune() const { return tuneSemitones; }
    void setAttack(float v) { attack = juce::jlimit(0.001f, 5.0f, v); }
    void setDecay(float v) { decay = juce::jlimit(0.001f, 5.0f, v); }
    void setSustain(float v) { sustain = juce::jlimit(0.0f, 1.0f, v); }
    void setRelease(float v) { release = juce::jlimit(0.005f, 10.0f, v); }
    float getAttack() const { return attack; }
    float getDecay() const { return decay; }
    float getSustain() const { return sustain; }
    float getRelease() const { return release; }
    void setOutputGain(float v) { outputGain = juce::jlimit(0.0f, 2.0f, v); }
    float getOutputGain() const { return outputGain; }

private:
    struct Partial { float frequency = 0.0f, amplitude = 0.0f; };
    struct Voice {
        bool active = false, released = false;
        int note = 60;
        double position = 0.0, rate = 1.0;
        float env = 0.0f, releaseStep = 0.0f;
        std::array<double, 24> phases {};
    };
    void analyseContinuation();
    void startVoice(int note, float velocity);
    void stopVoice(int note);
    float nextEnvelope(Voice& voice);
    juce::AudioFormatManager formats;
    juce::AudioBuffer<float> sample;
    juce::String sampleName = "No sample loaded";
    juce::String statusText = "Drop a sample here or click LOAD";
    double sourceSampleRate = 44100.0, hostSampleRate = 44100.0;
    int rootKey = 60;
    float tuneSemitones = 0.0f, attack = 0.01f, decay = 0.15f, sustain = 0.8f, release = 0.45f, outputGain = 0.8f;
    std::array<Partial, 24> partials {};
    int partialCount = 0;
    std::array<Voice, 32> voices {};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(R2RResynthAudioProcessor)
};
