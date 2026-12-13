# BunnyMix: Project Specification

> Written when the app was called BunnyMix. It is now **Cherry**; the plan below is unchanged.

A Professional Linux Audio Mixer & Voice Processing Suite.

Build a complete, production-quality Linux alternative to Voicemeeter Potato,
called BunnyMix, designed specifically for Linux, especially Arch Linux and
CachyOS with PipeWire.

## 1. Core Audio Engine

- Use PipeWire as the primary audio infrastructure.
- Support multiple virtual audio inputs and outputs.
- Provide advanced audio routing and mixing.
- Allow independent volume control for every channel.
- Support monitoring and routing between applications.
- Minimize latency and avoid audio glitches.
- Support persistent audio configurations.

## 2. Professional Voice Processing

Professional microphone processing comparable to Voicemeeter Potato or better:

- AI-powered noise suppression
- Noise gate
- Expander
- Compressor
- Equalizer
- Limiter
- De-esser
- Reverb and effects
- Automatic gain control
- Microphone monitoring
- VST3 plugin support
- Custom voice-processing chains

Prioritize natural voice quality. Noise suppression must reduce keyboard
sounds, fans and background noise without making the voice metallic or
robotic. Investigate RNNoise and other suitable open-source noise suppression
technologies.

## 3. Audio Mixer

- Multiple hardware input channels
- Multiple virtual input channels
- Multiple output buses
- Independent A/B routing
- Master volume controls
- Real-time VU meters
- Mute and solo buttons
- Per-channel processing
- Saveable mixer profiles

## 4. Interface Design

A completely custom UI:

- Premium dark interface
- Pastel pink and lavender accents
- Subtle transparency
- Smooth animations
- Professional mixer layout
- Modern typography
- Custom icons
- Fully resizable interface

Do NOT copy Voicemeeter's interface. Create an original visual identity.

## 5. Streaming Integration

- OBS Studio
- Discord
- Gaming applications
- Browsers
- Separate microphone and desktop audio routing
- Multiple virtual microphones

## 6. Technical Requirements

- C++ or Rust for the audio engine
- PipeWire for audio infrastructure
- JUCE where appropriate
- Qt/QML for the graphical interface
- Modular architecture
- Target CachyOS, Arch Linux and other PipeWire-based distributions

## 7. Development Instructions

Do not create a fake UI or a visual prototype with non-functional controls.
Every feature must connect to a real backend implementation.

Build incrementally:

1. Research architecture and dependencies
2. Design the system architecture
3. Implement the PipeWire audio engine
4. Implement virtual audio routing
5. Implement microphone processing
6. Build the GUI
7. Integrate all components
8. Test audio quality, latency, stability and CPU usage
9. Package the application for Arch Linux

Explain architectural decisions and maintain clean, documented code. Do not
pretend unfinished features work. Clearly identify implemented, partially
implemented and planned features.

The final goal is a genuinely usable, professional Linux audio workstation
and voice-processing application named BunnyMix.

## 8. Visual Identity: Pink Bunny Aesthetic 🐰

A unique, adorable, feminine visual identity.

### Color palette

- Soft pastel pink
- Baby pink
- Lavender purple
- Soft white
- Deep plum backgrounds
- Subtle pink gradients

Absolutely NO blue color schemes.

### Bunny theme

- Custom cute bunny mascot
- Small bunny illustrations throughout the interface
- Bunny-inspired application icon
- Custom bunny loading animations
- Tiny bunny details on buttons and panels
- Optional animated bunny mascot in the corner
- Cute bunny-themed empty states

### UI style

- Premium dark-mode interface with pink and lavender accents
- Soft rounded corners
- Transparency and subtle blur
- Elegant, clean typography
- Delicate shadows and glowing pink highlights
- Smooth transitions and animations

### Important

The application must remain a serious professional audio engineering tool.
The bunny aesthetic should enhance the experience without sacrificing
usability, performance or readability. The whole application should feel like
a beautiful custom Linux desktop application with a consistent pink bunny
identity.
