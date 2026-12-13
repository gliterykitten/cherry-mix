Meet Cherry: a mixer and voice studio for PipeWire on Linux.

Cherry gives you virtual devices, routing and a clean-sounding microphone in one soft pink window. Your stream gets your voice and your desktop audio on separate tracks, Discord hears only your voice, and you still hear everything in your headphones.

## Install

Download **Cherry-1.0.3-x86_64.AppImage** below, then:

```bash
chmod +x Cherry-1.0.3-x86_64.AppImage
```

```bash
./Cherry-1.0.3-x86_64.AppImage --install-menu-entry
```

That's it! Cherry is now in your app menu. The [README](https://github.com/gliterykitten/cherry-mix#install) has the full install guide and a [5-minute setup tutorial](https://github.com/gliterykitten/cherry-mix#tutorial-set-up-your-studio-in-5-minutes).

## What you get

- **A mixer** with volume, mute, solo and level meters on every channel, and A/B buttons to send each one wherever you want.
- **Virtual devices** your apps can play into, and virtual mics OBS and Discord can record from.
- **A clean voice**: AI noise removal plus EQ, compressor, gate, de-esser and limiter. Pick Natural, Broadcast or Noisy room and you're done, or tweak every knob yourself.
- **App routing**: move any app's sound to any channel.
- **Profiles** to switch between setups in one click.
- **A live mic bar** that shows your voice as you talk.
- **Cherry adds no delay** to your desktop audio on its way to your headphones.

## Requirements

A Linux desktop with PipeWire and `fuse3` (for the AppImage). The AppImage needs glibc 2.39 or newer (Ubuntu 24.04, Fedora 40, current Arch and CachyOS).

Found a bug or have an idea? [Open an issue](https://github.com/gliterykitten/cherry-mix/issues).
