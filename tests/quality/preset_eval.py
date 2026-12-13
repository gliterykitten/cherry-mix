#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""Measure each voice preset end to end, as the app applies it.

Uses the same speech and noise as denoise_eval.py, runs the full preset chain
through `bunnymix-offline --preset NAME --compensate`, and reports, per input
SNR (10 dB is a normal room, 0 dB a loud one):

  * noise floor: pause level relative to talk level. This is what a listener
    hears, and unlike the raw pause level it is not changed by make-up gain
    or AGC. Lower is better.
  * SI-SDR: overall fidelity to the clean speech. Higher is better.
  * LSD: log-spectral distance from the clean speech while talking, after
    matching the overall level (dB, lower is better). It rises when the voice
    sounds thin, muffled, metallic or "underwater".
  * musical noise: kurtosis of the spectrogram in pauses, measured on a
    separate take with steady fan and hiss only (keyboard clicks would
    swamp it). Isolated chirps ("birdies", the metallic artifact of noise
    suppression) raise it; steady noise is about 9. Only pauses at least
    200 ms away from speech count.
  * clean LSD: the same distance when the input has no noise at all, so a
    preset that colours clean speech too much shows here.

Usage: preset_eval.py BUILD_DIR WORK_DIR [--assert]
"""
import subprocess
import sys
from pathlib import Path

import numpy as np
from scipy import signal
from scipy.io import wavfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
from denoise_eval import FS, make_noise, make_speech, rms_db, si_sdr  # noqa: E402

PRESETS = ("bypass", "natural", "broadcast", "noisy")


def stft_db(x: np.ndarray) -> np.ndarray:
    _, _, z = signal.stft(x, FS, nperseg=1024, noverlap=768)
    return 20 * np.log10(np.abs(z) + 1e-9)


def lsd(ref: np.ndarray, est: np.ndarray, mask: np.ndarray) -> float:
    """Log-spectral distance in talk frames, 100 Hz - 8 kHz, level matched."""
    est = est * np.sqrt(np.sum(ref[mask] ** 2) / (np.sum(est[mask] ** 2) + 1e-20))
    r, e = stft_db(ref), stft_db(est)
    hop = 256
    cols = np.array([mask[min(len(mask) - 1, i * hop)] for i in range(r.shape[1])])
    lo, hi = int(100 / (FS / 1024)), int(8000 / (FS / 1024))
    r, e = r[lo:hi, cols], e[lo:hi, cols]
    floor = r.max() - 60  # ignore bins far below the speech (no audible meaning)
    keep = r > floor
    d = np.where(keep, (np.maximum(r, floor) - np.maximum(e, floor)) ** 2, 0.0)
    return float(np.mean(np.sqrt(d.sum(axis=0) / np.maximum(keep.sum(axis=0), 1))))


def musical(y: np.ndarray, mask: np.ndarray) -> float:
    _, _, z = signal.stft(y, FS, nperseg=1024, noverlap=768)
    hop = 256
    cols = np.array([mask[min(len(mask) - 1, i * hop)] for i in range(z.shape[1])])
    lo, hi = int(200 / (FS / 1024)), int(8000 / (FS / 1024))
    p = np.abs(z[lo:hi, cols]) ** 2
    if p.size == 0 or p.sum() == 0:
        return 0.0
    p = p / p.mean(axis=1, keepdims=True).clip(1e-30)  # per-band normalise
    m = p.mean()
    return float(np.mean((p - m) ** 4) / (np.mean((p - m) ** 2) ** 2 + 1e-30))


def steady_noise(n: int, rng: np.random.Generator) -> np.ndarray:
    rumble = signal.lfilter(*signal.butter(2, 300 / (FS / 2)), rng.standard_normal(n))
    pink = signal.lfilter([0.049922, -0.095993, 0.050613, -0.004408], [1, -2.494956, 2.017265, -0.522189],
                          rng.standard_normal(n))
    x = 0.6 * rumble / np.std(rumble) + 0.8 * pink / np.std(pink)
    return x / np.std(x)


def run(build: Path, src: Path, out: Path, preset: str) -> np.ndarray:
    subprocess.run([str(build / "bunnymix-offline"), str(src), str(out), "--preset", preset, "--compensate"],
                   check=True, capture_output=True)
    _, y = wavfile.read(out)
    return y.astype(np.float64)


def main() -> int:
    build, work = Path(sys.argv[1]), Path(sys.argv[2])
    do_assert = "--assert" in sys.argv
    work.mkdir(parents=True, exist_ok=True)
    rng = np.random.default_rng(42)
    clean = make_speech(work)
    base_noise = make_noise(len(clean), rng)
    frame = 960
    nfr = len(clean) // frame
    n = nfr * frame
    energy = np.array([rms_db(clean[i * frame:(i + 1) * frame]) for i in range(nfr)])
    talk = np.repeat(energy > -35, frame)
    pause = np.repeat(energy < -60, frame)
    # Pauses at least 200 ms from any speech, so word tails don't count as chirps.
    near = np.convolve((energy > -60).astype(float), np.ones(21), "same") > 0
    quiet = np.repeat(~near, frame)
    clean = clean[:n]
    speech_rms = np.sqrt(np.mean(clean[talk] ** 2))
    wavfile.write(work / "clean.wav", FS, clean.astype(np.float32))

    steady = clean + steady_noise(n, rng) * speech_rms / 10 ** (10 / 20)
    wavfile.write(work / "steady.wav", FS, steady.astype(np.float32))
    mus = {"(input)": musical(steady, quiet)}
    for p in PRESETS:
        mus[p] = musical(run(build, work / "steady.wav", work / f"steady_{p}.wav", p)[:n], quiet)

    clean_lsd = {}
    for p in PRESETS:
        y = run(build, work / "clean.wav", work / f"clean_{p}.wav", p)[:n]
        clean_lsd[p] = lsd(clean, y, talk)

    results = {}
    for snr in (10, 0):
        noise = base_noise[:n] * speech_rms / 10 ** (snr / 20)
        noisy = clean + noise
        src = work / f"noisy_{snr}.wav"
        wavfile.write(src, FS, noisy.astype(np.float32))
        print(f"\ninput SNR {snr} dB")
        print(f"{'preset':>10} {'noise floor':>12} {'SI-SDR':>8} {'LSD':>7} {'musical':>8} {'clean LSD':>10} {'peak':>7}")
        floor_in = rms_db(noisy[pause]) - rms_db(noisy[talk])
        print(f"{'(input)':>10} {floor_in:>9.1f} dB {si_sdr(clean, noisy):>6.1f}dB {lsd(clean, noisy, talk):>5.1f}dB "
              f"{mus['(input)']:>8.1f}")
        for p in PRESETS:
            y = run(build, src, work / f"out_{snr}_{p}.wav", p)[:n]
            r = dict(floor=rms_db(y[pause]) - rms_db(y[talk]), sdr=si_sdr(clean, y), lsd=lsd(clean, y, talk),
                     mus=mus[p], clean=clean_lsd[p], peak=20 * np.log10(np.max(np.abs(y)) + 1e-12))
            results[(snr, p)] = r
            print(f"{p:>10} {r['floor']:>9.1f} dB {r['sdr']:>6.1f}dB {r['lsd']:>5.1f}dB {r['mus']:>8.1f} "
                  f"{r['clean']:>8.1f}dB {r['peak']:>5.1f}dB")

    if do_assert:
        fails = []
        for p in ("natural", "broadcast", "noisy"):
            for snr in (10, 0):
                r = results[(snr, p)]
                if r["floor"] > results[(snr, "bypass")]["floor"] - 12:
                    fails.append(f"{p} @ {snr} dB: noise floor only {r['floor']:.1f} dB")
                if r["peak"] > -0.9:
                    fails.append(f"{p} @ {snr} dB: peak {r['peak']:.2f} dBFS above the limiter ceiling")
            if results[(10, p)]["mus"] > 60:
                fails.append(f"{p}: chirpy pauses, musical-noise score {results[(10, p)]['mus']:.0f}")
            if results[(10, p)]["clean"] > 4.0:
                fails.append(f"{p}: colours clean speech, LSD {results[(10, p)]['clean']:.1f} dB")
        print("PASS" if not fails else "FAIL: " + "; ".join(fails),
              "(each preset: noise floor 12 dB below bypass, peaks under -0.9 dBFS, musical noise < 60, clean-speech LSD < 4 dB)")
        return 1 if fails else 0
    return 0


if __name__ == "__main__":
    sys.exit(main())
