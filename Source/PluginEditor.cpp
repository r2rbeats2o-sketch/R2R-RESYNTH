#include "PluginEditor.h"

R2RResynthAudioProcessorEditor::R2RResynthAudioProcessorEditor(R2RResynthAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p) {
    setSize(900, 560);
    title.setText("R2R RESYNTH", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(30.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, juce::Colour(0xff00e5ff));
    addAndMakeVisible(title);
    sampleLabel.setText(processor.getSampleName(), juce::dontSendNotification);
    sampleLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(sampleLabel);
    statusLabel.setText(processor.getStatusText(), juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, juce::Colour(0xff8b9ba5));
    addAndMakeVisible(statusLabel);
    styleButton(loadButton);
    loadButton.onClick = [this] { loadFromChooser(); };
    addAndMakeVisible(loadButton);
    auto setup = [this](juce::Slider& s, juce::Label& l, const juce::String& name, double min, double max, double value) {
        l.setText(name, juce::dontSendNotification); l.setColour(juce::Label::textColourId, juce::Colours::white);
        l.setJustificationType(juce::Justification::centred);
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 20);
        s.setRange(min, max, 0.001); s.setValue(value); s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff00d8e8));
        s.setColour(juce::Slider::thumbColourId, juce::Colour(0xffff304f)); addAndMakeVisible(l); addAndMakeVisible(s);
    };
    setup(attackSlider, attackLabel, "ATTACK", 0.001, 5.0, processor.getAttack());
    setup(decaySlider, decayLabel, "DECAY", 0.001, 5.0, processor.getDecay());
    setup(sustainSlider, sustainLabel, "SUSTAIN", 0.0, 1.0, processor.getSustain());
    setup(releaseSlider, releaseLabel, "RELEASE", 0.005, 10.0, processor.getRelease());
    setup(tuneSlider, tuneLabel, "TUNE", -24.0, 24.0, processor.getTune());
    setup(gainSlider, gainLabel, "OUTPUT", 0.0, 2.0, processor.getOutputGain());
    setup(rootSlider, rootLabel, "ROOT KEY", 0, 127, processor.getRootKey());
    attackSlider.onValueChange = [this] { processor.setAttack((float)attackSlider.getValue()); };
    decaySlider.onValueChange = [this] { processor.setDecay((float)decaySlider.getValue()); };
    sustainSlider.onValueChange = [this] { processor.setSustain((float)sustainSlider.getValue()); };
    releaseSlider.onValueChange = [this] { processor.setRelease((float)releaseSlider.getValue()); };
    tuneSlider.onValueChange = [this] { processor.setTune((float)tuneSlider.getValue()); };
    gainSlider.onValueChange = [this] { processor.setOutputGain((float)gainSlider.getValue()); };
    rootSlider.onValueChange = [this] { processor.setRootKey((int)rootSlider.getValue()); };
    processor.addChangeListener(this);
}
R2RResynthAudioProcessorEditor::~R2RResynthAudioProcessorEditor() { processor.removeChangeListener(this); }
void R2RResynthAudioProcessorEditor::styleButton(juce::TextButton& b) {
    b.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff181f29));
    b.setColour(juce::TextButton::textColourOffId, juce::Colour(0xffff405b));
}
void R2RResynthAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xff090d13));
    g.setColour(juce::Colour(0xff142633)); g.drawRoundedRectangle(18.0f, 18.0f, (float)getWidth()-36.0f, (float)getHeight()-36.0f, 14.0f, 1.2f);
    g.setColour(juce::Colour(0xff00d8e8)); g.drawLine(34.0f, 82.0f, (float)getWidth()-34.0f, 82.0f, 1.0f);
    auto area = juce::Rectangle<int>(36, 150, getWidth()-72, 100);
    g.setColour(juce::Colour(0xff101b25)); g.fillRoundedRectangle(area.toFloat(), 8.0f);
    const auto& wave = processor.getSample();
    if (wave.getNumSamples() > 1) {
        g.setColour(juce::Colour(0xff00d8e8));
        const int step = juce::jmax(1, wave.getNumSamples() / area.getWidth());
        juce::Path path;
        for (int x = 0; x < area.getWidth(); ++x) {
            const int idx = juce::jmin(wave.getNumSamples()-1, x*step);
            float peak = 0.0f;
            for (int j = idx; j < juce::jmin(idx+step, wave.getNumSamples()); ++j) peak = juce::jmax(peak, std::abs(wave.getSample(0,j)));
            const float y = area.getCentreY() - peak * area.getHeight() * 0.45f;
            if (x == 0) path.startNewSubPath((float)area.getX()+x, y); else path.lineTo((float)area.getX()+x, y);
        }
        g.strokePath(path, juce::PathStrokeType(1.5f));
    } else {
        g.setColour(juce::Colour(0xff667782)); g.drawFittedText("DROP AUDIO SAMPLE HERE", area, juce::Justification::centred, 1);
    }
    g.setColour(juce::Colour(0xffff304f)); g.drawFittedText("ORIGINAL SAMPLE  ->  HARMONIC CONTINUATION", 36, 270, getWidth()-72, 24, juce::Justification::centred, 1);
}
void R2RResynthAudioProcessorEditor::resized() {
    title.setBounds(36, 30, 420, 42); loadButton.setBounds(getWidth()-190, 30, 150, 40);
    sampleLabel.setBounds(36, 98, getWidth()-72, 24); statusLabel.setBounds(36, 122, getWidth()-72, 22);
    const int w = 110, gap = (getWidth()-72-7*w)/6;
    juce::Slider* sliders[] = {&attackSlider,&decaySlider,&sustainSlider,&releaseSlider,&tuneSlider,&gainSlider,&rootSlider};
    juce::Label* labels[] = {&attackLabel,&decayLabel,&sustainLabel,&releaseLabel,&tuneLabel,&gainLabel,&rootLabel};
    for (int i=0;i<7;++i) { const int x=36+i*(w+gap); labels[i]->setBounds(x,330,w,24); sliders[i]->setBounds(x,354,w,150); }
}
bool R2RResynthAudioProcessorEditor::isInterestedInFileDrag(const juce::StringArray& f) { return f.size()>0; }
void R2RResynthAudioProcessorEditor::filesDropped(const juce::StringArray& f, int, int) { if (f.size()>0) processor.loadSample(juce::File(f[0])); }
void R2RResynthAudioProcessorEditor::loadFromChooser() {
    chooser = std::make_unique<juce::FileChooser>("Load a sample", juce::File{}, "*.wav;*.aif;*.aiff;*.mp3");
    chooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this](const juce::FileChooser& fc) {
        const auto file = fc.getResult(); if (file.existsAsFile()) processor.loadSample(file);
    });
}
void R2RResynthAudioProcessorEditor::changeListenerCallback(juce::ChangeBroadcaster*) {
    sampleLabel.setText(processor.getSampleName(), juce::dontSendNotification);
    statusLabel.setText(processor.getStatusText(), juce::dontSendNotification);
    rootSlider.setValue(processor.getRootKey(), juce::dontSendNotification);
    repaint();
}
