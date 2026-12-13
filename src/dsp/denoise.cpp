// SPDX-License-Identifier: GPL-3.0-or-later
#include "denoise.h"

#include <rnnoise.h>

#include <cstring>

namespace bm::dsp {

namespace {
constexpr float kScale = 32768.0f;  // RNNoise expects 16-bit-range floats
constexpr float kInvScale = 1.0f / 32768.0f;
}  // namespace

Denoiser::~Denoiser() {
  for (auto*& s : st_) {
    if (s) rnnoise_destroy(s);
    s = nullptr;
  }
}

void Denoiser::prepare(float fs) {
  available_ = (static_cast<int>(fs + 0.5f) == 48000) && rnnoise_get_frame_size() == kFrame;
  for (auto*& s : st_) {
    if (!s && available_) s = rnnoise_create(nullptr);
  }
  if (!st_[0] || !st_[1]) available_ = false;
  vadAtt_ = timeCoef(5.0f, fs);
  vadRel_ = timeCoef(180.0f, fs);
  cur_ = {};
  dirty_ = true;
  reset();
}

void Denoiser::reset() {
  for (auto* s : st_)
    if (s) rnnoise_init(s, nullptr);
  std::memset(in_, 0, sizeof(in_));
  std::memset(out_, 0, sizeof(out_));
  std::memset(hist_, 0, sizeof(hist_));
  std::memset(vadHist_, 0, sizeof(vadHist_));
  pos_ = 0;
  vad_ = 0.0f;
  vadGain_ = 1.0f;
  twinState_ = true;  // both networks were just initialised the same way
}

void Denoiser::setParams(const DenoiseParams& p) {
  if (p == cur_ && !dirty_) return;
  const bool turnOn = p.on && !cur_.on;
  cur_ = p;
  dirty_ = false;
  mixBack_ = dbToLin(-clampf(p.reductionDb, 0.0f, 100.0f));
  vadFloor_ = mixBack_;
  if (turnOn) reset();
}

void Denoiser::runFrame(bool stereo) {
  // A mono microphone reaches us as two identical channels. While both input
  // frames are bit-for-bit the same and the two networks are in the same
  // state, the second network would compute exactly what the first does, so
  // it runs once and the result is copied. The moment the channels differ,
  // the second network takes a copy of the first one's state and both run:
  // the output is identical to always running two networks, at half the CPU
  // for mono mics.
  if (!stereo) twinState_ = false;  // st_[1] does not follow along in mono
  if (stereo) {
    const bool sameIn = std::memcmp(in_[0], in_[1], sizeof(in_[0])) == 0;
    if (!sameIn && twinState_) {
      std::memcpy(st_[1], st_[0], static_cast<size_t>(rnnoise_get_size()));
      twinState_ = false;
    }
    if (sameIn && twinState_) {
      runChannel(0);
      std::memcpy(out_[1], out_[0], sizeof(out_[0]));
      std::memcpy(hist_[1], hist_[0], sizeof(hist_[0]));
      finishFrame(stereo, vadLast_);
      return;
    }
  }
  float v = runChannel(0);
  if (stereo) v = std::max(v, runChannel(1));
  finishFrame(stereo, v);
}

float Denoiser::runChannel(int ch) {
  float* f = in_[ch];
  for (int i = 0; i < kFrame; ++i) scratch_[i] = f[i] * kScale;
  const float v = rnnoise_process_frame(st_[ch], scratch_, scratch_);
  const float* dry = hist_[ch][1];  // input from two frames ago == model output alignment
  float* o = out_[ch];
  for (int i = 0; i < kFrame; ++i) {
    const float wet = scratch_[i] * kInvScale;
    o[i] = wet + mixBack_ * (dry[i] - wet);
  }
  std::memcpy(hist_[ch][1], hist_[ch][0], sizeof(float) * kFrame);
  std::memcpy(hist_[ch][0], f, sizeof(float) * kFrame);
  if (ch == 0) vadLast_ = v;
  return v;
}

void Denoiser::finishFrame(bool stereo, float v) {
  vadHist_[2] = vadHist_[1];
  vadHist_[1] = vadHist_[0];
  vadHist_[0] = v;
  vad_ = v;

  if (cur_.vadThreshold > 0.0f) {
    // The audio in out_ is two frames older than the VAD we just got, so the
    // max over the last three VAD values gives ~20 ms of look-ahead: the
    // ducking lifts *before* the first syllable instead of clipping it.
    const float vMax = std::max(vadHist_[0], std::max(vadHist_[1], vadHist_[2]));
    const float target = vMax >= cur_.vadThreshold ? 1.0f : vadFloor_;
    for (int i = 0; i < kFrame; ++i) {
      const float c = target > vadGain_ ? vadAtt_ : vadRel_;
      vadGain_ = target + c * (vadGain_ - target);
      out_[0][i] *= vadGain_;
      if (stereo) out_[1][i] *= vadGain_;
    }
  }
}

void Denoiser::process(float* l, float* r, int n) {
  if (!cur_.on || !available_) return;
  const bool stereo = r != nullptr;
  for (int i = 0; i < n; ++i) {
    in_[0][pos_] = l[i];
    l[i] = out_[0][pos_];
    if (stereo) {
      in_[1][pos_] = r[i];
      r[i] = out_[1][pos_];
    }
    if (++pos_ == kFrame) {
      pos_ = 0;
      runFrame(stereo);
    }
  }
}

}  // namespace bm::dsp
