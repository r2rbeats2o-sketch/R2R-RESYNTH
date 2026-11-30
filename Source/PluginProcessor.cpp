#include "PluginProcessor.h"
#include "PluginEditor.h"

R2RResynthAudioProcessor::R2RResynthAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)) {
    formats.registerBasicFormats();
}
void R2RResynthAudioProcessor::prepareToPlay(double sr, int) { hostSampleRate = sr; }
void R2RResynthAudioProcessor::releaseResources() {}
bool R2RResynthAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
        || l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}
void R2RResynthAudioProcessor::setRootKey(int k) { rootKey = juce::jlimit(0, 127, k); }
bool R2RResynthAudioProcessor::loadSample(const juce::File& file) {
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (!reader) { statusText = "Unsupported audio file"; sendChangeMessage(); return false; }
    const auto length = juce::jlimit<int64>(1, 100000000, (int64) reader->lengthInSamples);
    juce::AudioBuffer<float> incoming((int) reader->numChannels, (int) length);
    reader->read(&incoming, 0, (int) length, 0, true, true);
    sample = std::move(incoming);
    sourceSampleRate = reader->sampleRate;
    sampleName = file.getFileName();
    statusText = juce::String(sample.getNumSamples()) + " samples  |  " + juce::String(sourceSampleRate, 0) + " Hz";
    analyseContinuation();
    sendChangeMessage();
    return true;
}
void R2RResynthAudioProcessor::analyseContinuation() {
    partialCount = 0;
    if (sample.getNumSamples() < 256) return;
    constexpr int n = 2048;
    const int count = juce::jmin(n, sample.getNumSamples());
    std::vector<float> mono((size_t)n, 0.0f);
    const int start = sample.getNumSamples() - count;
    for (int i = 0; i < count; ++i) {
        float x = 0.0f;
        for (int c = 0; c < sample.getNumChannels(); ++c) x += sample.getSample(c, start + i);
        x /= (float) sample.getNumChannels();
        const float w = 0.5f - 0.5f * std::cos(juce::MathConstants<float>::twoPi * (float)i / (float)juce::jmax(1, count - 1));
        mono[(size_t)(n - count + i)] = x * w;
    }
    std::vector<float> mags((size_t)n / 2, 0.0f);
    for (int k = 1; k < n / 2; ++k) {
        double re = 0.0, im = 0.0;
        for (int i = 0; i < n; ++i) {
            const double a = juce::MathConstants<double>::twoPi * k * i / n;
            re += mono[(size_t)i] * std::cos(a);
            im -= mono[(size_t)i] * std::sin(a);
        }
        mags[(size_t)k] = (float)std::sqrt(re * re + im * im) * (2.0f / (float)n);
    }
    std::vector<int> peaks;
    for (int k = 2; k < n / 2 - 1; ++k)
        if (mags[(size_t)k] > mags[(size_t)k - 1] && mags[(size_t)k] >= mags[(size_t)k + 1] && mags[(size_t)k] > 0.00005f)
            peaks.push_back(k);
    std::sort(peaks.begin(), peaks.end(), [&](int a, int b) { return mags[(size_t)a] > mags[(size_t)b]; });
    partialCount = juce::jmin((int)partials.size(), (int)peaks.size());
    for (int i = 0; i < partialCount; ++i) {
        const int bin = peaks[(size_t)i];
        partials[(size_t)i] = { (float)bin * (float)sourceSampleRate / (float)n, mags[(size_t)bin] };
    }
    if (partialCount > 0) {
        const float f = partials[0].frequency;
        const int midi = juce::jlimit(0, 127, (int)std::round(69.0 + 12.0 * std::log2(juce::jmax(1.0f, f) / 440.0f)));
        const int nearestC = juce::jlimit(0, 127, (int)std::round(midi / 12.0) * 12);
        rootKey = nearestC;
    }
}
void R2RResynthAudioProcessor::startVoice(int note, float velocity) {
    auto it = std::find_if(voices.begin(), voices.end(), [](const Voice& v) { return !v.active; });
    if (it == voices.end()) it = voices.begin();
    *it = Voice{};
    it->active = true; it->note = note;
    const float semis = (float)(note - rootKey) + tuneSemitones;
    it->rate = std::pow(2.0, semis / 12.0) * sourceSampleRate / juce::jmax(1.0, hostSampleRate);
    it->env = 0.0f;
    (void)velocity;
}
void R2RResynthAudioProcessor::stopVoice(int note) {
    for (auto& v : voices) if (v.active && v.note == note && !v.released) {
        v.released = true;
        const float seconds = juce::jmax(0.005f, release);
        v.releaseStep = v.env / (seconds * (float)hostSampleRate);
    }
}
float R2RResynthAudioProcessor::nextEnvelope(Voice& v) {
    if (!v.released) {
        const float attackStep = 1.0f / juce::jmax(1.0f, attack * (float)hostSampleRate);
        if (v.env < 1.0f) v.env = juce::jmin(1.0f, v.env + attackStep);
        else v.env = juce::jmax(sustain, v.env - (1.0f - sustain) / juce::jmax(1.0f, decay * (float)hostSampleRate));
    } else {
        v.env = juce::jmax(0.0f, v.env - v.releaseStep);
        if (v.env <= 0.00001f) v.active = false;
    }
    return v.env;
}
void R2RResynthAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    for (const auto metadata : midi) {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn()) startVoice(msg.getNoteNumber(), msg.getFloatVelocity());
        else if (msg.isNoteOff()) stopVoice(msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) for (auto& v : voices) v.active = false;
    }
    if (sample.getNumSamples() == 0) return;
    const int channels = buffer.getNumChannels();
    for (int s = 0; s < buffer.getNumSamples(); ++s) {
        float outL = 0.0f, outR = 0.0f;
        for (auto& v : voices) {
            if (!v.active) continue;
            const float env = nextEnvelope(v);
            float l = 0.0f, r = 0.0f;
            if (v.position < sample.getNumSamples()) {
                const int i = juce::jlimit(0, sample.getNumSamples() - 1, (int)v.position);
                const int i2 = juce::jmin(i + 1, sample.getNumSamples() - 1);
                const float frac = (float)(v.position - i);
                auto read = [&](int ch) { const int sc = juce::jmin(ch, sample.getNumChannels() - 1); return sample.getSample(sc, i) + frac * (sample.getSample(sc, i2) - sample.getSample(sc, i)); };
                l = read(0); r = sample.getNumChannels() > 1 ? read(1) : l;
                v.position += v.rate;
            } else {
                for (int p = 0; p < partialCount; ++p) {
                    const auto& part = partials[(size_t)p];
                    const double freq = part.frequency * v.rate * hostSampleRate / juce::jmax(1.0, sourceSampleRate);
                    v.phases[(size_t)p] += juce::MathConstants<double>::twoPi * freq / hostSampleRate;
                    if (v.phases[(size_t)p] > juce::MathConstants<double>::twoPi) v.phases[(size_t)p] -= juce::MathConstants<double>::twoPi;
                    const float x = std::sin((float)v.phases[(size_t)p]) * part.amplitude * 0.35f;
                    l += x; r += x;
                }
            }
            const float gain = env * outputGain;
            outL += l * gain; outR += r * gain;
        }
        if (channels > 0) buffer.addSample(0, s, outL);
        if (channels > 1) buffer.addSample(1, s, outR);
    }
}
juce::AudioProcessorEditor* R2RResynthAudioProcessor::createEditor() { return new R2RResynthAudioProcessorEditor(*this); }
void R2RResynthAudioProcessor::getStateInformation(juce::MemoryBlock& dest) {
    juce::MemoryOutputStream stream(dest, true);
    stream.writeInt(1);
    stream.writeString(sampleName);
    stream.writeInt(rootKey);
    stream.writeFloat(tuneSemitones);
    stream.writeFloat(attack);
    stream.writeFloat(decay);
    stream.writeFloat(sustain);
    stream.writeFloat(release);
    stream.writeFloat(outputGain);
}
void R2RResynthAudioProcessor::setStateInformation(const void* data, int size) {
    if (data == nullptr || size <= 0) return;
    juce::MemoryInputStream stream(data, (size_t)size, false);
    if (stream.readInt() != 1) return;
    sampleName = stream.readString();
    rootKey = juce::jlimit(0, 127, stream.readInt());
    tuneSemitones = juce::jlimit(-24.0f, 24.0f, stream.readFloat());
    attack = juce::jlimit(0.001f, 5.0f, stream.readFloat());
    decay = juce::jlimit(0.001f, 5.0f, stream.readFloat());
    sustain = juce::jlimit(0.0f, 1.0f, stream.readFloat());
    release = juce::jlimit(0.005f, 10.0f, stream.readFloat());
    outputGain = juce::jlimit(0.0f, 2.0f, stream.readFloat());
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new R2RResynthAudioProcessor(); }
