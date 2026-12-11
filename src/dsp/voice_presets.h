// SPDX-License-Identifier: GPL-3.0-or-later
// Voice presets ("Natural", "Broadcast", "Noisy room", "Bypass").
//
// Shared by the app and bunnymix-offline so the quality tests measure exactly
// what a user gets when they click a preset. Values are tuned with
// tests/quality/preset_eval.py: see docs/PERFORMANCE.md for the numbers.
#pragma once

#include <string>

#include "dsp/voice_chain.h"

namespace bm::dsp {

// Fills `p` with the preset's settings (everything else off, default order).
// Returns false for an unknown name and leaves `p` untouched.
inline bool voicePreset(const std::string& name, ChainParams& p) {
  ChainParams c;
  if (name == "natural") {
    c.highPass = {true, 80.0f};
    c.denoise.on = true;
    c.denoise.reductionDb = 24.0f;
    c.expander.on = true;
    c.expander.thresholdDb = -52.0f;
    c.compressor.on = true;
    c.compressor.thresholdDb = -20.0f;
    c.compressor.ratio = 2.5f;
    c.compressor.makeupDb = 3.0f;
    c.limiter.on = true;
  } else if (name == "broadcast") {
    c.highPass = {true, 90.0f};
    c.denoise.on = true;
    c.denoise.reductionDb = 30.0f;
    c.expander.on = true;
    c.expander.thresholdDb = -50.0f;
    c.agc.on = true;
    c.eq.on = true;
    c.eq.band[0].gainDb = 2.0f;
    c.eq.band[1].gainDb = -2.0f;
    c.eq.band[3].gainDb = 2.5f;
    c.eq.band[4].gainDb = 2.0f;
    c.deEsser.on = true;
    c.deEsser.freq = 6500.0f;
    c.deEsser.thresholdDb = -32.0f;
    c.compressor.on = true;
    c.compressor.thresholdDb = -24.0f;
    c.compressor.ratio = 4.0f;
    c.compressor.makeupDb = 5.0f;
    c.limiter.on = true;
  } else if (name == "noisy") {
    c.highPass = {true, 100.0f};
    c.denoise.on = true;
    // 30 dB, not more: past ~30 dB the blend-back stops masking RNNoise's
    // own artifacts and pauses get chirpy ("metallic"), for only ~1.5 dB
    // more quiet. The voice-activity duck is left off for the same reason:
    // false triggers in pauses let short bursts through. The gate does the
    // last step instead.
    c.denoise.reductionDb = 30.0f;
    c.gate.on = true;
    c.gate.thresholdDb = -45.0f;
    c.compressor.on = true;
    c.compressor.thresholdDb = -22.0f;
    c.compressor.makeupDb = 4.0f;
    c.limiter.on = true;
  } else if (name != "bypass") {
    return false;
  }
  p = c;
  return true;
}

}  // namespace bm::dsp
