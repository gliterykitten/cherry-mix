// SPDX-License-Identifier: GPL-3.0-or-later
#include "voice_chain.h"

#include <cstring>

namespace bm::dsp {

namespace {
struct ModuleInfo {
  const char* id;
  const char* name;
};
constexpr ModuleInfo kInfo[kModuleCount] = {
    {"highpass", "High-Pass"}, {"denoise", "AI Denoise"}, {"gate", "Noise Gate"},
    {"expander", "Expander"},  {"agc", "Auto Gain"},      {"eq", "Equalizer"},
    {"deesser", "De-Esser"},   {"compressor", "Compressor"}, {"reverb", "Reverb"},
    {"limiter", "Limiter"},
};
}  // namespace

const char* moduleId(Module m) {
  const int i = static_cast<int>(m);
  return (i >= 0 && i < kModuleCount) ? kInfo[i].id : "";
}
const char* moduleName(Module m) {
  const int i = static_cast<int>(m);
  return (i >= 0 && i < kModuleCount) ? kInfo[i].name : "";
}
bool moduleFromId(const char* id, Module& out) {
  for (int i = 0; i < kModuleCount; ++i) {
    if (std::strcmp(kInfo[i].id, id) == 0) {
      out = static_cast<Module>(i);
      return true;
    }
  }
  return false;
}

ChainOrder sanitizeOrder(const ChainOrder& o) {
  ChainOrder out{};
  bool used[kModuleCount] = {};
  int k = 0;
  for (Module m : o) {
    const int i = static_cast<int>(m);
    if (i < 0 || i >= kModuleCount || used[i]) continue;
    used[i] = true;
    out[k++] = m;
  }
  for (Module m : defaultChainOrder()) {
    const int i = static_cast<int>(m);
    if (!used[i]) {
      used[i] = true;
      out[k++] = m;
    }
  }
  return out;
}

void VoiceChain::prepare(float fs) {
  hp_.prepare(fs);
  dn_.prepare(fs);
  gate_.prepare(fs);
  exp_.prepare(fs);
  agc_.prepare(fs);
  eq_.prepare(fs);
  ds_.prepare(fs);
  comp_.prepare(fs);
  rev_.prepare(fs);
  lim_.prepare(fs);
}

void VoiceChain::setParams(const ChainParams& p) {
  order_ = p.order;  // already sanitized by whoever built the params
  hp_.setParams(p.highPass);
  dn_.setParams(p.denoise);
  gate_.setParams(p.gate);
  exp_.setParams(p.expander);
  agc_.setParams(p.agc);
  eq_.setParams(p.eq);
  ds_.setParams(p.deEsser);
  comp_.setParams(p.compressor);
  rev_.setParams(p.reverb);
  lim_.setParams(p.limiter);
}

void VoiceChain::process(float* l, float* r, int n) {
  for (Module m : order_) {
    switch (m) {
      case Module::HighPass: hp_.process(l, r, n); break;
      case Module::Denoise: dn_.process(l, r, n); break;
      case Module::Gate: gate_.process(l, r, n); break;
      case Module::Expander: exp_.process(l, r, n); break;
      case Module::Agc: agc_.process(l, r, n); break;
      case Module::Eq: eq_.process(l, r, n); break;
      case Module::DeEsser: ds_.process(l, r, n); break;
      case Module::Compressor: comp_.process(l, r, n); break;
      case Module::Reverb: rev_.process(l, r, n); break;
      case Module::Limiter: lim_.process(l, r, n); break;
      default: break;
    }
  }
}

int VoiceChain::latencySamples() const {
  return dn_.latencySamples() + gate_.latencySamples() + lim_.latencySamples();
}

ChainTelemetry VoiceChain::telemetry() const {
  ChainTelemetry t;
  t.gateGainDb = gate_.gainDb();
  t.expanderGrDb = exp_.grDb();
  t.agcGainDb = agc_.gainDb();
  t.deEsserGrDb = ds_.grDb();
  t.compressorGrDb = comp_.grDb();
  t.limiterGrDb = lim_.grDb();
  t.vad = dn_.vad();
  t.denoiseAvailable = dn_.available();
  t.latencySamples = latencySamples();
  return t;
}

}  // namespace bm::dsp
