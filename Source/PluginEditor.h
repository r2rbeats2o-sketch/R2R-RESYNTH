#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class R2RResynthAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                             private juce::FileDragAndDropTarget,
                                             private juce::ChangeListener {
public:
    explicit R2RResynthAudioProcessorEditor(R2RResynthAudioProcessor&);
    ~R2RResynthAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    bool isInterestedInFileDrag(const juce::StringArray&) override;
    void filesDropped(const juce::StringArray&, int, int) override;
    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    void loadFromChooser();
    void styleButton(juce::TextButton&);
    R2RResynthAudioProcessor& processor;
    juce::TextButton loadButton{"LOAD SAMPLE"};
    juce::Label title, sampleLabel, statusLabel;
    juce::Slider attackSlider, decaySlider, sustainSlider, releaseSlider, tuneSlider, gainSlider, rootSlider;
    juce::Label attackLabel, decayLabel, sustainLabel, releaseLabel, tuneLabel, gainLabel, rootLabel;
    std::unique_ptr<juce::FileChooser> chooser;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(R2RResynthAudioProcessorEditor)
};
