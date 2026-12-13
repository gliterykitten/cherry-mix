# Cherry — Audit and Development Roadmap

> The app was called BunnyMix until the Cherry rework. Older entries below keep the old name. Cherry 1.0.0 is the first stable release.

Target platform: **CachyOS / Arch Linux** with PipeWire and WirePlumber.
Development and automated testing happen in a cloud container (Ubuntu 24.04,
PipeWire 1.0.5, WirePlumber 0.4.17, Qt 6.4, no sound card). Anything that
needs real hardware, newer PipeWire/WirePlumber/Qt, OBS or Discord is listed
under **"Verify on CachyOS"** for each milestone, and is not claimed as tested
until someone has done that.

Status legend: ✅ done and tested · 🟡 partial · 📋 planned · 🔍 needs testing on real hardware

---

## 1. Audit (December 2026, v0.1.0 source)

### What exists and works

Verified by building from source and running the full test suite in the
container (unit tests, speech noise-suppression benchmark, end-to-end test
against a private PipeWire daemon):

| Area | State | Evidence |
|---|---|---|
| Build | ✅ | Clean build, no warnings (GCC, C++20, CMake + Ninja) |
| DSP modules (high-pass, RNNoise denoise, gate, expander, AGC, 5-band EQ, de-esser, compressor, reverb, limiter) | ✅ | 33 unit tests with numeric checks against the design |
| Mixer core (routing, faders, mute/solo, mono, ramps, bus limiter, chunking) | ✅ | Unit tests; long-quantum == short-block output |
| Noise suppression quality | ✅ | Benchmark: −23 dB noise in pauses, SI-SDR 6.6 → 12.4 dB, voice level −0.3 dB at the default setting |
| PipeWire engine: virtual inputs/mics, self-managed links, `@default`, no feedback loops | ✅ | End-to-end test (no session manager) |
| Live mic chain, level accuracy, bus isolation | ✅ | End-to-end: −12.04 dBFS in → −12.04 out; desktop on mic bus = digital silence |
| Coexistence with **WirePlumber** | ✅ after fix B8 | `tests/e2e/run_e2e_wp.py` (WirePlumber 0.4.17). Before the fix, apps started while BunnyMix ran got no audio (B8) |
| Moving apps to BunnyMix devices | ✅ WirePlumber 0.4 · 🔍 0.5 | E2E: an app auto-linked to the headset is moved with the exact metadata keys `moveStream()` writes, WirePlumber re-links it, and its audio comes out of A1 at the exact input level. The UI button itself is not driven by the test |
| Qt Quick GUI | ✅ | Renders against a live engine (offscreen screenshot); renamed to BunnyMix |
| Persistence and profiles | ✅ | JSON round-trip and forgiving-load tests |
| Arch packaging | 🟡 | PKGBUILD builds from a local tarball; no release source URL or checksums yet |

### Bugs found

| # | Severity | Problem | Status |
|---|---|---|---|
| B8 | **Critical** | Found while testing with WirePlumber: BunnyMix configured its virtual devices' ports itself, so WirePlumber's own setup of those devices never completed, and WirePlumber 0.4 then refused to link *any* new stream. On a desktop, every app started while BunnyMix was running would have had no sound. The old end-to-end test ran without a session manager, so it never showed up. | ✅ Fixed in Milestone 1: ports are left to the session manager when one runs. The WirePlumber e2e test fails 8 checks on the old engine and passes on the new one |
| B1 | **High** | When the system default output is a BunnyMix device (README "first run" step 5 tells users to do this), bus A1 set to "System default" falls back to *whichever sink PipeWire listed first*. Reproduced with WirePlumber: default was the headphones, after `wpctl set-default` on BunnyMix Desktop, A1 moved to the HDMI output. The same logic applies to hardware inputs when the default source is a BunnyMix virtual mic. | ✅ Fixed in Milestone 1 |
| B2 | Medium | The UI labels "System default" with the session manager's default ("Default · BunnyMix Desktop") even when BunnyMix is actually playing somewhere else. | ✅ Fixed in Milestone 1 |
| B3 | Medium | The end-to-end test fails intermittently: a recorder (`pw-cat`) occasionally drops one cycle under CPU load, and the "B1 and B2 are identical" check then reports a 0.42 difference. The engine output is fine (3/3 reruns bit-identical; the drop is on the recording side). The test should detect and report recorder dropouts instead of failing on them. | ✅ Fixed in Milestone 1 |
| B4 | Low | Renaming to BunnyMix moved the config directory from `~/.config/dummymix` to `~/.config/bunnymix`; settings saved by the old build would be ignored. | ✅ Fixed in Milestone 1 |
| B5 | Low | `saveSessionFile` renames without `fsync`: after a power cut, btrfs (CachyOS default) or ext4 can leave an empty `state.json`. | ✅ Fixed in Milestone 1 |
| B6 | Low | Test dependencies are undocumented: the benchmark needs `espeak-ng`, the e2e test needs `python-scipy`/`python-numpy`. | ✅ Fixed in Milestone 1 |
| B7 | Low | "Move app" in Audio Routing reports success as soon as the metadata is written, not when the app has actually moved. | Milestone 3 |
| B9 | Medium | Loading a profile or resetting to defaults replaced the whole session, so it also wiped settings that belong to this computer rather than to the mix: the remembered real default output/input, whether Mochi is shown, and the welcome screen state. After a reset, B1's fallback had nothing to fall back to. | ✅ Fixed in the visual and performance upgrade; `test_controller` covers it |
| B10 | Medium | "Reset to defaults" and loading a profile with a different layout restarted the engine even when another BunnyMix instance owned the devices, starting a second engine that fought over the same node names. | ✅ Fixed in the visual and performance upgrade |
| B11 | Low | Test helper: sourcing `tests/e2e/pwenv.sh` twice started a second WirePlumber in the same private PipeWire, which made `pw-cli` hang. | ✅ Fixed in the visual and performance upgrade |
| B12 | **High** (performance) | The UI redrew the whole window 60 times a second even when nothing on screen changed (infinite mascot and status animations, meters pushed every frame). On a machine without a GPU this cost about 2.4 CPU cores while idle. | ✅ Fixed in the visual and performance upgrade, see below |
| B13 | Low | Test: the "B1 and B2 identical" check failed when the engine itself missed a cycle in the container (no real-time scheduling): the recorders then get a short stretch of different samples, sometimes with a shift, which the dropout re-alignment did not handle. | ✅ Fixed in the visual and performance upgrade: such a glitch is accepted only if the engine reported at least as many overruns; any other difference still fails |

### Technical debt and architectural risks

| # | Area | Problem | Plan |
|---|---|---|---|
| D1 | Audio quality | Fader, mute, solo and send ramps last exactly one PipeWire cycle, so their length depends on the quantum (0.7 ms at quantum 32 → audible clicks are possible; 21 ms at 1024). | Milestone 2: fixed-time (~10 ms) smoothing |
| D2 | Audio quality | Turning AI Denoise on/off changes the chain latency by 30 ms in one step (audible jump/click). Bypassing any module is an instant switch. | Milestone 2: crossfaded bypass, constant-latency denoise slot |
| D3 | Performance | The link manager re-computes all wanted links on *every* registry event (O(objects²) during start-up, when PipeWire announces hundreds of objects). | Milestone 2: coalesce into one reconcile per loop iteration |
| D4 | Architecture | GUI and the headless service cannot run together (both own the virtual devices). The GUI should become a client of one engine process. | Milestone 3: local-socket IPC |
| D5 | Audio | No latency compensation between strips with different chain latency (a denoised mic is 30 ms behind desktop audio on the same bus). | Milestone 4 |
| D6 | Audio | RNNoise only runs at 48 kHz; at any other graph rate denoise is unavailable (it is reported in the UI, but not fixed). The engine requests 48 kHz, so this only hits when another node forces a different rate. | Milestone 7 (resampling around the denoiser) |
| D7 | Engine | `node.latency` 256/48000 is requested on BunnyMix nodes, which lowers the *whole graph's* quantum while BunnyMix runs (more CPU for every app). Configurable via `quantum` in `state.json`, but not in the UI. | Milestone 5 (settings panel) |
| D8 | Tests | No automated run on Arch (newer PipeWire / WirePlumber 0.5 / Qt 6.8+). | Milestone 6 (CI in an Arch container) |
| D9 | UI | Bus EQ exists in the engine and profiles but has no editor; strip/bus counts can only be changed in `state.json`. | Milestone 5 |

### Spec coverage (docs/SPEC.md)

| Spec item | State |
|---|---|
| PipeWire engine, virtual I/O, routing, per-channel volume, persistence | ✅ |
| Low latency / no glitches | ✅ engine (0 overruns, ~1–3 % DSP); 🟡 click-free switching (D1, D2) |
| AI noise suppression, gate, expander, compressor, EQ, limiter, de-esser, reverb, AGC, mic monitoring, custom chains | ✅ |
| Natural voice, no metallic artifacts | ✅ measured (blend-back design); 🔍 listening tests on real mics |
| VST3 plugins | 📋 Milestone 8 |
| Hardware/virtual channels, A/B buses, master volumes, meters, mute/solo, per-channel processing, profiles | ✅ (layout changes 🟡 via file only) |
| Custom pink UI, bunny mascot, icons, resizable, translucency | ✅ |
| OBS / Discord / games / browsers, separate mic and desktop routing, multiple virtual mics | ✅ devices and routing; 🟡 app moving; 🔍 real OBS/Discord |
| Arch packaging | 🟡 local PKGBUILD; 📋 release/AUR (Milestone 6) |

---

## 2. Milestones

Ordered by impact on a real CachyOS user. Each milestone ends with: build,
all tests green, docs updated, and an honest status report.

### Milestone 0 — Import, rename, baseline ✅ (this session)

- Imported the v0.1.0 source into the repository.
- Renamed DUMMY MIX → **BunnyMix** everywhere (programs, PipeWire node and device names, package, desktop entry, systemd unit, config directory, internal prefixes).
- Built and ran every test; audited the code; wrote this roadmap.

### Milestone 1 — Correct on a real desktop (WirePlumber) ✅ done in the container · 🔍 verify on CachyOS

Every CachyOS desktop runs WirePlumber, but the original test suite never did.

- [x] **B8** (found here) Leave port configuration of BunnyMix's virtual devices to the session manager when one runs; configure them ourselves only without one, or as a fallback after 3 s. Fixes "no sound for apps started while BunnyMix runs".
- [x] **B1** Smarter "System default": the session default if real, else the last real default (remembered and saved in `state.json`), else the real device with the highest `priority.session`. Pure function `pickDefaultDevice()`, 5 unit tests.
- [x] **B2** The UI labels "System default" with the device actually used (checked live: still "Default · headset" after the system default became BunnyMix Desktop).
- [x] End-to-end test with **WirePlumber running** (`tests/e2e/run_e2e_wp.py`, part of `tests/run_all.sh`): defaults, no extra links, app auto-linking, app move, audio through the engine, default switch, clean exit. Fails 8 checks on the pre-fix engine.
- [x] **B3** E2E test re-aligns across recorder dropouts and reports them; verified on the recording from the original flaky failure (one dropout at 10.22 s, identical elsewhere).
- [x] **B4** One-time copy of `~/.config/dummymix` to `~/.config/bunnymix` (old directory left untouched); unit-tested.
- [x] **B5** Saves `fsync` the file and the directory; unit-tested for atomic replace and error reporting.
- [x] **B6** Test dependencies documented (README, PKGBUILD `optdepends`). `pwenv.sh start --wireplumber` writes drop-ins for both WirePlumber 0.4 and 0.5.
- [x] Screenshots regenerated with the BunnyMix name, live audio, WirePlumber running.

Verify on CachyOS (WirePlumber 0.5 is not available in the container):
1. Start BunnyMix, then start Firefox or Spotify: it must play normally (B8).
2. Set the system default output to *BunnyMix Desktop* with A1 on "System default": sound must stay on your headphones (B1).
3. Move an app in Audio Routing to *BunnyMix Music*; its level must show on the Music strip.
4. Run `tests/run_all.sh build` and send the output.

Good to know: WirePlumber remembers a moved app's device per `media.role` first, then per app name. Moving one app that declares a role (many music players say "Music") moves every app with that role.

### Milestone 2 — Click-free audio and faster start-up 📋

- D1: fixed-time parameter smoothing (fader, balance, mute, solo, sends, bus gain), independent of quantum. Test: identical ramp duration at quantum 32 and 1024.
- D2: crossfaded module bypass; AI Denoise toggling without a latency jump (keep the slot's latency constant while the strip is in denoise-capable mode, or crossfade through it).
- D3: coalesced link reconciliation (one pass per loop iteration).
- Measure: start-up time with 300+ graph objects; clicks via a step-detection test.

### Milestone 3 — One engine, GUI as a client 📋

- `bunnymix-engine` owns the devices; the GUI connects over a local socket (`$XDG_RUNTIME_DIR/bunnymix.sock`, JSON messages): parameters, targets, meters, device lists, app moves, profile operations.
- GUI can be closed while audio keeps running (tray/background mode); systemd user service becomes the recommended setup.
- B7: "Move app" confirms the move by watching the stream's links.
- Tests: protocol unit tests, e2e controlling the engine through the socket.

### Milestone 4 — Latency compensation 📋

- Per-bus delay lines so every strip arriving at a bus is time-aligned (e.g. desktop audio delayed by 30 ms on the stream bus when the mic is denoised), with an on/off switch per bus.
- Tests: impulse alignment across strips with different chains.

### Milestone 5 — Layout editor, bus EQ 🟡

- Add/remove hardware inputs, virtual inputs, A and B buses from the UI (engine restart with state carried over).
- Bus EQ editor (reuses the strip EQ editor).
- ✅ Settings: buffer size (latency vs. CPU), meter rate, renderer, and the rest of the settings window (see below).
- ✅ Rename devices from the UI (Devices page, Settings → Channels and Outputs).

### Milestone 6 — Arch release, CI on Arch 📋

- GitHub Actions job in an `archlinux` container: build, unit tests, e2e with and without WirePlumber (PipeWire 1.4+/WirePlumber 0.5/Qt 6.8+).
- Tagged releases with source tarballs; PKGBUILD with real `source=`/`sha256sums`; AUR-ready `-git` package.
- `rnnoise` performance check: confirm Arch's build uses runtime CPU dispatch (AVX2) or document the CPU cost.

### Milestone 7 — Better denoiser options 📋

- Optional DeepFilterNet (or DPDFNet) backend behind the same `Denoiser` interface; benchmark against RNNoise with the existing quality test; keep RNNoise as the low-CPU default.
- Resampling around the denoiser for non-48 kHz graphs (D6).

### Milestone 8 — VST3 hosting 📋

- VST3 SDK (MIT-licensed since 3.8): plugin scan on a worker thread, load/instantiate on the control thread, process in a chain slot on the audio thread with pre-allocated buffers.
- Generic parameter UI first, native editor embedding (X11/XWayland) second.
- Crash isolation strategy (out-of-process hosting) evaluated before shipping.
- Tests: load a reference plugin (the SDK's `again` sample) and verify gain and latency reporting.

---

### Visual and performance upgrade ✅

Done on top of Milestone 1, keeping every feature:

- New light identity: pastel pink, lavender, warm white, rose and plum accents, no blue. One set of controls (buttons, pills, sliders, knobs, meters, menus) shares the palette in `qml/Theme.qml`.
- Original bunny artwork, drawn as SVG for this project and compiled into the binary (no network, no downloads): welcome hero, sleeping bunny for empty states, bunny with microphone, bunny with heart for About, a new app icon and a redrawn Mochi.
- New welcome screen (connecting / problem / first run) and an About dialog.
- The UI only redraws when something visible changes: no infinite animations, meters stop being pushed after 6 s without change, status is checked once per second and only sent when it changes, nothing at all is sent while the window is hidden or minimised.
- Qt's software renderer is picked automatically when there is no GPU (`--renderer auto|gpu|software`, or `BM_RENDERER`).
- New tools: `bunnymix-latency` measures real end-to-end delay through the PipeWire graph; `tests/perf/measure.sh` measures RAM and CPU; `tests/e2e/run_e2e_reconnect.py` unplugs and replugs devices.
- Measured results are in the README ("Performance").

Future idea: RNNoise needs 480-sample frames, which costs 10 ms of framing delay on top of its 20 ms model delay. When the graph quantum is a multiple of 480, the framing delay could be removed.

### UI layout redesign and live microphone bar ✅

- Desktop-app layout instead of a hardware-mixer imitation: a sidebar with nine pages (Home, Audio Mixer, Microphone, Noise Reduction, Equalizer, Voice Effects, Audio Routing, Devices, Settings) and roomy cards. Every earlier feature is still there.
- A live microphone bar on every page draws the **real** mic signal. The engine copies it into a lock-free ring, and the GUI shows it as a waveform or spectrum, raw or after the voice chain, with input level, mic status and device. It rests and stops drawing when you are silent.
- Tests: `test_scope` (analysis against known signals), `tests/e2e/run_e2e_micbar.py` (signals of known level played into a PipeWire microphone, read back from the running GUI), and `tests/e2e/run_e2e_nav.py` (real mouse clicks on every sidebar entry, at the default and minimum window size).
- 🔍 To verify on CachyOS: a physical USB mic, and the layout on a real GPU and with HiDPI scaling.

### Smooth sliders, soft pink background, colored-pencil artwork ✅

- Sliders: thicker rounded pink tracks, larger thumbs, a value chip and a bubble while dragging. The thumb follows the pointer and each move reaches the audio at once. Clicks, resets, wheel and keys glide. Shift is 5× finer, balance fills from the centre, and arrow keys work. Every slider still drives its real parameter.
- A very soft pastel-pink window background, same palette.
- New original colored-pencil artwork generated as plain SVG by `tools/art/draw_art.py`: Mochi sitting, asleep, singing and hugging a heart, the sidebar mascot, and small cherries, hearts and a blossom used as accents (page titles, the wordmark, near Mochi, one card corner).
- Tests: `tests/e2e/run_e2e_sliders.py` drives sliders with real mouse and keyboard input and checks the audio that comes out. The unused vertical `Fader` and `Meter` controls were removed.
- 🔍 To verify on CachyOS: how the drag feels with a real mouse at high refresh rates, and the art on HiDPI screens.

### All-pink theme, clean bar sliders, hand-drawn Mochi ✅

- One soft light-pink palette for the whole app (background, cards, buttons, sliders, borders, highlights), with no second accent hue. Text contrast is checked: 11:1 for body text, 5.3:1 for secondary text.
- Sliders are clean wide bars with no thumb and no dots. The fill's edge follows the pointer. The bar grows softly on hover and press, a white edge line and a value bubble appear while you hold it, and clicks, resets, wheel and keys glide. Every function and every precision mode is kept.
- The live mic bar draws a smooth ribbon or wide rounded spectrum bars on a hairline, with no resting dots. Meters are slimmer and softer, with the peak inside the bar.
- Mochi is redrawn as an original ink-and-watercolour character (`tools/art/brush.py`): one ear up with a pink bow, one floppy ear, a tuft, glossy eyes with lash flicks, blush and bean paw pads. She waves, sings, hugs a heart and naps, and also appears in the sidebar mascot (now with a floppy ear), the app icon and the small icon.
- Tests: the slider e2e, the full suite, and CPU/RAM/latency measured alternately against the previous build (no change beyond noise; see PERFORMANCE.md).
- 🔍 To verify on CachyOS: the pinks on a calibrated and on a cheap screen, and the art at 125–200 % scaling.

### Settings window ✅

- Settings moved out of the main window into a settings centre of their own (`SettingsWindow.qml`): a compact sidebar with the four groups (General, Audio, Mixer, Application) as expandable lists of their pages (17 in all), the selected page on the right, About pinned at the bottom, and a search across every page. The main window's sidebar got the same expandable lists for Voice and Connect.
- Typography and sizing across the whole app: Rubik in one small type scale (12 px body, 17 px page titles, nothing heavier than Bold), compact cards, rows, buttons, header and microphone bar, and volume bars drawn as a value pill and a track pill with a small gap. Every control is wired to a real setting; no decorative controls.
- New app settings, kept apart from profiles: three pink palettes (Blush, Sakura, Rose), translucency, decorations, animations (full, reduced, off), start page, launch at login, slider look and feel (thickness, value bubble, wheel step, Shift factor, double-click reset), meter rate, live bar on or off, renderer (with "Restart BunnyMix"), and notifications (per kind, plus duration). Device connected or removed messages are new.
- Audio settings now also reachable from the settings window: microphone input, the voice chain, buffer size, channel and output names, sources, mono, mute and limiters, plus the existing Devices, Noise Reduction, Equalizer, Voice Effects and Audio Routing pages.
- The bunny illustrations (Mochi, the mascot, the welcome, About and empty-state pictures) are gone. The app icon beside the BunnyMix name is the only bunny left. Decorations are cherry botanicals with pink leaves.
- Tests: `test_controller` (settings schema and validation, defaults not written, survive profile loads, resets and restarts, notification filtering, the autostart file, buffer size limits, both windows' visibility), `run_e2e_nav.py` (Settings opens the window; at two main-window sizes a real click on each of the four groups, checking that it is marked and every open group lists exactly its pages under it, then on each of its pages; folding and unfolding a group while the others stay open; the pinned About row; a group reopens on its last page; Ctrl+Page Down, Alt+Down and Ctrl+1; search, a click on a result and Escape ending it; every switch on screen within 250 ms; Escape closes the window, Ctrl+, reopens it on the last page, and real clicks on a theme tile and a notification switch change `state.json`). The restart hand-over was checked by hand: the new process waits for the old instance lock, then takes it.
- 🔍 To verify on CachyOS: the settings window under KWin and Hyprland (placement, focus, blur with translucency), "Launch at login" on a real session, and the renderer switch on a real GPU.

### Cherry 1.0.3: no dark hover flash, less CPU ✅

- Hover and selection fades started from QML's `"transparent"` (transparent black), so every colour animation passed through dark grey. They now start from the same colour at alpha 0 (`Theme.alpha(c, 0)`): no dark frames in a 60 fps screen recording of the sidebar.
- Live microphone bar: per-column pixel writes into a reused image instead of QPainter's antialiased path filler for ~700 rectangles (16 % of the UI thread before).
- RNNoise built with `--enable-x86-rtcd` for the AppImage (AVX2 at run time, a third less CPU per channel); the AppImage script warns if the bundled library lacks it. The denoiser runs one network for dual-mono stereo input, bit-exact.
- Mouse-wheel scrolling glides (`SmoothWheel.qml`); meter glide at frame rate as the opt-in "Fluid" meter setting.
- Mixer page while talking, Wayland, test machine: 15.8 % → 11.5–12 % of a core; Welcome 13.4 % → 7.6 %; quiet ≈ 3 %. To do: fewer items per page (the software renderer and hover checks walk ~1,000 items each frame on the mixer page), and the Qt 6.4 whole-window buffer copy on Wayland, fixed upstream in later Qt.

### Cherry 1.0.2: less memory with the software renderer ✅

- With the software renderer, Qt's Wayland plugin still initialised EGL at startup, loading the GPU driver (Mesa, LLVM) that is never used. Cherry now sets `QT_WAYLAND_CLIENT_BUFFER_INTEGRATION=none` and `QT_XCB_GL_INTEGRATION=none` before Qt starts when the software renderer is picked: 139 MB → 98 MB RSS on Wayland. Values the user set win, and "Restart Cherry" into GPU mode drops them again.
- Memory housekeeping 2 s after the last page switch: `collectGarbage()`, `trimComponentCache()` and `malloc_trim(0)`, plus at most two malloc arenas. After visiting all 19 pages twice: 98 MB → 85 MB.

### Cherry 1.0.1: no more white window, bigger interface, calmer labels ✅

- **Calmer labels**: the letter-spaced ALL-CAPS labels (group names, "INPUT LEVEL", knob labels like "THRESH") are now sentence case with full words ("Threshold"). The typeface stays Rubik.

- **Interface size** (General → Appearance): 100 / 125 / 150 / 175 %, default 125 %. It sets Qt's scale factor before the window opens, so text, controls and spacing grow together and nothing is clipped (many rows have fixed heights, so scaling only the fonts would cut text off). Changes apply after "Restart Cherry". A `QT_SCALE_FACTOR` set by the user still wins. The window's default and minimum size are capped to the screen's free area. Tested by `tests/e2e/run_e2e_uisize.py`.

- On a real desktop with a GPU, Cherry 1.0.0 opened as a blank white window: Qt's OpenGL renderer failed there, while `--renderer software` worked. **Automatic** now always uses the software renderer (it repaints only what changed, and every test runs with it); GPU stays as an explicit choice in Application → Performance.

### Cherry 1.0.0: stable release, measured voice presets ✅

- First stable release (1.0.0, no pre-release label).
- Voice presets moved to `src/dsp/voice_presets.h`, shared by the app and `bunnymix-offline --preset NAME`, so the benchmarks measure exactly what a click applies.
- New benchmark `tests/quality/preset_eval.py` (in `tests/run_all.sh`): noise floor, SI-SDR, log-spectral distance, a musical-noise score and clean-speech colouring for every preset at 10 dB and 0 dB SNR.
- **Noisy room retuned**: 45 dB + voice duck + gate → 30 dB + gate. The musical-noise score dropped from 82 to 49 (steady noise ≈ 9) with the same SI-SDR, for 1.5 dB less background reduction. Numbers in [PERFORMANCE.md](PERFORMANCE.md#voice-presets-measured-10).
- To do: the denoiser's voice-activity duck still opens on false triggers in pauses (it is off in every preset; users can still turn it on). A hold time and hysteresis would fix it.

### Cherry: one window, new name, AppImage ✅

- Renamed to **Cherry** everywhere a person looks: window title, launcher entry, icon, About, virtual device descriptions ("Cherry Stream Mic"), messages, README. Binaries, the config folder, PipeWire node names, the package name and the service keep their old internal names, so nothing breaks on update; a `cherry` link starts it from a terminal.
- **One window.** The settings window is gone; the main window is its sidebar tree with four groups and 19 pages, and it opens on **General → Welcome**. The old main pages live on in the tree: Home is **General → Overview**, Audio Mixer is under **Mixer**. The Microphone page's parts were already in Microphone, Audio Processing and Audio Routing. The status chip and profile menu moved to the page header; the live mic bar shows on the audio and mixer pages and Overview. General → Open on picks the start page (Welcome by default, or the page used last).
- The start screen now only appears when the engine is slow (over 400 ms) or fails, so a normal start goes straight to Welcome. Found by the tests: the old 900 ms splash swallowed the first click.
- A normal desktop window: move, resize (down to 900×600), minimise, maximise; it remembers its size, maximised state and (on X11) its position. The X11 window class and the Wayland app id are both `cherry`, matching the desktop entry.
- New artwork: the cherry app icon (with PNGs from 16 to 512 px), a cherry line icon, and cherry-tree decorations in fruit: no blossoms, no bunny.
- Type one pixel larger at every step; volume bars 16 px (Slim 12, Bold 20).
- **AppImage** (`packaging/appimage/build-appimage.sh`, linuxdeploy + Qt plugin): bundles Qt with the Wayland and X11 platform plugins and RNNoise, uses the system's PipeWire. From inside the app (General → App menu) or with `--install-menu-entry` it adds itself to the app launcher; the entry follows the AppImage if it moves.
- Tests: `run_e2e_nav.py` rewritten for the single window (282 checks: it opens on Welcome; every group and page by real clicks at 1280×820 and at the 900×600 minimum, scrolling like a person where a page or the sidebar is taller than the window; Welcome's and About's page buttons; keys and search; Escape does not close the window; size, position, the default start page and "the page used last" across restarts). The same test was run against the packaged AppImage. Also checked, with scripts kept outside the repository: window manager behaviour under openbox (allowed actions, resize, maximise, minimise, restore, closed maximised comes back maximised); a native Wayland window under sway (app id, title, resize, fullscreen and back, scratchpad, close, size restored); launching the AppImage from its menu entry with no terminal (FUSE-mounted, no controlling tty, unmounted after quitting); and the AppImage in a clean Ubuntu container with no Qt installed, on Wayland, connected to PipeWire.
- Found on the way: Qt 6.4's Wayland plugin crashes when a compositor has no input seat (headless Weston); every real desktop has one, and sway worked, so it only matters for unusual seatless setups. A newer Qt in the AppImage would remove it.
- 🔍 To verify on CachyOS: a real Hyprland session (floating and tiled), the AppImage on CachyOS's own PipeWire, and the icon in your launcher and taskbar.

## 3. How to verify on CachyOS

```bash
sudo pacman -S --needed base-devel cmake ninja pipewire wireplumber rnnoise qt6-base qt6-declarative qt6-svg nlohmann-json
./packaging/arch/build-package.sh          # builds and installs the package
tests/run_all.sh build                      # needs espeak-ng python-scipy python-numpy
```

Please report: PipeWire/WirePlumber/Qt versions (`pipewire --version`, `wireplumber --version`), your mic and interface, and anything that looks or sounds wrong.
