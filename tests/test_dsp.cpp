// SPDX-License-Identifier: GPL-3.0-or-later
// DSP unit tests: every processor is checked against its specification with
// measured signals, not just "it runs".
#include "dsp/voice_chain.h"
#include "test_util.h"

using namespace bm::dsp;
using namespace bmtest;

namespace {
constexpr float kFs = 48000.0f;

// Process a mono buffer through any stage in blocks of 256 (like a real quantum).
template <typename T>
void runBlocks(T& stage, std::vector<float>& x, bool stereo = false) {
  std::vector<float> r = x;
  for (size_t i = 0; i < x.size(); i += 256) {
    const int n = int(std::min<size_t>(256, x.size() - i));
    stage.process(x.data() + i, stereo ? r.data() + i : nullptr, n);
  }
}
}  // namespace

BM_TEST(eq_peaking_band_matches_design) {
  Equalizer eq;
  eq.prepare(kFs);
  EqParams p;
  p.on = true;
  p.band[2] = {1000.0f, 6.0f, 1.0f};
  eq.setParams(p);
  auto x = sine(1000.0f, 0.1f, 48000);
  runBlocks(eq, x);
  const double gain = db(rms(x.data() + 24000, 24000) / (0.1 / std::sqrt(2.0)));
  BM_CHECK(std::fabs(gain - 6.0) < 0.1, "measured %.3f dB", gain);
  double f = 1000.0, r = 0.0;
  Equalizer::response(p, kFs, &f, &r, 1);
  BM_CHECK(std::fabs(r - 6.0) < 0.01, "response() %.3f dB", r);
  f = 100.0;
  Equalizer::response(p, kFs, &f, &r, 1);
  BM_CHECK(std::fabs(r) < 0.3, "far band %.3f dB", r);
}

BM_TEST(highpass_removes_rumble_keeps_voice) {
  HighPass hp;
  hp.prepare(kFs);
  hp.setParams({true, 80.0f});
  auto lo = sine(20.0f, 0.5f, 96000);
  runBlocks(hp, lo);
  const double att = db(rms(lo.data() + 48000, 48000) / (0.5 / std::sqrt(2.0)));
  BM_CHECK(att < -20.0, "20 Hz at %.1f dB", att);
  HighPass hp2;
  hp2.prepare(kFs);
  hp2.setParams({true, 80.0f});
  auto v = sine(1000.0f, 0.5f, 48000);
  runBlocks(hp2, v);
  const double g = db(rms(v.data() + 24000, 24000) / (0.5 / std::sqrt(2.0)));
  BM_CHECK(std::fabs(g) < 0.05, "1 kHz at %.3f dB", g);
}

BM_TEST(compressor_static_curve) {
  Compressor c;
  c.prepare(kFs);
  CompressorParams p;
  p.on = true;
  p.thresholdDb = -18;
  p.ratio = 4;
  p.kneeDb = 0;
  p.attackMs = 1;
  p.releaseMs = 50;
  c.setParams(p);
  auto x = sine(1000.0f, dbToLin(-6.0f), 48000);
  runBlocks(c, x);
  const double outPk = db(peak(x.data() + 24000, 24000));
  // 12 dB over threshold at 4:1 -> 9 dB reduction -> -15 dBFS.
  BM_CHECK(std::fabs(outPk + 15.0) < 0.6, "out peak %.2f dBFS (want -15)", outPk);
  BM_CHECK(std::fabs(Compressor::gainReductionDb(-6, -18, 4, 0) - 9.0f) < 1e-4, "curve");
  BM_CHECK(Compressor::gainReductionDb(-30, -18, 4, 6) == 0.0f, "below knee");
}

BM_TEST(limiter_never_exceeds_ceiling) {
  Limiter lim;
  lim.prepare(kFs);
  lim.setParams({true, -1.0f, 60.0f});
  auto x = noise(0.6f, 96000, 7);  // peaks around +8 dBFS
  for (int i = 1000; i < 96000; i += 4801) x[i] = 4.0f;  // +12 dB spikes
  auto r = x;
  for (size_t i = 0; i < x.size(); i += 128) lim.process(x.data() + i, r.data() + i, 128);
  const float ceil = dbToLin(-1.0f);
  BM_CHECK(peak(x.data(), 96000) <= ceil + 1e-6f, "peak %.6f > %.6f", peak(x.data(), 96000), ceil);
  BM_CHECK(peak(r.data(), 96000) <= ceil + 1e-6f, "right peak %.6f", peak(r.data(), 96000));
}

BM_TEST(limiter_transparent_below_ceiling) {
  Limiter lim;
  lim.prepare(kFs);
  lim.setParams({true, -1.0f, 60.0f});
  auto x = sine(440.0f, 0.1f, 9600);
  auto ref = x;
  runBlocks(lim, x);
  const int d = lim.latencySamples();
  double err = 0;
  for (int i = d; i < 9600; ++i) err = std::max(err, double(std::fabs(x[i] - ref[i - d])));
  BM_CHECK(err < 1e-6, "max deviation %.2e (latency %d)", err, d);
}

BM_TEST(gate_closes_on_noise_opens_on_voice) {
  Gate g;
  g.prepare(kFs);
  GateParams p;
  p.on = true;
  p.thresholdDb = -45;
  p.rangeDb = -80;
  g.setParams(p);
  auto quiet = noise(dbToLin(-70.0f), 48000, 3);
  const double in = rms(quiet.data() + 24000, 24000);
  runBlocks(g, quiet);
  const double att = db(rms(quiet.data() + 24000, 24000) / in);
  BM_CHECK(att < -60.0, "noise attenuated only %.1f dB", att);
  auto tone = sine(300.0f, dbToLin(-20.0f), 48000);
  runBlocks(g, tone);
  const double pass = db(rms(tone.data() + 24000, 24000) / (dbToLin(-20.0f) / std::sqrt(2.0)));
  BM_CHECK(std::fabs(pass) < 0.1, "open gain %.2f dB", pass);
  BM_CHECK(g.isOpen(), "gate should be open");
}

BM_TEST(expander_curve) {
  BM_CHECK(Expander::attenuationDb(-30, -45, 2, 0, -30) == 0.0f, "above threshold");
  BM_CHECK(std::fabs(Expander::attenuationDb(-55, -45, 2, 0, -30) - 10.0f) < 1e-4, "10 below at 2:1");
  BM_CHECK(std::fabs(Expander::attenuationDb(-120, -45, 4, 0, -30) - 30.0f) < 1e-4, "range cap");
}

BM_TEST(deesser_targets_sibilance_only) {
  DeEsserParams p;
  p.on = true;
  p.freq = 7000;
  p.thresholdDb = -30;
  p.ratio = 6;
  p.maxReductionDb = 12;
  DeEsser a;
  a.prepare(kFs);
  a.setParams(p);
  auto s = sine(7000.0f, dbToLin(-10.0f), 48000);
  runBlocks(a, s);
  const double sRed = db(rms(s.data() + 24000, 24000) / (dbToLin(-10.0f) / std::sqrt(2.0)));
  BM_CHECK(sRed < -6.0, "7 kHz only %.2f dB", sRed);
  DeEsser b;
  b.prepare(kFs);
  b.setParams(p);
  auto v = sine(300.0f, dbToLin(-10.0f), 48000);
  runBlocks(b, v);
  const double vChg = db(rms(v.data() + 24000, 24000) / (dbToLin(-10.0f) / std::sqrt(2.0)));
  BM_CHECK(std::fabs(vChg) < 0.5, "300 Hz changed %.2f dB", vChg);
}

BM_TEST(agc_levels_quiet_voice) {
  Agc a;
  a.prepare(kFs);
  AgcParams p;
  p.on = true;
  p.targetDb = -20;
  a.setParams(p);
  auto x = sine(220.0f, dbToLin(-32.0f) * std::sqrt(2.0f), 48000 * 8);  // -32 dB RMS
  runBlocks(a, x);
  const double outRms = db(rms(x.data() + 48000 * 7, 48000));
  BM_CHECK(std::fabs(outRms + 20.0) < 1.0, "settled at %.2f dB RMS", outRms);
  // Below the freeze floor the gain must not climb.
  Agc b;
  b.prepare(kFs);
  b.setParams(p);
  auto room = noise(dbToLin(-65.0f), 48000 * 4, 9);
  runBlocks(b, room);
  BM_CHECK(std::fabs(b.gainDb()) < 0.01, "gain drifted to %.2f dB on room noise", b.gainDb());
}

BM_TEST(reverb_is_stable_and_decays) {
  Reverb rv;
  rv.prepare(kFs);
  ReverbParams p;
  p.on = true;
  p.size = 0.9f;
  p.mix = 1.0f;
  rv.setParams(p);
  std::vector<float> l(48000 * 8, 0.0f), r(l.size(), 0.0f);
  l[0] = r[0] = 1.0f;
  for (size_t i = 0; i < l.size(); i += 512) rv.process(l.data() + i, r.data() + i, 512);
  bool finite = true;
  for (float v : l) finite &= std::isfinite(v);
  BM_CHECK(finite, "NaN/inf in tail");
  const double early = rms(l.data() + 4800, 9600), late = rms(l.data() + 48000 * 7, 48000);
  BM_CHECK(early > 1e-4, "no reverb energy (%.2e)", early);
  BM_CHECK(db(late / early) < -60.0, "tail decayed only %.1f dB", db(late / early));
}

BM_TEST(denoise_alignment_is_exact) {
  // With 0 dB "reduction" the wrapper blends 100 % of the aligned dry signal
  // back in, so the output must be the input delayed by exactly kLatency.
  Denoiser d;
  d.prepare(kFs);
  BM_CHECK(d.available(), "RNNoise unavailable");
  d.setParams({true, 0.0f, 0.0f});
  auto x = noise(0.1f, 48000, 11);
  auto ref = x;
  for (size_t i = 0; i < x.size(); i += 333) {  // odd block size on purpose
    const int n = int(std::min<size_t>(333, x.size() - i));
    d.process(x.data() + i, nullptr, n);
  }
  const int L = Denoiser::kLatency;
  double err = 0;
  for (int i = L; i < 48000; ++i) err = std::max(err, double(std::fabs(x[i] - ref[i - L])));
  BM_CHECK(err < 1e-6, "max error %.2e", err);
  BM_CHECK(d.latencySamples() == 1440, "latency %d", d.latencySamples());
}

BM_TEST(denoise_dual_mono_matches_two_networks) {
  // A mono mic arrives as two identical channels and the denoiser then runs
  // one network for both. Its output must stay bit-for-bit what two separate
  // networks give, also after the channels start to differ (state handover)
  // and when they match again.
  const int n = 48000 * 4;
  auto a = noise(dbToLin(-26.0f), n, 21), b = noise(dbToLin(-26.0f), n, 22);
  auto v = sine(220.0f, 0.2f, n);
  std::vector<float> l(n), r(n);
  for (int i = 0; i < n; ++i) {
    l[i] = a[i] + v[i];
    r[i] = (i >= 72000 && i < 144000) ? b[i] + 0.5f * v[i] : l[i];  // differ 1.5 s .. 3 s
  }
  Denoiser st, ml, mr;
  for (Denoiser* d : {&st, &ml, &mr}) {
    d->prepare(kFs);
    d->setParams({true, 30.0f, 0.0f});
  }
  auto sl = l, sr = r, ol = l, orr = r;
  for (int i = 0; i < n; i += 317) {
    const int k = std::min(317, n - i);
    st.process(sl.data() + i, sr.data() + i, k);
    ml.process(ol.data() + i, nullptr, k);
    mr.process(orr.data() + i, nullptr, k);
  }
  int diff = 0;
  for (int i = 0; i < n; ++i) diff += (sl[i] != ol[i]) + (sr[i] != orr[i]);
  BM_CHECK(diff == 0, "%d samples differ from two separate networks", diff);

  // With the voice gate on, identical channels must give exactly the mono result on both.
  Denoiser g2, g1;
  g2.prepare(kFs); g1.prepare(kFs);
  g2.setParams({true, 30.0f, 0.6f}); g1.setParams({true, 30.0f, 0.6f});
  auto gl = l, gr = l, gm = l;
  for (int i = 0; i < n; i += 500) {
    const int k = std::min(500, n - i);
    g2.process(gl.data() + i, gr.data() + i, k);
    g1.process(gm.data() + i, nullptr, k);
  }
  int gd = 0;
  for (int i = 0; i < n; ++i) gd += (gl[i] != gm[i]) + (gr[i] != gm[i]);
  BM_CHECK(gd == 0, "%d gated samples differ", gd);
}

BM_TEST(denoise_suppresses_stationary_noise) {
  Denoiser d;
  d.prepare(kFs);
  d.setParams({true, 40.0f, 0.0f});
  auto x = noise(dbToLin(-30.0f), 48000 * 4, 5);
  const double in = rms(x.data() + 96000, 96000);
  runBlocks(d, x);
  const double red = db(rms(x.data() + 96000, 96000) / in);
  BM_CHECK(red < -15.0, "white noise reduced only %.1f dB", red);
}

BM_TEST(denoise_bypassed_at_44k1) {
  Denoiser d;
  d.prepare(44100.0f);
  d.setParams({true, 30.0f, 0.0f});
  BM_CHECK(!d.available(), "should report unavailable");
  auto x = sine(440.0f, 0.3f, 4410), ref = x;
  runBlocks(d, x);
  BM_CHECK(x == ref, "must pass audio through untouched");
}

BM_TEST(chain_order_sanitize_and_latency) {
  ChainOrder bad{};
  bad.fill(Module::Gate);
  const auto o = sanitizeOrder(bad);
  bool seen[kModuleCount] = {};
  for (auto m : o) seen[int(m)] = true;
  bool all = true;
  for (bool s : seen) all &= s;
  BM_CHECK(all && o[0] == Module::Gate, "not a permutation starting with gate");
  Module m;
  BM_CHECK(moduleFromId("deesser", m) && m == Module::DeEsser, "id lookup");

  VoiceChain c;
  c.prepare(kFs);
  ChainParams p;
  p.denoise.on = true;
  p.limiter.on = true;
  p.gate.on = true;
  c.setParams(p);
  BM_CHECK(c.latencySamples() == 1440 + 72 + 144, "chain latency %d", c.latencySamples());
}

BM_TEST(full_voice_chain_is_finite_and_bounded) {
  VoiceChain c;
  c.prepare(kFs);
  ChainParams p;
  p.highPass.on = p.denoise.on = p.gate.on = p.expander.on = p.agc.on = p.eq.on = true;
  p.deEsser.on = p.compressor.on = p.reverb.on = p.limiter.on = true;
  p.eq.band[3].gainDb = 4;
  c.setParams(p);
  auto l = noise(0.3f, 48000 * 3, 2), r = noise(0.3f, 48000 * 3, 3);
  for (size_t i = 0; i < l.size(); i += 64) c.process(l.data() + i, r.data() + i, 64);
  bool finite = true;
  for (size_t i = 0; i < l.size(); ++i) finite &= std::isfinite(l[i]) && std::isfinite(r[i]);
  BM_CHECK(finite, "non-finite output");
  BM_CHECK(peak(l.data(), int(l.size())) <= dbToLin(-1.0f) + 1e-6f, "limiter last in chain");
}

int main() { return bmtest::runAll(); }
