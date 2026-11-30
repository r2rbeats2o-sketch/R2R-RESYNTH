# R2R RESYNTH

R2R RESYNTH is a sample-continuation instrument: it plays the imported recording at its original speed and character, then transitions into a harmonic continuation after the source ends. MIDI note-off releases the voice naturally.

## Build
- Windows 10/11 x64
- C++17
- JUCE 8 (fetched by CMake)
- VST3 and Standalone formats

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

The VST3 is generated under `build/R2R RESYNTH_artefacts/Release/VST3`.

## Initial implementation
- WAV/AIFF import through JUCE AudioFormatManager
- Drag-and-drop audio files
- Polyphonic MIDI sample playback
- Root-note selection and semitone tuning
- ADSR, sample gain, waveform display and keyboard note audition
- Harmonic continuation estimated from the sample tail (no repeated sample loop)
- Black/cyan/red interface

MP3 decoding depends on the JUCE build configuration and platform codecs; WAV and AIFF are the recommended formats.

## Continuation model
The original recording is played unchanged. At its end, the engine uses a short tail analysis to estimate a stable fundamental and harmonic partials, then synthesizes a phase-continuous decaying continuation. This is a practical first implementation, not a promise of perfect reconstruction for every noisy or polyphonic recording. Chords are handled by retaining multiple spectral peaks.

## License
All rights reserved by the repository owner unless a separate license is added.
