# TON3K Standalone — independent desktop rewrite

**Status: development, not feature-equivalent to Base.** No automatic release publication. The branch builds the new native application from this directory only. Previous Qt and Native-derived desktop experiments remain in Git history, not dependencies of the new target.

## Reference

- TON3K Base/PiSound, commit 795d2f01a434654ccca98514117f80d7dea7941a: functional and visual specification, not linked application code.
- TONE3000 upstream, commit 929a400d7d6baf363f9fa647dbf75204371aef81: architectural reference; particularly plugin/docs/native-ui.md, plugin/src/StandaloneAudioSettings.cpp, plugin/src/NamEngine.cpp and plugin/src/ProcessorModelLoader.cpp. MIT source inspected; no upstream application code copied in this initial rewrite.
- JUCE 8.0.11 and NAM Core d3189ed482ded880c128bf312941266c4fa5ceec are dependencies. Their respective licences apply; review third-party notices before distributing release binaries.

## Design

A native JUCE application owns the device manager and audio callback. No plugin wrapper, Python, HTTP, Qt, embedded browser or Base/Native source includes. The fixed logical surface scales to the window; local filesystem browsing and file choosers use real paths. Four persistent presets. The worker loads complete rigs off the audio callback; invalid loads retain the last good rig. The callback consumes independent atomic controls and swaps prepared objects at a block boundary, leaving reclamation to the UI thread. NAM pedal and amplifier are separate stages and independent bypasses crossfade over 480 samples. IRs are parallel, not serial. The engine test uses distinct synthetic gains and asserts actual output with both pedal states and amplifier bypass. Calibration references NAM 2 only.

## Build and current limits

Build with CMake from standalone/ and the pinned NAM dependency at the repository root. Windows x64 and universal macOS CI must build and pass CTest before an artifact is made. Artifacts are not stable releases; real audio device, visual and functional acceptance remain necessary.

Implemented in source: native window and settings, Audio OFF on startup, real device selection, NAM and mono WAV IR paths, quality selection for slimmable captures, independent bypasses, six controls, effects, four presets, metadata calibration, local filesystem tree, waveform, playback, speed, seek, loop, metronome and a basic tuner.

Open acceptance items (do not claim complete):
- Device/model rates other than 48 kHz: currently guitar processing requires 48 kHz. A high-quality chain-domain resampling boundary is required for full parity.
- Practice speed currently changes pitch; independent pitch/tempo and Guitar Pro score rendering are missing.
- Exact Base artwork, smart search, favorites, metadata viewer, all layout interactions, complete knob readout semantics and visual parity are missing.
- Effects use JUCE DSP approximations; Base DaisySP curves, gain staging, response and transition parity need numerical comparison. Tuner is a basic zero-crossing estimator, not a validated guitar tuner.
- Native audio device selection, persistence, startup, file selection, meter rendering and pedal audible bypass must be checked on physical hardware. CI is not hardware acceptance.
- TONE3000 cloud integration and state migration are not implemented.
- Verify licence notices and macOS signing/notarization before release.

PiSound Base is the product reference. Do not remove its functionality or change other branches to make a desktop build pass.
