# Performance and latency: how it was measured, what was measured

Everything below was measured with the tools in this repository, not
estimated. Rerun them on your own machine. The numbers come from a test
container, and a real CachyOS desktop with a GPU will differ (see
"Limits of these numbers").

## Tools

| Tool | What it does |
|---|---|
| `tests/perf/measure.sh BUILD [OUT.jsonl]` | Starts a private PipeWire + WirePlumber and fake devices (a headset and a mic), then runs the engine and the GUI. It samples CPU and memory from `/proc` (`tests/perf/procstat.py`) in three states: **idle** (nothing playing), **active** (speech into the mic, music into two virtual inputs) and **hidden-active** (same audio, window unmapped). Never touches your real audio session. |
| `bunnymix-latency` | Measures real end-to-end delay through the PipeWire graph. It plays a voice-like test signal into one node, records another, and cross-correlates the two. Both sides are timestamped with the graph clock, so the result is exact to the sample. It also checks itself: 6 one-second windows must agree, and the recording must have no gaps. |

```bash
bunnymix-latency --direct                                   # player linked straight to recorder: must be 0
bunnymix-latency --to bunnymix.vin1 --from bunnymix.vmic3    # desktop input -> virtual mic B3
bunnymix-latency --to <your mic node> --from bunnymix.vmic1  # mic -> virtual mic B1, full voice chain
```

## Test machine

Ubuntu 24.04 container, PipeWire 1.0.5, WirePlumber 0.4.17, Qt 6.4, 48 kHz,
quantum 256. There is no GPU (`/dev/dri` absent), so OpenGL runs in software
on the CPU (Mesa llvmpipe), and the display is Xvfb. Each state is sampled for 20 s.
CPU is in % of one core.

## Latency (measured)

| Path | Delay | Comes from |
|---|---|---|
| Player linked directly to recorder (tool self-check) | 0 samples | — |
| Into a sink, out of its monitor, **no Cherry** (control) | 256 samples = 5.33 ms | one PipeWire quantum at the sink boundary |
| Desktop input → engine → A1 → headset monitor | 256 samples = 5.33 ms | the same quantum: **Cherry adds 0 samples** |
| Desktop input → engine → virtual mic B3 | 72 samples = 1.50 ms | bus limiter look-ahead |
| Mic → full default voice chain → virtual mic B1 | 1582 samples = 32.96 ms | AI Denoise 1440 samples (10 ms RNNoise framing + 20 ms model delay), plus gate/limiter look-ahead |

All results: 6/6 windows agree, 0 gaps. The upgraded build and the build
before it measured exactly the same, and the UI work did not touch the audio
path. The RNNoise model delay was also checked offline: a lag of 960 samples
gives a correlation of 0.992 with the input.

Cherry does not add buffering of its own. The only delay is the algorithmic
look-ahead the processors need. A device boundary costs one quantum, as it
does for any PipeWire app, so a lower quantum (`pw-metadata -n settings 0 clock.force-quantum 128`)
lowers it. Zero latency is not possible. To lower the mic path, turn off AI Denoise
on that strip (−30 ms).

The engine's real-time callback was reviewed: it makes no allocations and
takes no locks. Parameters reach it through a triple
buffer, and meters leave it through atomics.

## CPU and memory (measured)

### GUI

| Build | State | CPU | RSS | Private memory |
|---|---|---|---|---|
| before the upgrade | idle | **247 %** | 275 MB | 218 MB |
| before the upgrade | active | 240 % | 297 MB | 240 MB |
| before the upgrade | hidden, audio playing | 5.1 % | 297 MB | 240 MB |
| upgrade, OpenGL renderer (`--renderer gpu`) | idle | 14.2 % | 278 MB | 221 MB |
| upgrade, OpenGL renderer | active | 256 % | 293 MB | 236 MB |
| upgrade, OpenGL renderer | hidden, audio playing | 2.6 % | 293 MB | 236 MB |
| **upgrade, automatic (software renderer, no GPU)** | **idle** | **1.9 %** | **102 MB** | **85 MB** |
| **upgrade, automatic** | **active** | **32.4 %** | **103 MB** | **87 MB** |
| **upgrade, automatic** | **hidden, audio playing** | **2.6 %** | **103 MB** | **87 MB** |

GUI stderr: 68 lines of QML warnings before the upgrade, 1 line after it
(the `bunnymix: renderer software` notice).

#### Sidebar layout with the live microphone bar

Measured in one session, with the previous (pink) layout re-measured right
after it for comparison. The same script and states were used. "Active" is
speech playing into the mic, so the mic bar is live and redraws 30 times a
second, plus music on two channels.

| Build | Page | Idle | Active | Hidden, audio playing | RSS | Private |
|---|---|---|---|---|---|---|
| previous layout | mixer view (its only view) | 2.0 % | 29.0 % | 2.6 % | 101–103 MB | 85–86 MB |
| sidebar layout | Home (start page) | 1.8 % | 10.0 % | 2.6 % | 84–86 MB | 67–69 MB |
| sidebar layout | Audio Mixer (most meters) | 2.7 % | 12.2 % | 3.2 % | 89–90 MB | 73–74 MB |
| sidebar layout | Microphone | 2.3 % | 9.1 % | 2.6 % | 86–88 MB | 70–71 MB |

The new layout costs less even with the mic bar drawing. Only one page exists
at a time, and horizontal card meters repaint smaller areas than the old
vertical strips. The bar's own cost:

- **Audio thread:** one copy of the watched strip into a lock-free ring, about
  256 atomic stores per quantum. The engine figures below include it.
- **GUI, silent mic:** none. It stops repainting once the history has scrolled
  empty. The e2e test checks that the repaint counter stops.
- **GUI, while you talk:** one 1024-point FFT and one repaint of the bar's
  area per 30 Hz tick.

#### Smooth sliders, soft pink background, colored-pencil artwork

The previous commit was re-measured in the same session for comparison, using
the same script and states.

| Build | Page | Idle | Active | Hidden, audio playing | RSS | Private |
|---|---|---|---|---|---|---|
| previous | Home | 1.95 % | 10.2 % | 3.1 % | 84–86 MB | 67–69 MB |
| this | Home | 1.90 % | 10.7 % | 2.6 % | 87–88 MB | 70–72 MB |
| previous | Audio Mixer | 2.45 % | 14.3 % | 3.2 % | 89–90 MB | 73–74 MB |
| this | Audio Mixer | 2.45 % | 12.7 % | 3.1 % | 92–94 MB | 75–77 MB |

CPU is unchanged within run-to-run variation. Memory is about 3 MB higher:
the pencil drawings are larger SVG files (about 540 KB of text in all, zlib
compressed in the binary), and the visible ones are rendered into images.
They render once, off the UI thread, in 3–30 ms each (Qt SVG at display
size), and decorations are static, so nothing is redrawn while idle.

**Slider responsiveness** (`tests/e2e/run_e2e_sliders.py`: real mouse and
keyboard input under Xvfb, audio recorded from Cherry Stream Mic):

| What | Measured |
|---|---|
| Handling one edit in the app (publish to the engine, update every bound control) | median 0.6–0.75 ms, 95th percentile 1.4–1.6 ms, max 2.6 ms |
| Mouse moves during a drag that reached the engine | 30 of 30 |
| Thumb position at the end of a drag | exactly under the pointer (0 px) |
| Click on the track → level change in the recorded audio | 8–15 ms, including the recording client's own buffering (256-sample quantum) |
| Audio level vs the gain the slider shows | within 0.07 dB (volume), within 0.1 dB per channel (balance) |

Audio latency (`bunnymix-latency`) is unchanged: 0 ms added on the desktop →
headphones path, 1.50 ms to B3, 32.96 ms through the full voice chain.

#### All-pink theme, clean bar sliders, ink-and-watercolour Mochi

The previous commit (smooth sliders, pencil art) was built in a scratch
worktree and measured **alternately** with this one in the same session.
CPU on this shared container drifts by about ±2 points between identical
runs, so every number below is a range over several runs.

| Build | Page | Idle | Active | Hidden, audio playing | RSS |
|---|---|---|---|---|---|
| previous | Home | 2.4–2.95 % | 12.7–13.35 % | 3.05–3.85 % | 86.7–88.2 MB |
| this | Home | 2.75–2.85 % | 13.45–13.65 % | 3.7 % | 87.0–88.4 MB |
| previous | Audio Mixer | 2.45–3.0 % | 12.5–18.7 % (median 14.6) | 3.05–3.7 % | 91.9–93.6 MB |
| this | Audio Mixer | 2.6–2.65 % | 13.65–18.5 % (median 15.2) | 3.45–4.35 % | 91.6–93.3 MB |

That is the same within run-to-run variation. Memory is unchanged.

One regression was found and fixed on the way. The first version of the new
smooth waveform drew the mirrored ribbon as one anti-aliased curved path with
a gradient. Software rasterising that costs about 0.93 ms a frame for a
760 × 56 bar, against 0.2 ms for the old dotted bars (micro-benchmark,
`QImage` + `QPainter`, the same thing `QQuickPaintedItem` does). It pushed Home
to 21.75 % while audio played. The ribbon is now filled as one-pixel columns,
interpolated between history points. It looks the same and costs about
0.4 ms, which brought Home back to 13.5 %.

The new artwork is cheaper to render than the pencil drawings, because it is
filled shapes instead of thousands of dashed strokes:

| File | Pencil (before) | Ink and watercolour (now) |
|---|---|---|
| `art/bunny-hero.svg` at 640 px | 82–88 ms, 142 KB | 34–46 ms, 197 KB |
| `mascot/body.svg` at 260 px | 19–26 ms, 64 KB | 7 ms, 59 KB |

Files are compressed in the binary and rendered once, off the UI thread.

Sliders (`tests/e2e/run_e2e_sliders.py`, all 21 checks pass): handling one
edit took a median of 0.69–0.87 ms with this build and 0.86–0.98 ms with the
previous one, measured alternately. Every drag move reached the engine (30
of 30). The fill's edge ended exactly under the pointer. A click changed the
recorded level within 8–16 ms, and the level matched the shown gain within
0.03 dB.

Engine and audio latency are unchanged. The engine used 1.8–2.0 % idle and
3.55 % active with 12–13 MB, against 1.85–2.0 % and 3.95–4.1 % for the
previous build. Latency was identical for both builds in all four runs:
0 ms direct, 5.33 ms through Cherry to the headphones (the device quantum),
1.50 ms to B3, and 32.96 ms through the full voice chain.

What changed:

1. **Idle: 247 % → 14 % with the same renderer.** The UI no longer redraws when
   nothing changes. There are no infinite animations: Mochi blinks every 5–10 s
   and the status chip no longer pulses. Meters stop being pushed after 6 s
   without change. Status is checked once per second and sent only when it
   changes. Nothing is sent while the window is hidden or minimised.
2. **Without a GPU: 102 MB instead of 278 MB, and 32 % instead of 256 % while
   audio plays.** OpenGL on the CPU repaints the whole 1640×940 window for
   every meter change. Qt's software renderer repaints only the meters that
   moved. Cherry now picks it automatically when there is no GPU render
   node; `--renderer gpu|software` or `BM_RENDERER` overrides that.
3. **Artwork is vector (SVG)** and compiled into the binary: 4 illustrations,
   15 KB in total. Nothing is downloaded. Art for screens that are not open
   is not loaded (`Loader`s, `cache: false`).

#### Cherry: one window, opening on Welcome

Cherry merged the main window and the settings window into one window that
opens on General → Welcome, moved every type size up by one pixel and made the
volume bars wider (16 px instead of 14). Measured with
`BM_GUI_ARGS="--page PAGE" tests/perf/measure.sh build`, 20 s per state:

| Page | Idle | Active | Hidden, audio playing | RSS |
|---|---|---|---|---|
| General → Welcome (the start page) | 2.7 % | 6.55 % | 3.3 % | 74.9–75.8 MB |
| General → Overview (the old Home) | 2.8 % | 9.5 % | 3.95 % | 76.9–79.2 MB |
| Mixer → Audio Mixer (busiest) | 3.25 % | 13.05 % | 4.2 % | 82.6–83.3 MB |

Idle and active CPU are in the same range as before for the same pages (the
Overview's 9.5 % against Home's 13.5 % is within this container's drift, and
it no longer has the old sidebar's live elements). Memory is 8–10 MB lower:
there is one QML scene instead of two. Welcome is the cheapest page because it
has no live microphone bar. Engine CPU (2.45 % idle, 3.65 % active, 12.5–13.3
MB) and every latency figure are unchanged: 0 ms direct, 5.33 ms through
Cherry to the headphones, 1.50 ms to B3 and 32.96 ms through the full voice
chain.

The packaged AppImage was measured the same way as the plain build, through
the navigation test: a click is on screen in 11–55 ms and pages are built in
3–40 ms, the same as the plain build.

### Engine

| Build | State | CPU | RSS |
|---|---|---|---|
| before the upgrade | idle | 2.2 % | 12.2 MB |
| before the upgrade | active | 4.0 % | — |
| upgrade | idle | 1.6 % | 12.1 MB |
| upgrade | active (3 streams + full voice chain) | 2.6 % | 12.9 MB |
| sidebar layout (with the mic bar's tap in the mixer) | idle | 1.8 % | 12.1 MB |
| sidebar layout | active | 2.9 % | 13.0 MB |
| sliders + pencil art (engine unchanged) | idle | 1.8 % | 12.1 MB |
| sliders + pencil art | active | 2.6 % | 12.9 MB |
| all-pink theme + watercolour art (engine unchanged) | idle | 1.8–2.0 % | 12.2–12.3 MB |
| all-pink theme + watercolour art | active | 3.55 % | 13.0–13.1 MB |

The engine's audio code was not changed in this upgrade, so the difference
between these runs is run-to-run variation. In the unplug/replug test
(`tests/e2e/run_e2e_reconnect.py`), 20 fast headset unplug/replug cycles left
engine memory at 10.8 → 10.8 MB with 0 overruns.

## Voice presets (measured, 1.0)

`tests/quality/preset_eval.py` runs each preset through `bunnymix-offline
--preset NAME --compensate`, which uses the preset definitions the app uses
(`src/dsp/voice_presets.h`). The input is espeak-ng speech with fan hum,
keyboard clatter and hiss at 10 dB and 0 dB SNR, plus a separate take with
steady fan and hiss only, used for the musical-noise score.

- **Noise floor**: pause level minus talk level. This is what a listener
  hears, and make-up gain or AGC don't change it.
- **SI-SDR**: fidelity to the clean speech.
- **LSD**: log-spectral distance from the clean speech while talking, after
  level matching (100 Hz to 8 kHz).
- **Musical noise**: spectral kurtosis in pauses at least 200 ms from speech.
  Steady noise is about 9; chirpy artifacts raise it.
- **Clean LSD**: the LSD when the input has no noise at all.

### Denoise amount alone (steady fan and hiss, 10 dB SNR)

| Reduction | Musical noise | Noise floor |
|---|---|---|
| (input) | 8.7 | −11.0 dB |
| 12 dB | 8.7 | −21.5 dB |
| 18 dB | 8.7 | −26.9 dB |
| 24 dB | 9.2 | −31.5 dB |
| 30 dB | 19.2 | −34.3 dB |
| 36 dB | 130.8 | −35.6 dB |
| 45 dB | 314.6 | −36.1 dB |

The blend-back of the original masks RNNoise's own artifacts up to about
30 dB. Beyond that the pauses turn chirpy ("metallic") for less than 2 dB of
extra quiet.

### Noisy room variants (10 dB SNR room noise)

All variants use high-pass 100 Hz, compressor −22 dB +4 dB and the limiter;
only the noise stage changes.

| Variant | Noise floor | SI-SDR | Musical noise |
|---|---|---|---|
| 45 dB + voice duck + gate (0.1 preset) | −32.2 dB | 4.3 dB | 82.2 |
| 30 dB + voice duck + gate | −31.7 dB | 4.3 dB | 80.1 |
| 30 dB + voice duck | −31.6 dB | 4.3 dB | 130.5 |
| 30 dB + voice duck + expander | −32.3 dB | 4.3 dB | 105.2 |
| 30 dB + expander | −31.6 dB | 4.3 dB | 171.3 |
| 45 dB + voice duck + expander | −32.8 dB | 4.3 dB | 133.0 |
| 27 dB + gate | −29.9 dB | 4.3 dB | 48.7 |
| 24 dB + voice duck + gate | −30.8 dB | 4.4 dB | 77.6 |
| **30 dB + gate (1.0 preset)** | **−30.7 dB** | **4.3 dB** | **48.6** |

The voice-activity duck opens on false triggers in pauses and lets short
bursts through, so it adds chirps instead of removing them. The noise gate
(range −80 dB, hold 150 ms) silences the pauses without that effect.

### All presets after the change

| Preset | Floor 10 dB | Floor 0 dB | SI-SDR 10 dB | LSD 10 dB | Musical | Clean LSD | Peak |
|---|---|---|---|---|---|---|---|
| (input) | −11.0 dB | −3.5 dB | 7.5 dB | 6.3 dB | 8.7 | — | — |
| Natural | −30.2 dB | −20.2 dB | 6.1 dB | 5.4 dB | 10.3 | 1.5 dB | −9.1 dBFS |
| Broadcast | −28.2 dB | −18.8 dB | 4.2 dB | 6.0 dB | 14.3 | 3.4 dB | −6.7 dBFS |
| Noisy room | −30.7 dB | −21.7 dB | 4.3 dB | 5.5 dB | 48.6 | 1.9 dB | −9.5 dBFS |

SI-SDR is lower for the full presets than for the denoiser alone because
compression and EQ change the waveform on purpose. Broadcast's clean LSD is
its intended EQ. The test fails if any preset's floor is less than 12 dB
below bypass, a peak passes −0.9 dBFS, the musical-noise score passes 60, or
clean speech is coloured by more than 4 dB LSD.

Nothing in the chain's latency changed: the presets use the same modules, and
the live mic chain stays at 32.96 ms (30 ms of it RNNoise).

## Interface size 125 % (1.0.1, measured)

1.0.1 draws the whole window at 125 % by default (General → Appearance →
Interface size). Same build, Audio Mixer page (the busiest), 15 s per state,
`tests/perf/measure.sh` with `BM_GUI_ARGS="--page mixer"`:

| Interface size | Idle | Audio playing | Window hidden | Memory (RSS) |
|---|---|---|---|---|
| 100 % (`QT_SCALE_FACTOR=1`) | 2.7 % | 12.3 % | 3.3 % | 82 MB |
| 125 % (default) | 2.7 % | 23.2 % | 3.7 % | 86 MB |

Idle and hidden cost almost nothing more. With meters and the live bar
moving, the software renderer has 56 % more pixels to repaint, so the
"audio playing" figure roughly doubles on this machine (no GPU, Xvfb).
"Meter updates: Light" in Application → Performance halves the redraw rate,
and 100 % brings it back to the 1.0.0 cost. The engine and the latency do not
change (engine 1.9–2.3 % idle, mic chain 32.96 ms in both runs).

## Memory with the software renderer (1.0.2, measured)

With the software renderer Cherry never draws with OpenGL, yet Qt's Wayland
plugin still opened EGL at startup, which loads the GPU driver: on this
machine Mesa's `libgallium` and the 40 MB `libLLVM`, on a desktop with a GPU
its own driver. Since 1.0.2 Cherry sets `QT_WAYLAND_CLIENT_BUFFER_INTEGRATION=none`
and `QT_XCB_GL_INTEGRATION=none` before Qt starts whenever it picks the
software renderer. Same build, a 1600x1025 window (125 %) on a headless
Wayland desktop (sway) with PipeWire running, 8–12 s after start:

| Case | GPU driver loaded | Memory (RSS) | PSS |
|---|---|---|---|
| 1.0.1 (software renderer) | yes | 139–140 MB | 127–130 MB |
| **1.0.2 (software renderer)** | **no** | **92–98 MB** | **80–84 MB** |
| 1.0.2, GPU renderer (llvmpipe here) | yes | 264 MB | 241 MB |

The AppImage (which brings its own Qt), same desktop and window, runs
alternated:

| AppImage | Memory (RSS) | PSS |
|---|---|---|
| 1.0.1 | 146–147 MB | 133–137 MB |
| **1.0.2** | **94–102 MB** | **81–89 MB** |

About 23–29 MB of what is left is the window's own pixel buffers shared with
the compositor (`wayland-shm`), which grow with the window size. On X11 Qt
does not open GLX early, so nothing changes there (76 MB either way).
Values set by the user win, and "Restart Cherry" after switching to GPU drops
the variables again (`BM_NO_GL` marks the ones Cherry set).

Pages you leave used to stay in memory: QML keeps every compiled page, and
glibc keeps freed heap. Visiting all 19 pages twice (real clicks, X11, 125 %)
took Cherry from 76 MB to 98 MB, and it stayed there. Since 1.0.2, 2 s after
the last page switch Cherry runs `collectGarbage()`, `trimComponentCache()`
and `malloc_trim(0)`, and it limits malloc to two arenas:

| | Start | After 2 × 19 pages | 20 s later |
|---|---|---|---|
| before | 76–77 MB | 98 MB | 98 MB |
| 1.0.2 | 75 MB | 97–98 MB | **85 MB** |

Opening a page again rebuilds it from the compiled cache: the slowest page
switch went from 37 ms to 39 ms (the navigation test allows 250 ms). On
Wayland Cherry now starts at about 90 MB RSS (75–79 MB PSS), of which
23 MB is the window's picture shared with the compositor.

## CPU while someone talks (1.0.3, measured)

Cherry redraws only while something on screen moves, so its CPU depends on
whether the microphone hears anything. Measured on the test machine (a
2.3 GHz cloud CPU, much slower per core than a desktop), the app on a
headless Wayland desktop (weston with its GL renderer, which hands buffers
back the way GPU compositors do), PipeWire running, a voice recording playing
into the microphone, 10 s per run, % of one core:

| Page shown | 1.0.2 | 1.0.3 |
|---|---|---|
| Audio Mixer, someone talking | 15.8 % | 11.5–12.0 % |
| Welcome, someone talking | 13.4 % | 7.6 % |
| Audio Mixer, room quiet | 3.2 % | 3.1 % |
| Window hidden or minimised | audio only | audio only |

The AppImages, same desktop, alternated, two rounds each:

| AppImage | Mixer, talking | Welcome, talking | Quiet | Memory (RSS) |
|---|---|---|---|---|
| 1.0.2 | 14.8–15.1 % | 12.1–12.2 % | 3.1 % | 82–90 MB |
| **1.0.3** | **9.3–10.1 %** | **6.4–7.0 %** | **2.8–3.1 %** | **85–93 MB** |

Memory depends on the compositor: Qt 6.4 adds a window buffer (about 6.5 MB
at 1600x1025) whenever the compositor still holds all the others, up to five,
and keeps them. On sway's software renderer, which holds buffers, both 1.0.2
and 1.0.3 started at 92–109 MB depending on the run (3 to 5 buffers, 23–37 MB
of `wayland-shm`); everything else was the same size in both.

Of that, the audio thread (RNNoise, the voice chain and PipeWire's 187
wake-ups a second at the 256-sample buffer) is 2.5 % when quiet and about 4 %
while talking; the rest is drawing. What changed, none of it visible or
audible:

- **Live microphone bar.** It drew its wave as ~700 one-pixel rectangles
  through QPainter's antialiased path filler (16 % of the UI thread). It now
  computes each device-pixel column and writes the pixels, with exact
  coverage at the top and bottom edge, into one reused image: the same
  outline and colours (compared pixel by pixel: at 100 % and 200 % at most
  2/255 apart; at 125 % and 150 % the old drawing had faint vertical stripes
  where neighbouring columns overlapped, the new one is solid).
- **RNNoise with run-time CPU dispatch.** The AppImage's RNNoise was built
  without `--enable-x86-rtcd`, so it always ran its plain C code. With it,
  the same model runs its AVX2 code: 1.2 % → 0.78 % of a core per voice
  channel. The output differs from the C build by −89 dBFS RMS (61 dB under
  the voice); every number of the voice-preset benchmark is unchanged.
- **Dual-mono microphones.** When a stereo microphone's two channels are bit
  for bit the same, one RNNoise network runs and its result is copied; when
  they start to differ the second network takes over the first one's state.
  `test_dsp` checks the output against two separate networks, sample for
  sample. (A mono microphone already ran one network.)
- **Meter glide is a choice.** Gliding the level bars at the screen's frame
  rate doubles the frames drawn (about +5 % here on the mixer page), so it is
  the new **Fluid** setting and Smooth (30/s, as in 1.0.2) stays the default.

Where the rest goes, on the mixer page while talking: QML bindings updating
the meters and their dB readouts, the software renderer walking about 1,000
items per frame, and painting. On Wayland, Qt 6.4 (the AppImage's Qt) also
copies the whole window into a new buffer whenever the compositor still holds
the previous one: 18–37 % of the UI thread on weston and sway in this
container, little on compositors that release buffers right after upload.
With the mouse over the window, Qt re-checks hover on every frame; that walk
is cheaper on Wayland than on X11, where each check asks the X server.

## Limits of these numbers

- **No real GPU was available.** On a desktop with a GPU, Cherry uses the
  hardware renderer, whose cost is in the GPU, not in these CPU figures. The
  idle fix (item 1) applies to both renderers.
- The container has no real-time scheduling and no sound card. Glitch-freedom
  was checked through DSP overruns (0 in every run) and gap-free latency
  recordings, not by listening on hardware.
- To check on CachyOS: `tests/perf/measure.sh build` (needs `xdotool`, plus
  `Xvfb` if run without a desktop), and `bunnymix-latency` with your own mic
  and headset.
