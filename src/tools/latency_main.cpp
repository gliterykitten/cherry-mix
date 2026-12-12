// SPDX-License-Identifier: GPL-3.0-or-later
// bunnymix-latency — measures the real delay of an audio path in the PipeWire
// graph, sample-exactly.
//
// Two tiny filter nodes run in this process: "play" writes a deterministic,
// voice-like test signal, "rec" records. Both are driven by the same graph
// clock, so the signal written at clock position t is s(t), and the recording
// at clock position t is s(t - D) for the path delay D. D is found by
// cross-correlation, separately for several 1-second windows (they must agree:
// a disagreement means dropouts or drift).
//
// The test signal is a glottal-pulse train with random pitch jitter and two
// formants, in syllable-like bursts: voice-like enough that noise suppression
// and gates let it through, and aperiodic so the correlation has one peak.
//
// Examples (node names as in `pw-cli ls Node`):
//   bunnymix-latency --direct                              graph baseline
//   bunnymix-latency --to bunnymix.vin1 --from bunnymix.vmic1   app -> virtual mic
//   bunnymix-latency --to my_mic_node --from bunnymix.vmic1     mic -> virtual mic
#include <pipewire/filter.h>
#include <pipewire/pipewire.h>
#include <spa/utils/result.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace {

constexpr int kRate = 48000;
constexpr int kTable = kRate * 20;  // signal repeats every 20 s (far longer than any delay)
constexpr int kMaxLag = 12000;      // 250 ms
constexpr int kWindow = kRate;      // 1 s correlation windows

std::vector<float> makeSignal() {
  std::vector<float> s(kTable, 0.0f);
  uint32_t rng = 0x2545F491u;
  auto rnd = [&] {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return (rng & 0xFFFFFF) / float(0x1000000);
  };
  // Formant resonators (two-pole) excited by pulses at jittered intervals.
  struct Res { float a1, a2, g, y1 = 0, y2 = 0; };
  auto res = [](float f, float bw, float g) {
    const float r = std::exp(-float(M_PI) * bw / kRate);
    return Res{2 * r * std::cos(2 * float(M_PI) * f / kRate), -r * r, g};
  };
  Res f1 = res(650, 90, 0.5f), f2 = res(1150, 120, 0.35f), f3 = res(2600, 200, 0.15f);
  int next = 0;
  for (int t = 0; t < kTable; ++t) {
    float x = 0.0f;
    if (t >= next) {
      x = 1.0f;
      next = t + 280 + int(rnd() * 140);  // 120..170 Hz with jitter
    }
    float y = 0.0f;
    for (Res* r : {&f1, &f2, &f3}) {
      const float o = r->g * x + r->a1 * r->y1 + r->a2 * r->y2;
      r->y2 = r->y1;
      r->y1 = o;
      y += o;
    }
    // Syllables: 220 ms on, 90 ms off, smooth edges.
    const int ph = t % 14880;
    const float env = ph < 10560 ? std::sin(float(M_PI) * ph / 10560) : 0.0f;
    s[t] = 0.12f * y * std::sqrt(env);
  }
  return s;
}

struct App {
  pw_main_loop* loop = nullptr;
  pw_context* ctx = nullptr;
  pw_core* core = nullptr;
  pw_registry* registry = nullptr;
  spa_hook regListener{};
  pw_filter* play = nullptr;
  pw_filter* rec = nullptr;
  void* playPort = nullptr;
  void* recPort = nullptr;
  spa_hook playL{}, recL{};
  std::vector<float> sig;

  // recording (RT thread writes, main thread reads after stop)
  std::vector<float> recBuf;
  std::vector<uint64_t> recPos;  // clock position of each recorded cycle start
  std::atomic<size_t> recLen{0};
  std::atomic<int> quantum{0};
  std::atomic<int> rate{0};
  std::atomic<uint64_t> discont{0};
  uint64_t lastEnd = 0;
  bool haveLast = false;

  // graph mirror for linking
  struct Port { uint32_t node; std::string name; bool out; };
  std::map<uint32_t, std::string> nodes;
  std::map<uint32_t, Port> ports;
  std::string toNode, fromNode, fromPort;
  bool direct = false;
  bool linked = false;
  std::vector<pw_proxy*> links;
  double seconds = 6.0;
};

void onPlay(void* data, spa_io_position* pos) {
  auto* a = static_cast<App*>(data);
  const uint32_t n = pos->clock.duration;
  auto* out = static_cast<float*>(pw_filter_get_dsp_buffer(a->playPort, n));
  if (!out) return;
  const uint64_t t0 = pos->clock.position;
  for (uint32_t i = 0; i < n; ++i) out[i] = a->sig[(t0 + i) % kTable];
}

void onRec(void* data, spa_io_position* pos) {
  auto* a = static_cast<App*>(data);
  const uint32_t n = pos->clock.duration;
  a->quantum.store(int(n), std::memory_order_relaxed);
  a->rate.store(int(pos->clock.rate.denom), std::memory_order_relaxed);
  auto* in = static_cast<const float*>(pw_filter_get_dsp_buffer(a->recPort, n));
  if (!in || !a->linked) return;
  const uint64_t t0 = pos->clock.position;
  if (a->haveLast && t0 != a->lastEnd) a->discont.fetch_add(1, std::memory_order_relaxed);
  a->lastEnd = t0 + n;
  a->haveLast = true;
  size_t len = a->recLen.load(std::memory_order_relaxed);
  if (len + n > a->recBuf.size()) return;
  std::memcpy(a->recBuf.data() + len, in, n * sizeof(float));
  for (uint32_t i = 0; i < n; ++i) a->recPos[len + i] = t0 + i;
  a->recLen.store(len + n, std::memory_order_release);
}

uint32_t findPort(const App& a, const std::string& node, const std::vector<std::string>& names, bool out) {
  uint32_t nid = SPA_ID_INVALID;
  for (const auto& [id, nm] : a.nodes)
    if (nm == node) nid = id;
  if (nid == SPA_ID_INVALID) return SPA_ID_INVALID;
  for (const auto& want : names)
    for (const auto& [id, p] : a.ports)
      if (p.node == nid && p.out == out && p.name == want) return id;
  return SPA_ID_INVALID;
}

void link(App& a, uint32_t outPort, uint32_t inPort) {
  pw_properties* props = pw_properties_new(nullptr, nullptr);
  pw_properties_setf(props, PW_KEY_LINK_OUTPUT_PORT, "%u", outPort);
  pw_properties_setf(props, PW_KEY_LINK_INPUT_PORT, "%u", inPort);
  pw_properties_set(props, PW_KEY_OBJECT_LINGER, "false");
  auto* proxy = static_cast<pw_proxy*>(
      pw_core_create_object(a.core, "link-factory", PW_TYPE_INTERFACE_Link, PW_VERSION_LINK, &props->dict, 0));
  pw_properties_free(props);
  if (proxy) a.links.push_back(proxy);
}

void tryLink(App& a) {
  if (a.linked) return;
  const uint32_t myOut = findPort(a, "bunnymix-latency.play", {"out"}, true);
  const uint32_t myIn = findPort(a, "bunnymix-latency.rec", {"in"}, false);
  if (myOut == SPA_ID_INVALID || myIn == SPA_ID_INVALID) return;
  if (a.direct) {
    link(a, myOut, myIn);
    a.linked = true;
    return;
  }
  const uint32_t toL = findPort(a, a.toNode, {"playback_FL", "input_FL", "playback_MONO", "input_MONO"}, false);
  const uint32_t toR = findPort(a, a.toNode, {"playback_FR", "input_FR"}, false);
  std::vector<std::string> fromNames = {"capture_FL", "monitor_FL", "output_FL", "capture_MONO", "output_MONO"};
  if (!a.fromPort.empty()) fromNames = {a.fromPort};
  const uint32_t from = findPort(a, a.fromNode, fromNames, true);
  if (toL == SPA_ID_INVALID || from == SPA_ID_INVALID) return;
  link(a, myOut, toL);
  if (toR != SPA_ID_INVALID) link(a, myOut, toR);
  link(a, from, myIn);
  a.linked = true;
}

void onGlobal(void* data, uint32_t id, uint32_t, const char* type, uint32_t, const spa_dict* props) {
  auto* a = static_cast<App*>(data);
  if (!props) return;
  if (std::strcmp(type, PW_TYPE_INTERFACE_Node) == 0) {
    const char* n = spa_dict_lookup(props, PW_KEY_NODE_NAME);
    if (n) a->nodes[id] = n;
  } else if (std::strcmp(type, PW_TYPE_INTERFACE_Port) == 0) {
    const char* node = spa_dict_lookup(props, PW_KEY_NODE_ID);
    const char* name = spa_dict_lookup(props, PW_KEY_PORT_NAME);
    const char* dir = spa_dict_lookup(props, PW_KEY_PORT_DIRECTION);
    if (node && name && dir) a->ports[id] = {uint32_t(std::atoi(node)), name, std::strcmp(dir, "out") == 0};
  }
  tryLink(*a);
}

void onGlobalRemove(void* data, uint32_t id) {
  auto* a = static_cast<App*>(data);
  a->nodes.erase(id);
  a->ports.erase(id);
}

pw_filter* makeFilter(App& a, const char* name, pw_direction dir, const char* port, void** portOut, spa_hook* l,
                      void (*proc)(void*, spa_io_position*)) {
  static pw_filter_events evPlay{}, evRec{};
  pw_filter_events& ev = dir == PW_DIRECTION_OUTPUT ? evPlay : evRec;
  ev.version = PW_VERSION_FILTER_EVENTS;
  ev.process = proc;
  pw_properties* props = pw_properties_new(PW_KEY_MEDIA_TYPE, "Audio", PW_KEY_MEDIA_CATEGORY, "Filter",
                                           PW_KEY_MEDIA_ROLE, "DSP", PW_KEY_NODE_NAME, name,
                                           PW_KEY_NODE_ALWAYS_PROCESS, "true", PW_KEY_NODE_RATE, "1/48000",
                                           PW_KEY_NODE_AUTOCONNECT, "false", nullptr);
  pw_filter* f = pw_filter_new(a.core, name, props);
  pw_filter_add_listener(f, l, &ev, &a);
  *portOut = pw_filter_add_port(f, dir, PW_FILTER_PORT_FLAG_MAP_BUFFERS, 0,
                                pw_properties_new(PW_KEY_FORMAT_DSP, "32 bit float mono audio", PW_KEY_PORT_NAME,
                                                  port, nullptr),
                                nullptr, 0);
  pw_filter_connect(f, PW_FILTER_FLAG_RT_PROCESS, nullptr, 0);
  return f;
}

struct Result { int lag; double corr; };

Result correlate(const App& a, size_t start) {
  // r[k] = s(pos[k] - lag); find lag with the largest normalised correlation.
  double best = -1e30, rr = 0;
  int bestLag = -1;
  for (size_t k = start; k < start + kWindow; ++k) rr += double(a.recBuf[k]) * a.recBuf[k];
  for (int lag = 0; lag <= kMaxLag; ++lag) {
    double c = 0, ss = 0;
    for (size_t k = start; k < start + kWindow; ++k) {
      const float s = a.sig[(a.recPos[k] + kTable - lag) % kTable];
      c += double(a.recBuf[k]) * s;
      ss += double(s) * s;
    }
    const double nc = (rr > 0 && ss > 0) ? c / std::sqrt(rr * ss) : 0;
    if (nc > best) {
      best = nc;
      bestLag = lag;
    }
  }
  return {bestLag, best};
}

}  // namespace

int main(int argc, char** argv) {
  App a;
  for (int i = 1; i < argc; ++i) {
    std::string s = argv[i];
    auto next = [&] { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
    if (s == "--direct") a.direct = true;
    else if (s == "--to") a.toNode = next();
    else if (s == "--from") {
      a.fromNode = next();
      if (auto c = a.fromNode.find(':'); c != std::string::npos) {
        a.fromPort = a.fromNode.substr(c + 1);
        a.fromNode.resize(c);
      }
    } else if (s == "--seconds") a.seconds = std::max(4.0, std::atof(next().c_str()));
    else {
      std::fprintf(stderr,
                   "usage: bunnymix-latency (--direct | --to NODE --from NODE[:PORT]) [--seconds N]\n"
                   "  plays a voice-like test signal into NODE's input ports, records from the other\n"
                   "  node's output port, and prints the delay between them.\n");
      return s == "--help" || s == "-h" ? 0 : 2;
    }
  }
  if (!a.direct && (a.toNode.empty() || a.fromNode.empty())) {
    std::fprintf(stderr, "need --direct or both --to and --from (see --help)\n");
    return 2;
  }
  pw_init(&argc, &argv);
  a.sig = makeSignal();
  const size_t cap = size_t((a.seconds + 2) * kRate) + 8192;
  a.recBuf.assign(cap, 0.0f);
  a.recPos.assign(cap, 0);

  a.loop = pw_main_loop_new(nullptr);
  a.ctx = pw_context_new(pw_main_loop_get_loop(a.loop), nullptr, 0);
  a.core = pw_context_connect(a.ctx, nullptr, 0);
  if (!a.core) {
    std::fprintf(stderr, "cannot connect to PipeWire\n");
    return 1;
  }
  a.registry = pw_core_get_registry(a.core, PW_VERSION_REGISTRY, 0);
  static const pw_registry_events rev = [] {
    pw_registry_events e{};
    e.version = PW_VERSION_REGISTRY_EVENTS;
    e.global = onGlobal;
    e.global_remove = onGlobalRemove;
    return e;
  }();
  pw_registry_add_listener(a.registry, &a.regListener, &rev, &a);
  a.play = makeFilter(a, "bunnymix-latency.play", PW_DIRECTION_OUTPUT, "out", &a.playPort, &a.playL, onPlay);
  a.rec = makeFilter(a, "bunnymix-latency.rec", PW_DIRECTION_INPUT, "in", &a.recPort, &a.recL, onRec);

  // Run until enough audio is recorded (or give up).
  auto* timer = pw_loop_add_timer(
      pw_main_loop_get_loop(a.loop),
      [](void* data, uint64_t) {
        auto* a = static_cast<App*>(data);
        static int ticks = 0;
        ++ticks;
        if (a->recLen.load() >= size_t((a->seconds + 1) * kRate) || ticks > int(a->seconds * 10) + 100)
          pw_main_loop_quit(a->loop);
      },
      &a);
  timespec iv{0, 100 * 1000 * 1000};
  pw_loop_update_timer(pw_main_loop_get_loop(a.loop), timer, &iv, &iv, false);
  pw_main_loop_run(a.loop);

  pw_filter_disconnect(a.play);
  pw_filter_disconnect(a.rec);
  const size_t len = a.recLen.load();
  if (!a.linked || len < size_t(3 * kRate)) {
    std::fprintf(stderr, "no audio recorded (linked=%d, %zu samples). Are the node names right?\n", a.linked, len);
    return 1;
  }
  const int r = a.rate.load(), q = a.quantum.load();
  std::printf("graph: %d Hz, quantum %d (%.2f ms)\n", r, q, 1000.0 * q / r);
  std::vector<Result> res;
  for (size_t start = kRate; start + kWindow <= len; start += kWindow) res.push_back(correlate(a, start));
  int agree = 0;
  for (size_t i = 0; i < res.size(); ++i) {
    std::printf("window %zu: delay %d samples (%.2f ms), correlation %.3f\n", i + 1, res[i].lag,
                1000.0 * res[i].lag / r, res[i].corr);
    if (res[i].lag == res[0].lag) ++agree;
  }
  const bool ok = agree == int(res.size()) && res[0].corr > 0.3;
  std::printf("RESULT delay_samples=%d delay_ms=%.2f quantum=%d windows=%zu agree=%d discontinuities=%llu %s\n",
              res[0].lag, 1000.0 * res[0].lag / r, q, res.size(), agree,
              static_cast<unsigned long long>(a.discont.load()), ok ? "OK" : "UNRELIABLE");
  for (auto* p : a.links) pw_proxy_destroy(p);
  pw_filter_destroy(a.play);
  pw_filter_destroy(a.rec);
  pw_core_disconnect(a.core);
  pw_context_destroy(a.ctx);
  pw_main_loop_destroy(a.loop);
  pw_deinit();
  return ok ? 0 : 3;
}
