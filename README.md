<p align="center"><img src="assets/icons/cherry.svg" width="112" alt="Cherry icon: two hand-drawn cherries with a pink leaf on a soft pink tile"></p>

<h1 align="center">Cherry</h1>

<p align="center"><b>A mixer and voice studio for PipeWire on Linux</b><br>
Virtual devices, routing and a clean, natural-sounding microphone for streaming and voice chat.</p>

<p align="center">
<a href="https://github.com/gliterykitten/cherry-mix/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/gliterykitten/cherry-mix?color=e58fb0&label=release"></a>
<img alt="License: GPL-3.0-or-later" src="https://img.shields.io/badge/license-GPL--3.0-d98aa6">
<img alt="Platform: Linux, PipeWire" src="https://img.shields.io/badge/Linux-PipeWire-c97b98">
<img alt="Qt 6" src="https://img.shields.io/badge/Qt-6-f2a0c0">
</p>

<p align="center">
<a href="#install">Install</a> ·
<a href="#tutorial-set-up-your-studio-in-5-minutes">Tutorial</a> ·
<a href="#features">Features</a> ·
<a href="#sound-quality-and-performance">Sound quality</a> ·
<a href="#building-from-source">Build</a> ·
<a href="CHANGELOG.md">Changelog</a>
</p>

![Cherry opens on General → Welcome](docs/screenshots/welcome.png)

## What is Cherry?

Cherry is a virtual audio mixer for Linux, similar in spirit to Voicemeeter on Windows, built natively for PipeWire.

It adds virtual devices to your system: **inputs** your apps play into, and **virtual microphones** that OBS and Discord record from. Any source can go to any output, so:

- your stream gets your voice and your desktop audio on separate tracks,
- Discord hears only your clean microphone,
- and you hear everything in your headphones.

Your microphone goes through a full voice chain: AI noise suppression (RNNoise) for fans, keyboards and hum, plus a high-pass filter, noise gate, EQ, compressor, de-esser and limiter. One click on a preset (Natural, Broadcast or Noisy room) gives a good result, and every module can be adjusted.

Cherry adds no buffering of its own, so desktop audio reaches your headphones with exactly the same delay as without Cherry.

```
 Microphone ─┐                          ┌─ A1 Headphones    (your real output)
 Line in ────┤   voice chain per strip  │  A2 / A3           (more outputs)
             ├──► fader · mute · solo ──┤
 Desktop ────┤   route to any bus       │  B1 Stream Mic     ─► OBS
 Music ──────┤                          │  B2 Chat Mic       ─► Discord
 Voice Chat ─┘                          └─ B3 Stream Desktop ─► OBS desktop audio
 (virtual inputs:                           (virtual microphones)
  apps play into these)
```

| Microphone | Audio Routing |
|---|---|
| ![Microphone page](docs/screenshots/microphone.png) | ![Audio Routing page](docs/screenshots/routing.png) |
| **Audio Mixer** | **Noise Reduction** |
| ![Audio Mixer page](docs/screenshots/mixer.png) | ![Noise Reduction page](docs/screenshots/noise-spectrum.png) |
| **Overview** | **Equalizer** |
| ![Overview page](docs/screenshots/overview.png) | ![Equalizer page](docs/screenshots/equalizer.png) |

## Install

Cherry needs a Linux desktop running **PipeWire**, which is the default on Arch, CachyOS, Fedora, Ubuntu 22.10+ and most current distros.

### Option A: AppImage (any distro, recommended)

**1. Download** [`Cherry-1.0.3-x86_64.AppImage`](https://github.com/gliterykitten/cherry-mix/raw/download/Cherry-1.0.3-x86_64.AppImage) (also on the [Releases](https://github.com/gliterykitten/cherry-mix/releases) page), or in a terminal:

```bash
curl -LO https://github.com/gliterykitten/cherry-mix/raw/download/Cherry-1.0.3-x86_64.AppImage
```

**2. Make it executable:**

```bash
chmod +x Cherry-1.0.3-x86_64.AppImage
```

**3. Add it to your app menu and start it:**

```bash
./Cherry-1.0.3-x86_64.AppImage --install-menu-entry
```

From now on, open **Cherry** from your app launcher like any other app. You can also add or remove the menu entry inside Cherry, under **General → General → App menu**. If you move the AppImage, open it once from the new place and the menu entry follows it.

The AppImage brings its own Qt and RNNoise and uses your system's PipeWire. It needs `fusermount` from the `fuse3` package (already installed on most desktops; on Arch, `sudo pacman -S fuse3`).

### Option B: Arch Linux / CachyOS package

This builds Cherry from source as a normal pacman package, linked against your system's Qt.

```bash
sudo pacman -S --needed git base-devel
```
```bash
git clone https://github.com/gliterykitten/cherry-mix.git
```
```bash
cd cherry-mix
```
```bash
./packaging/arch/build-package.sh
```

The script installs the dependencies, compiles Cherry, runs the unit tests and installs the package. It asks for your password and a `Y` to confirm. Then start **Cherry** from your app menu, or run `cherry`.

### Updating

- **AppImage:** download the new file, then run it once with `--install-menu-entry` (or replace the old file in place).
- **Arch package:** go into the `cherry-mix` folder, run `git pull`, then run `./packaging/arch/build-package.sh` again.

Your mix, profiles and settings are kept across updates (they live in `~/.config/bunnymix/`, the project's internal name).

### Uninstalling

- **AppImage:** in Cherry, click **General → General → App menu → Remove**, then delete the file.
- **Arch package:** run `sudo pacman -R bunnymix`.

To also remove your settings, delete `~/.config/bunnymix/`.

## Tutorial: set up your studio in 5 minutes

Cherry opens on **General → Welcome**, which walks you through the same steps with a button for each.

**1. Choose your headphones.**
Open **Audio → Audio Devices** and choose your headphones or speakers for **A1**. This is what you hear.

**2. Check your microphone.**
Open **Audio → Microphone**. The Microphone channel follows your system default mic; choose a specific one if you prefer. Talk, and the bar at the bottom shows your voice live.

**3. Clean up your voice.**
Open **Audio → Audio Processing** and click a preset:

| Preset | Use it for |
|---|---|
| **Natural** | A quiet room. Light noise reduction, gentle levelling. The best place to start. |
| **Broadcast** | Streaming and podcasts. Fuller, more even, "radio" sound. |
| **Noisy room** | Fans, PC noise, a loud keyboard. Stronger noise reduction plus a gate that silences the pauses. |
| **Bypass** | Your raw microphone. |

Switch the mic bar to **Clean** to see your voice exactly as Discord and OBS receive it.

**4. Send your desktop audio through Cherry.**
Set your system output to **Cherry Desktop** in your desktop's sound settings, or move single apps on **Mixer → Audio Routing**. Point a music player at **Cherry Music** to control it separately.

**5. Connect OBS.**
Add two *Audio Input Capture* sources: **Cherry Stream Mic** (your voice) and **Cherry Stream Desktop** (your desktop audio). They arrive as separate tracks.

**6. Connect Discord.**
In *Voice & Video*, set Input to **Cherry Chat Mic** and Output to **Cherry Voice Chat**. Turn off Discord's own noise suppression and echo cancellation, because Cherry already cleans your voice and doing it twice makes it sound worse.

**7. Balance the mix.**
On **Mixer → Audio Mixer**, set each channel's volume and choose with the A/B buttons where it goes. For example, keep game audio off the Chat Mic so your friends don't hear it twice.

**8. Save it.**
Under **General → General → Profiles**, save the setup as a profile ("Streaming", "Gaming", "Calls") and switch between them in one click.

### Tips

- Text too small or too big? **General → Appearance → Interface size** (100–175 %), then click **Restart Cherry**.

- Double-click a slider to reset it. Click anywhere on a slider to jump there; hold Shift for fine control.
- On the Equalizer, drag a dot left and right for frequency, up and down for gain, and use the mouse wheel for width.
- Keyboard: Ctrl+1 to Ctrl+4 pick a group, Ctrl+F searches every setting, Ctrl+Q quits.
- `cherry --page mixer` opens a page directly.

### Hyprland

Cherry's Wayland app id is `cherry`:

```ini
# ~/.config/hypr/hyprland.conf
windowrulev2 = float, class:^(cherry)$                 # optional: open floating
windowrulev2 = opacity 0.98 0.96, class:^(cherry)$     # optional: with blur behind it
```

### Run without the window

```bash
systemctl --user enable --now bunnymix-engine
```

The background engine uses the setup saved by the window. Only one of the two can run at a time, and the window tells you if the service is active.

### Troubleshooting

| Problem | Fix |
|---|---|
| "Cherry couldn't reach PipeWire" | Start PipeWire: `systemctl --user enable --now pipewire pipewire-pulse wireplumber` |
| No sound in your headphones | **Audio → Audio Devices** → choose your headphones for **A1** |
| OBS or Discord doesn't list the Cherry mics | Cherry (or its background service) must be running; the virtual devices exist only while it is |
| Moving apps between devices doesn't work | Install `wireplumber` |
| *fusermount not found* when starting the AppImage | Install `fuse3` |
| Cherry isn't in the app menu after `--install-menu-entry` | Some launchers rescan only at login: log out and back in |
| Text is too small or too big | **General → Appearance → Interface size**, then **Restart Cherry** |
| The window is blank or white | Start it with `--renderer software` and set **Application → Performance → Renderer** to Automatic or Software |
| Cherry uses a lot of memory (200 MB or more) | Check **Application → Performance → Renderer**: Automatic uses about 95 MB; GPU loads your graphics driver and can use more than twice that |

## Features

- **One window**: a sidebar with four groups (General, Audio, Mixer, Application) and 19 pages, searchable with Ctrl+F.
- **Virtual inputs** (`Cherry Desktop`, `Music`, `Voice Chat`) and **virtual microphones** (`Stream Mic`, `Chat Mic`, `Stream Desktop`).
- **Mixer**: per-channel volume, balance, mute, solo, mono, and routing to any output; meters with peak hold.
- **Voice chain**: AI noise suppression (RNNoise), high-pass, noise gate, expander, AGC, 5-band parametric EQ, de-esser, compressor, reverb, limiter. Any order, on any channel, with presets.
- **App routing**: move any app's playback or recording to any Cherry channel.
- **Profiles** for different setups.
- **Hot-plug**: devices are re-linked automatically when you unplug them and plug them back in.
- **Live mic bar**: waveform or spectrum of your real mic signal, raw or after processing.
- **Readable at any size**: General → Appearance → Interface size scales the whole window to 100, 125 (default), 150 or 175 %.
- **Light on resources**: the interface redraws only what changes and uses about 3 % CPU when idle.
- **Desktop integration**: a normal resizable window that remembers its size, native on Wayland and X11, with an app-menu entry.
- **Headless engine** with a systemd user service.

## Sound quality and performance

Every number here comes from the automated tests in this repository (`tests/run_all.sh`), using the same DSP code the app runs.

### Voice presets

Measured with `tests/quality/preset_eval.py`: synthesized speech with fan hum, keyboard clatter and hiss mixed in, run through each preset exactly as the app applies it.

| Preset | Background level, normal room (10 dB SNR) | Background level, loud room (0 dB SNR) | Metallic artifacts¹ | Colouring of clean speech² |
|---|---|---|---|---|
| (input) | −11.0 dB | −3.5 dB | 8.7 | — |
| Natural | −30.2 dB | −20.2 dB | 10.3 | 1.5 dB |
| Broadcast | −28.2 dB | −18.8 dB | 14.3 | 3.4 dB (intentional EQ) |
| Noisy room | −30.7 dB | −21.7 dB | 48.6 | 1.9 dB |

¹ Musical-noise score: spectral kurtosis in the pauses on a fan-and-hiss recording. Steady noise is about 9; chirpy "birdie" artifacts raise it.
² Log-spectral distance between clean speech and the same speech after the preset.

In 1.0 the Noisy room preset was retuned with these measurements. It used 45 dB of noise reduction plus a voice-activity duck, which scored 82 for musical noise; it now uses 30 dB and the noise gate. Above about 30 dB of reduction RNNoise's own artifacts stop being masked: alone, it scores 19 at 30 dB, 131 at 36 dB and 315 at 45 dB, while the background gets only 1.8 dB quieter. See [docs/PERFORMANCE.md](docs/PERFORMANCE.md).

### Latency

Measured end to end through the PipeWire graph with `bunnymix-latency` at a quantum of 256 samples:

| Path | Delay |
|---|---|
| Desktop audio → Cherry → headphones (A1) | 5.33 ms, the same as without Cherry (that's PipeWire's own quantum): **Cherry adds 0 ms** |
| Desktop audio → virtual mic B3 | 1.50 ms (limiter look-ahead) |
| Microphone → full voice chain → virtual mic | 32.96 ms, of which 30 ms is the AI noise suppression (RNNoise's 10 ms frame plus 20 ms model delay) |

No audio path has zero latency. Turning AI noise suppression off on a channel removes its 30 ms, and a smaller PipeWire quantum lowers the device part. The window's header shows the live figure.

### CPU and memory

`tests/perf/measure.sh`, on a test machine without a GPU:

| | Idle | Audio playing | Window hidden | Memory |
|---|---|---|---|---|
| Window, Welcome page (100 %) | 2.7 % | 6.6 % | 3.3 % | 75 MB |
| Window, Audio Mixer page (100 %) | 2.7 % | 12.3 % | 3.3 % | 82 MB |
| Window, Audio Mixer page (125 %, the default) | 2.7 % | 23.2 % | 3.7 % | 86 MB |
| Audio engine | 2.5 % | 3.7 % (3 streams + full voice chain) | — | 12.5 MB |

Cherry 1.0.3 (the AppImage on a Wayland desktop, someone talking into the mic): Audio Mixer page 14.8–15.1 % → 9.3–10.1 %, Welcome page 12.1–12.2 % → 6.4–7.0 %, quiet room about 3 %; memory 85–93 MB. Details in [docs/PERFORMANCE.md](docs/PERFORMANCE.md#cpu-while-someone-talks-103-measured).

DSP load is 0.9–1.6 % of each audio cycle, with 0 overruns. A bigger interface means more pixels to redraw while meters move; **Application → Performance → Meter updates: Light** or a smaller Interface size lowers it.

## Building from source

Requirements: CMake 3.21+, a C++20 compiler, PipeWire 0.3 development files, Qt 6.4+ (Base, Declarative, Svg), RNNoise and nlohmann-json.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
```
```bash
cmake --build build
```
```bash
./build/bunnymix
```

To build the AppImage (it also needs `qt6-wayland`):

```bash
packaging/appimage/build-appimage.sh
```

### Command-line tools

```bash
bunnymix-engine --list-devices                       # what PipeWire sees
bunnymix-offline in.wav out.wav --preset natural     # run a recording through a voice preset
bunnymix-offline in.wav out.wav --profile "Stream"   # ...or through a saved profile's mic chain
bunnymix-latency --to <mic node> --from bunnymix.vmic1   # measure real mic → virtual mic delay
```

### Tests

```bash
tests/run_all.sh build
```

This runs the unit tests, the noise-suppression and voice-preset benchmarks, and end-to-end tests against a **private** PipeWire daemon that the script starts and stops itself, so your real audio session is never touched. The end-to-end tests cover routing, WirePlumber, device hot-plug, the mic bar, and every page and slider of the window driven by real mouse and keyboard input.

Test dependencies on Arch:

```bash
sudo pacman -S --needed python-numpy python-scipy espeak-ng wireplumber xorg-server-xvfb xdotool
```

## Known limitations

- The window and the background engine can't run at the same time yet; it's one or the other.
- Bus EQ exists in the engine but has no controls in the window yet. The number of channels and outputs can be changed only in the config file for now.
- On Wayland the compositor decides where the window opens; Cherry remembers its size and maximised state. On X11 it also remembers the position.
- The AppImage bundles Qt 6.4 and needs glibc 2.39 or newer (Ubuntu 24.04, Fedora 40, current Arch and CachyOS). The Arch package uses your system's Qt.

What's next is in the [roadmap](docs/ROADMAP.md): one engine with the window as a client, latency compensation between channels, a layout editor, DeepFilterNet as a second denoiser, and VST3 hosting.

## Documentation

- [Architecture](docs/ARCHITECTURE.md): how the engine, DSP and interface fit together
- [Performance](docs/PERFORMANCE.md): methods and full measurements
- [Roadmap](docs/ROADMAP.md)
- [Changelog](CHANGELOG.md)

## Contributing

Bug reports and pull requests are welcome. When you report a sound problem, please include your distro, PipeWire version (`pipewire --version`) and, if you can, a short recording run through `bunnymix-offline`. Before opening a pull request, run `tests/run_all.sh build`.

## License

Cherry is free software under the [GNU General Public License v3.0 or later](LICENSE).

- [RNNoise](https://gitlab.xiph.org/xiph/rnnoise) by Xiph.Org and Jean-Marc Valin: BSD-3-Clause.
- [Rubik](https://github.com/googlefonts/rubik) typeface by Hubert and Fischer: SIL Open Font License 1.1 (`assets/fonts/Rubik-OFL.txt`).
- The app icon and artwork are original, made for Cherry (`tools/art/draw_art.py`).
