# Changelog

New versions of Cherry are listed here. Versions follow [Semantic Versioning](https://semver.org/).

## [1.1.0] - 2026-12-19

- **Cherry Microphone is your default input.** Cherry makes its processed mic the system's default input, so Discord, OBS, browsers and games use your clean voice without picking a device. WirePlumber keeps the choice across reboots, and apps go back to your real mic while Cherry isn't running. Cherry's own Microphone channel keeps listening to your real mic, so it never records itself. Turn it off under Audio → Audio Devices.
- **Tray icon.** A cherry in your system tray with Show Cherry, Hide Cherry, Start with System and Quit Cherry. Clicking it brings the window back.
- **Closing hides.** Closing the window (or Super+Q on Hyprland) hides Cherry and the audio keeps running. Opening Cherry again from the app menu shows the same window. Quit from the tray or with Ctrl+Q.
- **Comes back on its own.** If PipeWire or WirePlumber restarts, Cherry reconnects and its devices come back, with no need to restart it.
- **Start with System** starts Cherry hidden in the tray.
- The virtual mic that was called Chat Mic is now Cherry Microphone.

## [1.0.3] - 2026-12-13

The first release of Cherry. Here's what's in it:

- **A mixer for PipeWire.** Volume, balance, mute, solo and mono on every channel, level meters, and A/B buttons to send each channel wherever you want.
- **Virtual devices.** Inputs your apps can play into (Cherry Desktop, Music, Voice Chat) and microphones OBS and Discord can record from (Stream Mic, Chat Mic, Stream Desktop).
- **A clean voice.** AI noise removal (RNNoise), high-pass, noise gate, expander, auto gain, a 5-band EQ, de-esser, compressor, reverb and limiter, in any order, on any channel. Three presets to start with: Natural, Broadcast and Noisy room.
- **App routing.** Move any app's sound to any Cherry channel.
- **Profiles**, so you can switch between setups like "Streaming" and "Calls" in one click.
- **Plug and unplug freely.** Devices reconnect on their own when you plug them back in.
- **A live mic bar** that shows your voice as a wave or a spectrum, before or after the voice chain.
- **One window** with a searchable sidebar (Ctrl+F), smooth scrolling and a soft pink look. The text size goes from 100 to 175 %.
- **A background engine** that runs without the window, as a systemd user service.
- **AppImage** for any distro, plus a package script for Arch and CachyOS.
