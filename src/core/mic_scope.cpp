// SPDX-License-Identifier: GPL-3.0-or-later
#include "mic_scope.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace bm {
namespace {
constexpr float kPi = 3.14159265358979f;
constexpr float kBandLoHz = 60.0f, kBandHiHz = 12000.0f;
constexpr float kBandFloorDb = -78.0f, kBandTopDb = -18.0f;  // spectrum scale (sine-amplitude dB)
constexpr float kLevelFallDbPerSec = 36.0f;
constexpr float kPeakHoldSec = 1.0f, kActiveHoldSec = 0.33f, kHistorySec = 256.0f / 30.0f;
// band smoothing per frame at 30 frames a second: rise, fall, fall-off without input
constexpr float kAttack30 = 0.65f, kRelease30 = 0.22f, kDecay30 = 0.78f;
float toDb(float lin) { return lin > 1e-9f ? 20.0f * std::log10(lin) : -180.0f; }
}  // namespace

MicScope::MicScope() : buf_(kFft), twiddle_(kFft / 2), bitrev_(kFft) {
  for (int i = 0; i < kFft; ++i) window_[i] = 0.5f - 0.5f * std::cos(2.0f * kPi * i / (kFft - 1));
  for (int i = 0; i < kFft / 2; ++i) twiddle_[i] = std::polar(1.0f, -2.0f * kPi * i / kFft);
  int bits = 0;
  while ((1 << bits) < kFft) ++bits;
  for (int i = 0; i < kFft; ++i) {
    int r = 0;
    for (int b = 0; b < bits; ++b) r |= ((i >> b) & 1) << (bits - 1 - b);
    bitrev_[i] = r;
  }
  setSampleRate(48000.0f);
  setFrameRate(30);
}

void MicScope::setFrameRate(int hz) {
  hz_ = std::clamp(hz, 10, 240);
  const float k = 30.0f / float(hz_);   // one frame here is k frames at 30 a second
  fallDb_ = kLevelFallDbPerSec / float(hz_);
  peakHoldFrames_ = int(std::lround(kPeakHoldSec * hz_));
  activeHoldFrames_ = std::max(1, int(std::lround(kActiveHoldSec * hz_)));
  histFrames_ = std::min(kHistory, int(std::lround(kHistorySec * hz_)));
  attack_ = 1.0f - std::pow(1.0f - kAttack30, k);
  release_ = 1.0f - std::pow(1.0f - kRelease30, k);
  decay_ = std::pow(kDecay30, k);
  quietFrames_ = std::min(quietFrames_, histFrames_ + 1);
}

void MicScope::setSampleRate(float fs) {
  fs_ = fs > 1000.0f ? fs : 48000.0f;
  const float hi = std::min(kBandHiHz, 0.45f * fs_);
  for (int b = 0; b <= kBands; ++b) {
    const float f = kBandLoHz * std::pow(hi / kBandLoHz, float(b) / kBands);
    edgeK_[b] = f * kFft / fs_;
  }
  for (int b = 0; b < kBands; ++b) centerHz_[b] = std::sqrt(edgeK_[b] * edgeK_[b + 1]) * fs_ / kFft;
  reset();
}

void MicScope::reset() {
  bands_.fill(0.0f);
  hist_.fill(0.0f);
  head_ = 0;
  quietFrames_ = histFrames_ + 1;
  levelDb_ = peakDb_ = kFloorDb;
  peakAge_ = 0;
  activeHold_ = 0;
}

void MicScope::fft() {
  for (int i = 0; i < kFft; ++i)
    if (i < bitrev_[i]) std::swap(buf_[i], buf_[bitrev_[i]]);
  for (int len = 2; len <= kFft; len <<= 1) {
    const int half = len >> 1, step = kFft / len;
    for (int i = 0; i < kFft; i += len)
      for (int k = 0; k < half; ++k) {
        const std::complex<float> t = twiddle_[k * step] * buf_[i + k + half];
        buf_[i + k + half] = buf_[i + k] - t;
        buf_[i + k] += t;
      }
  }
}

void MicScope::update(const float* x, int count, int fresh) {
  // ---- level and envelope over the samples that arrived since last frame
  const int nf = std::clamp(fresh, 0, count);
  double sq = 0.0;
  float pk = 0.0f;
  for (int i = count - nf; i < count; ++i) {
    sq += double(x[i]) * x[i];
    pk = std::max(pk, std::fabs(x[i]));
  }
  const float rmsDb = nf > 0 ? toDb(float(std::sqrt(sq / nf))) : -180.0f;
  levelDb_ = std::max({rmsDb, levelDb_ - fallDb_, kFloorDb});
  const float pkDb = std::max(toDb(pk), kFloorDb);
  if (pkDb >= peakDb_) {
    peakDb_ = pkDb;
    peakAge_ = 0;
  } else if (++peakAge_ > peakHoldFrames_) {
    peakDb_ = std::max(pkDb, peakDb_ - 2 * fallDb_);
  }
  activeHold_ = rmsDb > kVoiceDb ? activeHoldFrames_ : std::max(0, activeHold_ - 1);

  // Envelope: RMS on a -56..-6 dB scale; below kCalmDb it is "no sound".
  const float env = rmsDb <= kCalmDb ? 0.0f : std::clamp((rmsDb - kCalmDb) / 50.0f, 0.0f, 1.0f);
  head_ = (head_ + 1) % kHistory;
  hist_[head_] = env;

  // ---- spectrum of the newest kFft samples
  bool bandsMoving = false;
  if (count >= kFft) {
    const float* w = x + count - kFft;
    for (int i = 0; i < kFft; ++i) buf_[i] = std::complex<float>(w[i] * window_[i], 0.0f);
    fft();
    // |X| * 2 / sum(window) = amplitude of a sine in that bin; sum(Hann) = N/2.
    const float scale = 4.0f / kFft;
    auto mag = [&](int k) { return std::abs(buf_[std::clamp(k, 0, kFft / 2)]) * scale; };
    for (int b = 0; b < kBands; ++b) {
      const float lo = edgeK_[b], hi = edgeK_[b + 1];
      float m = 0.0f;
      const int k0 = int(std::ceil(lo)), k1 = int(std::floor(hi));
      if (k1 >= k0) {
        for (int k = k0; k <= k1; ++k) m = std::max(m, mag(k));
      } else {  // band narrower than one bin: interpolate at its centre
        const float kc = 0.5f * (lo + hi);
        const int ki = int(kc);
        const float t = kc - ki;
        m = (1.0f - t) * mag(ki) + t * mag(ki + 1);
      }
      float v = std::clamp((toDb(m) - kBandFloorDb) / (kBandTopDb - kBandFloorDb), 0.0f, 1.0f);
      if (v < 0.03f) v = 0.0f;
      float& cur = bands_[b];
      cur += (v - cur) * (v > cur ? attack_ : release_);
      if (cur < 0.005f) cur = 0.0f;
      bandsMoving |= cur > 0.0f;
    }
  } else {
    for (auto& b : bands_) {
      b *= decay_;
      if (b < 0.005f) b = 0.0f;
      bandsMoving |= b > 0.0f;
    }
  }
  quietFrames_ = (env > 0.0f || bandsMoving) ? 0 : std::min(quietFrames_ + 1, histFrames_ + 1);
}

}  // namespace bm
