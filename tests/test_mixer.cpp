// SPDX-License-Identifier: GPL-3.0-or-later
// Mixer + session tests: routing, faders, mute/solo, ramps, chunking, JSON.
#include <cstdlib>
#include <filesystem>

#include "core/mixer.h"
#include "core/session.h"
#include "core/triple_buffer.h"
#include "test_util.h"

using namespace bm;
using namespace bmtest;

namespace {
constexpr float kFs = 48000.0f;

struct Rig {
  Layout layout;
  Mixer mixer;
  MixerParams params{};
  std::vector<std::vector<float>> in, out;
  std::vector<const float*> inPtr;
  std::vector<float*> outPtr;
  EngineMeters meters;

  explicit Rig(int n = 256) : layout(), mixer(layout, kFs) {
    in.assign(layout.strips() * 2, std::vector<float>(n, 0.0f));
    out.assign(layout.buses() * 2, std::vector<float>(n, 0.0f));
    for (auto& v : in) inPtr.push_back(v.data());
    for (auto& v : out) outPtr.push_back(v.data());
  }
  void run(int cycles, bool changed = true) {
    for (int c = 0; c < cycles; ++c) {
      mixer.process(params, changed, inPtr.data(), outPtr.data(), int(in[0].size()), &meters);
      changed = false;
    }
  }
  void setInput(int strip, float value) {
    for (auto& x : in[2 * strip]) x = value;
    for (auto& x : in[2 * strip + 1]) x = value;
  }
  float outAt(int bus, int ch, int i = 128) const { return out[2 * bus + ch][i]; }
};
}  // namespace

BM_TEST(routing_reaches_only_selected_buses) {
  Rig r;
  const int b1 = bBusIndex(r.layout, 0);
  r.params.strip[0].route = RouteMask(1u << b1);
  r.setInput(0, 0.25f);
  r.run(3);
  BM_CHECK(std::fabs(r.outAt(b1, 0) - 0.25f) < 1e-6f, "B1 L=%f", r.outAt(b1, 0));
  BM_CHECK(std::fabs(r.outAt(b1, 1) - 0.25f) < 1e-6f, "B1 R=%f", r.outAt(b1, 1));
  for (int b = 0; b < r.layout.buses(); ++b)
    if (b != b1) BM_CHECK(r.outAt(b, 0) == 0.0f, "bus %d leaked %f", b, r.outAt(b, 0));
}

BM_TEST(fader_balance_and_bus_gain) {
  Rig r;
  r.params.strip[3].route = 1;  // A1
  r.params.strip[3].gainDb = -6.0f;
  r.params.strip[3].balance = -1.0f;  // hard left
  r.params.bus[0].gainDb = -6.0f;
  r.setInput(3, 1.0f);
  r.run(3);
  const float want = dsp::dbToLin(-12.0f);
  BM_CHECK(std::fabs(r.outAt(0, 0) - want) < 1e-5f, "L=%f want %f", r.outAt(0, 0), want);
  BM_CHECK(std::fabs(r.outAt(0, 1)) < 1e-7f, "R should be silent, got %f", r.outAt(0, 1));
}

BM_TEST(mute_and_solo) {
  Rig r;
  r.params.strip[3].route = 1;
  r.params.strip[4].route = 1;
  r.setInput(3, 0.1f);
  r.setInput(4, 0.2f);
  r.run(2);
  BM_CHECK(std::fabs(r.outAt(0, 0) - 0.3f) < 1e-6f, "sum=%f", r.outAt(0, 0));
  r.params.strip[4].solo = true;
  r.run(2);
  BM_CHECK(std::fabs(r.outAt(0, 0) - 0.2f) < 1e-6f, "solo=%f", r.outAt(0, 0));
  r.params.strip[4].mute = true;
  r.run(2);
  BM_CHECK(std::fabs(r.outAt(0, 0)) < 1e-7f, "muted solo strip=%f", r.outAt(0, 0));
  r.params.strip[4] = {};
  r.params.strip[4].route = 1;
  r.params.bus[0].mute = true;
  r.run(2);
  BM_CHECK(r.outAt(0, 0) == 0.0f, "muted bus=%f", r.outAt(0, 0));
}

BM_TEST(mono_strip_sums_channels) {
  Rig r;
  r.params.strip[1].mono = true;
  r.params.strip[1].route = 1;
  for (auto& x : r.in[2]) x = 0.4f;  // left only
  r.run(2);
  BM_CHECK(std::fabs(r.outAt(0, 0) - 0.2f) < 1e-6f && std::fabs(r.outAt(0, 1) - 0.2f) < 1e-6f, "L=%f R=%f",
           r.outAt(0, 0), r.outAt(0, 1));
}

BM_TEST(route_toggle_is_ramped_not_clicked) {
  Rig r;
  r.setInput(3, 0.5f);
  r.run(1);
  r.params.strip[3].route = 1;
  r.run(1);
  float maxStep = 0.0f;
  for (int i = 1; i < 256; ++i) maxStep = std::max(maxStep, std::fabs(r.out[0][i] - r.out[0][i - 1]));
  BM_CHECK(maxStep < 0.01f, "step %.4f (click)", maxStep);
  BM_CHECK(r.out[0][0] < 0.01f && std::fabs(r.out[0][255] - 0.5f) < 0.01f, "ramp ends wrong");
}

BM_TEST(long_quantum_equals_short_blocks) {
  // A 3000-sample cycle (chunked internally) must equal 3000 samples fed as
  // small cycles, with the full voice chain running.
  auto make = [](Rig& r) {
    r.params.strip[0] = defaultParams(r.layout).strip[0];
    r.params.strip[0].route = 1;
  };
  Rig big(3000), small(100);
  make(big);
  make(small);
  // 3000 samples of silence first so fader/send ramps (one per cycle) settle
  // identically; then compare the signal part.
  big.run(1);
  for (int c = 0; c < 30; ++c) small.run(1, c == 0);
  auto sig = noise(0.2f, 3000, 4);
  for (int ch = 0; ch < 2; ++ch) big.in[ch] = sig;
  big.run(1, false);
  std::vector<float> got;
  for (int c = 0; c < 30; ++c) {
    for (int ch = 0; ch < 2; ++ch) std::copy(sig.begin() + c * 100, sig.begin() + c * 100 + 100, small.in[ch].begin());
    small.run(1, false);
    got.insert(got.end(), small.out[0].begin(), small.out[0].end());
  }
  double err = 0;
  for (int i = 0; i < 3000; ++i) err = std::max(err, double(std::fabs(got[i] - big.out[0][i])));
  BM_CHECK(err < 1e-5, "max diff %.2e", err);
}

BM_TEST(bus_limiter_catches_summed_strips) {
  Rig r;
  for (int s = 3; s < 6; ++s) {
    r.params.strip[s].route = 1;
    r.setInput(s, 0.9f);
  }
  r.params.bus[0].limiter = {true, -1.0f, 50.0f};
  r.run(20);
  BM_CHECK(peak(r.out[0].data(), 256) <= dsp::dbToLin(-1.0f) + 1e-6f, "peak %f", peak(r.out[0].data(), 256));
}

BM_TEST(meters_report_peaks) {
  Rig r;
  r.params.strip[3].route = 1;
  r.setInput(3, 0.5f);
  r.run(3);
  BM_CHECK(std::fabs(r.meters.strip[3].in.take() - 0.5f) < 1e-6f, "input meter");
  BM_CHECK(std::fabs(r.meters.bus[0].out[0].take() - 0.5f) < 1e-6f, "bus meter");
  BM_CHECK(r.meters.bus[0].out[0].take() == 0.0f, "take() must clear");
}

BM_TEST(triple_buffer_delivers_latest) {
  TripleBuffer<int> tb(0);
  bool changed = false;
  BM_CHECK(tb.read(&changed) == 0 && !changed, "initial");
  tb.write(1);
  tb.write(2);
  BM_CHECK(tb.read(&changed) == 2 && changed, "latest wins");
  BM_CHECK(tb.read(&changed) == 2 && !changed, "stable");
}

BM_TEST(session_json_roundtrip) {
  Session s = defaultSession();
  s.params.strip[0].chain.gate.on = true;
  s.params.strip[0].chain.gate.thresholdDb = -41.5f;
  s.params.strip[0].chain.order[0] = dsp::Module::Gate;
  s.params.strip[0].chain.order = dsp::sanitizeOrder(s.params.strip[0].chain.order);
  s.params.strip[2].gainDb = -7.25f;
  s.params.bus[1].eq.band[2].gainDb = 3.5f;
  s.strips[0].target = "alsa_input.usb-Blue_Yeti-00.analog-stereo";
  const std::string j = sessionToJson(s);
  Session t;
  std::string err;
  BM_CHECK(sessionFromJson(j, t, &err), "parse failed: %s", err.c_str());
  BM_CHECK(t.params == s.params, "params differ after round trip");
  BM_CHECK(t.strips[0].target == s.strips[0].target, "target");
  BM_CHECK(t.buses[0].label == "Headphones", "label '%s'", t.buses[0].label.c_str());
}

BM_TEST(session_json_is_forgiving) {
  Session t;
  BM_CHECK(!sessionFromJson("{not json", t), "garbage must fail");
  BM_CHECK(sessionFromJson(R"({"strips":[{"gainDb":"loud","route":"A1,B9,Z","chain":{"order":["limiter","bogus"]}}]})", t),
           "partial file must load");
  BM_CHECK(t.params.strip[0].gainDb == 0.0f, "bad type keeps default");
  BM_CHECK(t.params.strip[0].route == 1, "route parse %d", t.params.strip[0].route);
  BM_CHECK(t.params.strip[0].chain.order[0] == dsp::Module::Limiter, "order head");
}

BM_TEST(profiles_save_list_load) {
  const auto dir = std::filesystem::temp_directory_path() / "bm_test_cfg";
  std::filesystem::remove_all(dir);
  setenv("XDG_CONFIG_HOME", dir.c_str(), 1);
  Session s = defaultSession();
  s.params.strip[1].gainDb = 4.0f;
  BM_CHECK(saveProfile(s, "Late Night/../stream"), "save");
  const auto names = listProfiles();
  BM_CHECK(names.size() == 1 && names[0] == "Late Nightstream", "sanitized name '%s'", names.empty() ? "" : names[0].c_str());
  Session t;
  BM_CHECK(loadProfile("Late Nightstream", t) && t.params.strip[1].gainDb == 4.0f, "load");
  BM_CHECK(deleteProfile("Late Nightstream") && listProfiles().empty(), "delete");
  std::filesystem::remove_all(dir);
}

int main() { return bmtest::runAll(); }
