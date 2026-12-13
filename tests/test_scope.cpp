// SPDX-License-Identifier: GPL-3.0-or-later
// Live microphone view: the engine's sample tap and the analysis the bar draws.
#include <algorithm>
#include <cstring>

#include "core/mic_scope.h"
#include "core/mixer.h"
#include "test_util.h"

using namespace bm;
using namespace bmtest;

namespace {
constexpr float kFs = 48000.0f;
constexpr int kFrame = 1600;  // samples per UI frame at 30 Hz

/// Feeds a MicScope the way the controller does: rolling window, fresh count.
struct Feeder {
  MicScope scope;
  std::vector<float> win = std::vector<float>(4096, 0.0f);
  void frame(const float* x, int n) {
    std::memmove(win.data(), win.data() + n, sizeof(float) * (win.size() - n));
    std::memcpy(win.data() + win.size() - n, x, sizeof(float) * n);
    scope.update(win.data(), int(win.size()), n);
  }
  void frames(const std::vector<float>& sig, int count) {
    for (int f = 0; f < count; ++f) frame(sig.data() + (f * kFrame) % (sig.size() - kFrame + 1), kFrame);
  }
};

int bandOf(const MicScope& s, float hz) {
  int best = 0;
  for (int b = 1; b < MicScope::kBands; ++b)
    if (std::fabs(std::log(s.bandHz(b) / hz)) < std::fabs(std::log(s.bandHz(best) / hz))) best = b;
  return best;
}

struct Rig {
  Layout layout;
  Mixer mixer{layout, kFs};
  MixerParams params{};
  std::vector<std::vector<float>> in, out;
  std::vector<const float*> inPtr;
  std::vector<float*> outPtr;
  EngineMeters meters;
  Rig() {
    in.assign(layout.strips() * 2, std::vector<float>(256, 0.0f));
    out.assign(layout.buses() * 2, std::vector<float>(256, 0.0f));
    for (auto& v : in) inPtr.push_back(v.data());
    for (auto& v : out) outPtr.push_back(v.data());
  }
  void set(int strip, float v) {
    for (auto& x : in[2 * strip]) x = v;
    for (auto& x : in[2 * strip + 1]) x = v;
  }
  void run(int cycles) {
    for (int c = 0; c < cycles; ++c) mixer.process(params, c == 0, inPtr.data(), outPtr.data(), 256, &meters);
  }
  float newest() {
    float x[64];
    meters.scope.latest(x, 64);
    float m = 0.0f;
    for (float v : x) m = std::max(m, std::fabs(v));
    return m;
  }
};
}  // namespace

BM_TEST(tap_copies_only_the_watched_strip) {
  Rig r;
  r.set(0, 0.25f);
  r.set(1, 0.5f);
  r.meters.scope.strip = 1;
  r.run(4);
  BM_CHECK(std::fabs(r.newest() - 0.5f) < 1e-6f, "watching strip 2: %f", r.newest());
  r.meters.scope.strip = 0;
  r.run(4);
  BM_CHECK(std::fabs(r.newest() - 0.25f) < 1e-6f, "watching strip 1: %f", r.newest());
  BM_CHECK(r.meters.scope.written.load() == 8u * 256u, "one sample per frame: %u", r.meters.scope.written.load());
}

BM_TEST(tap_input_vs_after_chain_and_ignores_fader) {
  Rig r;
  const int s = r.layout.hwInputs;  // a virtual strip
  r.params.strip[s].chain = dsp::ChainParams{};
  r.params.strip[s].chain.highPass.on = true;   // removes DC
  r.params.strip[s].mute = true;                // fader/mute come after the tap
  r.set(s, 0.5f);
  r.meters.scope.strip = s;
  r.meters.scope.point = 0;
  r.run(400);
  BM_CHECK(std::fabs(r.newest() - 0.5f) < 1e-6f, "input tap shows what arrives: %f", r.newest());
  r.meters.scope.point = 1;
  r.run(4);
  BM_CHECK(r.newest() < 0.01f, "after the chain the high-pass removed the DC: %f", r.newest());
}

BM_TEST(sine_level_peak_and_spectrum) {
  Feeder f;
  const auto sig = sine(1000.0f, 0.1f, kFrame * 40);  // -20 dBFS peak, -23 dBFS RMS
  f.frames(sig, 30);
  const auto& s = f.scope;
  BM_CHECK(std::fabs(s.levelDb() - (-23.01f)) < 0.2f, "RMS level %f dB", s.levelDb());
  BM_CHECK(std::fabs(s.peakDb() - (-20.0f)) < 0.2f, "peak %f dB", s.peakDb());
  BM_CHECK(s.active(), "a -23 dBFS tone counts as sound");
  const int b1k = bandOf(s, 1000.0f);
  int loudest = 0;
  for (int b = 0; b < MicScope::kBands; ++b)
    if (s.bands()[b] > s.bands()[loudest]) loudest = b;
  BM_CHECK(std::abs(loudest - b1k) <= 1, "loudest band %d (%.0f Hz), 1 kHz band %d", loudest, s.bandHz(loudest), b1k);
  BM_CHECK(s.bands()[b1k] > 0.9f, "1 kHz band near full scale for -20 dB: %f", s.bands()[b1k]);
  BM_CHECK(s.bands()[bandOf(s, 150.0f)] == 0.0f && s.bands()[bandOf(s, 6000.0f)] == 0.0f,
           "far bands stay at rest: %f %f", s.bands()[bandOf(s, 150.0f)], s.bands()[bandOf(s, 6000.0f)]);
  BM_CHECK(s.history(0) > 0.6f, "envelope shows the tone: %f", s.history(0));
  BM_CHECK(!s.calm(), "not calm while sound plays");
}

BM_TEST(silence_and_room_noise_come_to_rest) {
  Feeder f;
  f.frames(sine(300.0f, 0.3f, kFrame * 12), 10);
  const std::vector<float> silence(kFrame * 2, 0.0f);
  f.frames(silence, 5);
  BM_CHECK(!f.scope.calm(), "still scrolling out right after speech");
  BM_CHECK(f.scope.history(7) > 0.5f, "the speech is in the history 7 frames back: %f", f.scope.history(7));
  f.frames(silence, MicScope::kHistory + 40);  // history + the analysis window and band fall-off
  BM_CHECK(f.scope.calm(), "calm after the history scrolled out");
  BM_CHECK(f.scope.level() == 0.0f && !f.scope.active(), "level at rest: %f", f.scope.level());

  Feeder room;  // quiet room: white noise at -66 dBFS RMS
  const auto hiss = noise(std::pow(10.0f, -66.0f / 20.0f), kFrame * 20, 7);
  room.frames(hiss, MicScope::kHistory + 20);
  BM_CHECK(room.scope.calm(), "quiet room noise draws as calm (no endless repaint)");
  BM_CHECK(!room.scope.active() && room.scope.peak() == 0.0f, "and is not reported as sound");

  Feeder talk;  // normal speaking level, roughly: -30 dBFS RMS
  talk.frames(noise(std::pow(10.0f, -30.0f / 20.0f), kFrame * 20, 3), 10);
  BM_CHECK(talk.scope.active() && talk.scope.history(0) > 0.4f, "-30 dBFS is clearly visible: %f", talk.scope.history(0));
}

int main() { return bmtest::runAll(); }
