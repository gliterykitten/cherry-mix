#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Objective noise-suppression check on real (synthesized) speech.

Builds clean speech with espeak-ng, mixes in three kinds of noise people
actually have — fan hum, keyboard clatter, broadband hiss — runs the mix
through `bunnymix-offline --denoise-only <dB>`, and reports:

  * noise reduction in speech pauses (how much quieter the background gets)
  * SI-SDR before/after (overall fidelity to the clean speech)
  * speech-band level change while talking (does the voice keep its body?)

Usage: denoise_eval.py BUILD_DIR WORK_DIR [--assert]
"""
import subprocess
import sys
from pathlib import Path

import numpy as np
from scipy import signal
from scipy.io import wavfile

FS = 48000
TEXT = ("Hi everyone, welcome back to the stream. Today we are testing a brand new "
        "microphone chain. Can you hear the keyboard and the fan behind me? "
        "Hopefully not, because the noise suppression should remove them.")


def make_speech(work: Path) -> np.ndarray:
    raw = work / "speech_raw.wav"
    subprocess.run(["espeak-ng", "-v", "en-us+f3", "-s", "150", "-w", str(raw), TEXT], check=True)
    sr, x = wavfile.read(raw)
    x = x.astype(np.float64) / 32768.0
    x = signal.resample_poly(x, FS, sr)
    pad = np.zeros(int(0.8 * FS))
    x = np.concatenate([pad, x, pad])
    return 0.35 * x / np.max(np.abs(x))


def make_noise(n: int, rng: np.random.Generator) -> np.ndarray:
    t = np.arange(n) / FS
    # Fan: low rumble + blade-pass harmonics with slow wobble.
    rumble = signal.lfilter(*signal.butter(2, 300 / (FS / 2)), rng.standard_normal(n))
    hum = sum(np.sin(2 * np.pi * f * t * (1 + 0.002 * np.sin(2 * np.pi * 0.3 * t))) / k
              for k, f in enumerate([120, 240, 360, 480], 1))
    fan = 0.6 * rumble / np.std(rumble) + 0.25 * hum
    # Keyboard: random clicks, 2–8 ms decaying broadband bursts, ~8 per second.
    keys = np.zeros(n)
    for start in rng.integers(0, n - 800, size=int(8 * n / FS)):
        ln = int(rng.integers(100, 400))
        burst = rng.standard_normal(ln) * np.exp(-np.arange(ln) / (ln / 4))
        burst = signal.lfilter(*signal.butter(2, [1500 / (FS / 2), 9000 / (FS / 2)], "band"), burst)
        keys[start:start + ln] += burst * rng.uniform(1.5, 4.0)
    hiss = rng.standard_normal(n)
    noise = 0.5 * fan / np.std(fan) + 0.6 * keys / (np.std(keys) + 1e-12) + 0.3 * hiss
    return noise / np.std(noise)


def si_sdr(ref: np.ndarray, est: np.ndarray) -> float:
    ref = ref - ref.mean()
    est = est - est.mean()
    alpha = np.dot(est, ref) / np.dot(ref, ref)
    target = alpha * ref
    return 10 * np.log10(np.sum(target ** 2) / np.sum((est - target) ** 2))


def rms_db(x: np.ndarray) -> float:
    return 20 * np.log10(np.sqrt(np.mean(x ** 2)) + 1e-12)


def main() -> int:
    build, work = Path(sys.argv[1]), Path(sys.argv[2])
    do_assert = "--assert" in sys.argv
    work.mkdir(parents=True, exist_ok=True)
    rng = np.random.default_rng(42)
    clean = make_speech(work)
    noise = make_noise(len(clean), rng)
    snr_db = 10.0
    noise *= np.sqrt(np.mean(clean[np.abs(clean) > 0.01] ** 2)) / 10 ** (snr_db / 20)
    noisy = clean + noise
    wavfile.write(work / "clean.wav", FS, clean.astype(np.float32))
    wavfile.write(work / "noisy.wav", FS, noisy.astype(np.float32))

    # Speech activity mask from the clean signal (20 ms frames).
    frame = 960
    nfr = len(clean) // frame
    energy = np.array([rms_db(clean[i * frame:(i + 1) * frame]) for i in range(nfr)])
    talk = np.repeat(energy > -35, frame)
    pause = np.repeat(energy < -60, frame)
    n = nfr * frame

    print(f"speech {len(clean) / FS:.1f} s, input SNR {snr_db:.0f} dB, "
          f"talk {talk.mean() * 100:.0f} %, pauses {pause.mean() * 100:.0f} %")
    print(f"{'reduction':>10} {'pause noise':>12} {'SI-SDR':>8} {'voice level':>12}")
    base = si_sdr(clean[:n], noisy[:n])
    print(f"{'(input)':>10} {rms_db(noisy[:n][pause]):>9.1f} dB {base:>6.1f}dB {'':>12}")
    results = {}
    for red in (12, 24, 30, 45):
        out = work / f"denoised_{red}.wav"
        subprocess.run([str(build / "bunnymix-offline"), str(work / "noisy.wav"), str(out),
                        "--denoise-only", str(red), "--compensate"], check=True, capture_output=True)
        _, y = wavfile.read(out)
        y = y.astype(np.float64)[:n]
        pause_red = rms_db(y[pause]) - rms_db(noisy[:n][pause])
        voice = rms_db(y[talk]) - rms_db(clean[:n][talk])
        sdr = si_sdr(clean[:n], y)
        results[red] = (pause_red, sdr, voice)
        print(f"{red:>7} dB {pause_red:>+9.1f} dB {sdr:>6.1f}dB {voice:>+9.1f} dB")

    if do_assert:
        pr, sdr, voice = results[30]
        ok = pr < -15 and sdr > base + 3 and abs(voice) < 4
        print("PASS" if ok else "FAIL", "(30 dB setting: pause noise < -15 dB, SI-SDR +3 dB, voice within 4 dB)")
        return 0 if ok else 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
