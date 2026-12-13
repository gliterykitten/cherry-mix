// SPDX-License-Identifier: GPL-3.0-or-later
#include "mixer.h"

#include <cstring>

namespace bm {

using dsp::dbToLin;

namespace {
inline float peakOf(const float* x, int n) {
  float p = 0.0f;
  for (int i = 0; i < n; ++i) p = std::max(p, std::fabs(x[i]));
  return p;
}
inline float faderLin(float db) { return db <= -60.0f ? 0.0f : dbToLin(std::min(db, 12.0f)); }

/// dst[i] += src[i] * (g0 + (g1-g0)*i/n)  — linear ramp, no zipper noise.
inline void addRamped(float* dst, const float* src, float g0, float g1, int n) {
  if (g0 == g1) {
    if (g1 == 0.0f) return;
    for (int i = 0; i < n; ++i) dst[i] += src[i] * g1;
    return;
  }
  const float step = (g1 - g0) / static_cast<float>(n);
  float g = g0;
  for (int i = 0; i < n; ++i, g += step) dst[i] += src[i] * g;
}
inline void mulRamped(float* x, float g0, float g1, int n) {
  if (g0 == g1) {
    if (g1 == 1.0f) return;
    for (int i = 0; i < n; ++i) x[i] *= g1;
    return;
  }
  const float step = (g1 - g0) / static_cast<float>(n);
  float g = g0;
  for (int i = 0; i < n; ++i, g += step) x[i] *= g;
}
}  // namespace

Mixer::Mixer(const Layout& layout, float sampleRate) : layout_(layout), fs_(sampleRate) {
  layout_.clamp();
  for (int s = 0; s < layout_.strips(); ++s) {
    chains_.push_back(std::make_unique<dsp::VoiceChain>());
    chains_.back()->prepare(fs_);
  }
  busEq_.resize(layout_.buses());
  for (int b = 0; b < layout_.buses(); ++b) {
    busEq_[b].prepare(fs_);
    busLim_.push_back(std::make_unique<dsp::Limiter>());
    busLim_.back()->prepare(fs_);
  }
  sl_.assign(kMaxBlock, 0.0f);
  sr_.assign(kMaxBlock, 0.0f);
  acc_.assign(static_cast<size_t>(layout_.buses()) * 2, std::vector<float>(kMaxBlock, 0.0f));
}

void Mixer::applyParams(const MixerParams& p) {
  for (int s = 0; s < layout_.strips(); ++s) chains_[s]->setParams(p.strip[s].chain);
  for (int b = 0; b < layout_.buses(); ++b) {
    busEq_[b].setParams(p.bus[b].eq);
    busLim_[b]->setParams(p.bus[b].limiter);
  }
}

int Mixer::maxStripLatency() const {
  int m = 0;
  for (const auto& c : chains_) m = std::max(m, c->latencySamples());
  return m;
}

void Mixer::process(const MixerParams& p, bool paramsChanged, const float* const* in, float* const* out, int n,
                    EngineMeters* meters) {
  if (paramsChanged || needParams_) {
    applyParams(p);
    needParams_ = false;
  }
  for (int off = 0; off < n; off += kMaxBlock) processChunk(p, in, out, off, std::min(kMaxBlock, n - off), meters);
}

void Mixer::processChunk(const MixerParams& p, const float* const* in, float* const* out, int off, int n,
                         EngineMeters* meters) {
  const int S = layout_.strips(), B = layout_.buses();
  for (auto& a : acc_) std::memset(a.data(), 0, sizeof(float) * n);

  bool anySolo = false;
  for (int s = 0; s < S; ++s) anySolo |= p.strip[s].solo;

  float* L = sl_.data();
  float* R = sr_.data();
  for (int s = 0; s < S; ++s) {
    const StripParams& sp = p.strip[s];
    const float* inL = in ? in[2 * s] : nullptr;
    const float* inR = in ? in[2 * s + 1] : nullptr;
    if (inL) std::memcpy(L, inL + off, sizeof(float) * n); else std::memset(L, 0, sizeof(float) * n);
    if (inR) std::memcpy(R, inR + off, sizeof(float) * n); else std::memcpy(R, L, sizeof(float) * n);

    if (meters) {
      float pk = 0.0f;
      for (int i = 0; i < n; ++i) pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i])));
      meters->strip[s].in.raise(pk);
    }
    const bool tapped = meters && meters->scope.strip.load(std::memory_order_relaxed) == s;
    const int tapPoint = tapped ? meters->scope.point.load(std::memory_order_relaxed) : -1;
    if (tapPoint == 0) meters->scope.push(L, R, n);

    if (sp.mono) {
      for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + R[i]);
      chains_[s]->process(L, nullptr, n);
      std::memcpy(R, L, sizeof(float) * n);
    } else {
      chains_[s]->process(L, R, n);
    }

    if (tapPoint == 1) meters->scope.push(L, sp.mono ? nullptr : R, n);

    // Fader + balance with mute/solo, ramped across the chunk.
    const bool silent = sp.mute || (anySolo && !sp.solo);
    const float g = silent ? 0.0f : faderLin(sp.gainDb);
    const float bal = dsp::clampf(sp.balance, -1.0f, 1.0f);
    const float tgt[2] = {g * std::min(1.0f, 1.0f - bal), g * std::min(1.0f, 1.0f + bal)};
    mulRamped(L, stripGain_[s][0], tgt[0], n);
    mulRamped(R, stripGain_[s][1], tgt[1], n);
    stripGain_[s][0] = tgt[0];
    stripGain_[s][1] = tgt[1];

    if (meters) {
      auto& m = meters->strip[s];
      m.out[0].raise(peakOf(L, n));
      m.out[1].raise(peakOf(R, n));
      const auto t = chains_[s]->telemetry();
      m.gateGainDb.store(t.gateGainDb, std::memory_order_relaxed);
      m.expanderGrDb.store(t.expanderGrDb, std::memory_order_relaxed);
      m.agcGainDb.store(t.agcGainDb, std::memory_order_relaxed);
      m.deEsserGrDb.store(t.deEsserGrDb, std::memory_order_relaxed);
      m.compressorGrDb.store(t.compressorGrDb, std::memory_order_relaxed);
      m.limiterGrDb.store(t.limiterGrDb, std::memory_order_relaxed);
      m.vad.store(t.vad, std::memory_order_relaxed);
      m.latencySamples.store(t.latencySamples, std::memory_order_relaxed);
      m.denoiseAvailable.store(t.denoiseAvailable, std::memory_order_relaxed);
    }

    // Sends.
    for (int b = 0; b < B; ++b) {
      const float target = ((sp.route >> b) & 1u) ? 1.0f : 0.0f;
      const float cur = send_[s][b];
      if (cur == 0.0f && target == 0.0f) continue;
      addRamped(acc_[2 * b].data(), L, cur, target, n);
      addRamped(acc_[2 * b + 1].data(), R, cur, target, n);
      send_[s][b] = target;
    }
  }

  for (int b = 0; b < B; ++b) {
    const BusParams& bp = p.bus[b];
    float* bl = acc_[2 * b].data();
    float* br = acc_[2 * b + 1].data();
    if (bp.mono)
      for (int i = 0; i < n; ++i) bl[i] = br[i] = 0.5f * (bl[i] + br[i]);
    busEq_[b].process(bl, br, n);
    const float tgt = bp.mute ? 0.0f : faderLin(bp.gainDb);
    mulRamped(bl, busGain_[b], tgt, n);
    mulRamped(br, busGain_[b], tgt, n);
    busGain_[b] = tgt;
    busLim_[b]->process(bl, br, n);
    if (meters) {
      meters->bus[b].out[0].raise(peakOf(bl, n));
      meters->bus[b].out[1].raise(peakOf(br, n));
      meters->bus[b].limiterGrDb.store(busLim_[b]->grDb(), std::memory_order_relaxed);
    }
    if (out) {
      if (out[2 * b]) std::memcpy(out[2 * b] + off, bl, sizeof(float) * n);
      if (out[2 * b + 1]) std::memcpy(out[2 * b + 1] + off, br, sizeof(float) * n);
    }
  }
}

}  // namespace bm
