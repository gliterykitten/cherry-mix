# Changelog

All notable changes to Cherry are listed here. Versions follow [Semantic Versioning](https://semver.org/).

## [1.0.1] - 2026-12-13

### Changed
- Bigger interface by default: everything (text, buttons and spacing) is now 125 % of the 1.0.0 size, and the smallest captions grew one more pixel on top, so no text is tiny.
- Labels in sentence case with full words ("Threshold" instead of "THRESH"), instead of letter-spaced capitals.
- New setting, General → Appearance → Interface size: 100 %, 125 %, 150 % or 175 %. The whole window scales together, so no text gets cut off.

### Fixed
- Cherry could open as a blank white window on computers with a graphics card. The Automatic renderer now always uses Qt's software renderer, which works everywhere; GPU rendering is still available in Application → Performance.

## [1.0.0] - 2026-12-13

First stable release.

### Added
- One window with a sidebar of four groups (General, Audio, Mixer, Application) and 19 pages, opening on General → Welcome.
- Virtual inputs (Cherry Desktop, Music, Voice Chat) and virtual microphones (Stream Mic, Chat Mic, Stream Desktop) on PipeWire.
- Mixer with volume, balance, mute, solo, mono and routing from every channel to every output.
- Voice chain: RNNoise noise suppression, high-pass, gate, expander, AGC, 5-band EQ, de-esser, compressor, reverb and limiter, in any order, with the Natural, Broadcast, Noisy room and Bypass presets.
- App routing, profiles, automatic re-linking of unplugged devices, and a live microphone bar (waveform or spectrum).
- AppImage that can add itself to the app menu (`--install-menu-entry`), an Arch package, a desktop entry and icons.
- Headless engine with a systemd user service, and the `bunnymix-offline` and `bunnymix-latency` tools.
- `bunnymix-offline --preset NAME` runs a recording through a voice preset exactly as the app applies it.
- Voice-preset benchmark (`tests/quality/preset_eval.py`): noise floor, fidelity, spectral distance, musical noise and clean-speech colouring.

### Changed
- Noisy room preset: 30 dB noise reduction and the noise gate, instead of 45 dB with the voice-activity duck. The pauses no longer turn chirpy (musical-noise score 82 → 49) and the voice keeps the same fidelity. See [docs/PERFORMANCE.md](docs/PERFORMANCE.md).

### Known limitations
- The window and the background engine can't run at the same time yet.
- Bus EQ has no controls in the window yet; channel and output counts are changed in the config file.
