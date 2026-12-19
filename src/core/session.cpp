// SPDX-License-Identifier: GPL-3.0-or-later
#include "session.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <fcntl.h>
#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;
using nlohmann::json;

namespace bm {

namespace dsp_json {
using namespace bm::dsp;

template <typename T>
void opt(const json& j, const char* key, T& v) {
  auto it = j.find(key);
  if (it == j.end() || it->is_null()) return;
  try {
    v = it->get<T>();
  } catch (const json::exception&) {
    // keep default on type mismatch
  }
}

// One macro per struct keeps load and save in lock-step.
#define BM_FIELDS_HP(X) X(on) X(freq)
#define BM_FIELDS_DN(X) X(on) X(reductionDb) X(vadThreshold)
#define BM_FIELDS_GATE(X) X(on) X(thresholdDb) X(hysteresisDb) X(rangeDb) X(attackMs) X(holdMs) X(releaseMs) X(lookaheadMs)
#define BM_FIELDS_EXP(X) X(on) X(thresholdDb) X(ratio) X(kneeDb) X(rangeDb) X(attackMs) X(releaseMs)
#define BM_FIELDS_AGC(X) X(on) X(targetDb) X(maxGainDb) X(minGainDb) X(freezeBelowDb) X(attackMs) X(releaseMs)
#define BM_FIELDS_DS(X) X(on) X(freq) X(thresholdDb) X(ratio) X(maxReductionDb)
#define BM_FIELDS_COMP(X) X(on) X(thresholdDb) X(ratio) X(attackMs) X(releaseMs) X(kneeDb) X(makeupDb)
#define BM_FIELDS_REV(X) X(on) X(size) X(damping) X(width) X(mix) X(predelayMs)
#define BM_FIELDS_LIM(X) X(on) X(ceilingDb) X(releaseMs)

#define BM_SAVE(f) j[#f] = p.f;
#define BM_LOAD(f) opt(j, #f, p.f);
#define BM_DEFINE(Type, FIELDS)                       \
  json save(const Type& p) {                          \
    json j;                                           \
    FIELDS(BM_SAVE)                                   \
    return j;                                         \
  }                                                   \
  void load(const json& j, Type& p) {                 \
    if (!j.is_object()) return;                       \
    FIELDS(BM_LOAD)                                   \
  }

BM_DEFINE(HighPassParams, BM_FIELDS_HP)
BM_DEFINE(DenoiseParams, BM_FIELDS_DN)
BM_DEFINE(GateParams, BM_FIELDS_GATE)
BM_DEFINE(ExpanderParams, BM_FIELDS_EXP)
BM_DEFINE(AgcParams, BM_FIELDS_AGC)
BM_DEFINE(DeEsserParams, BM_FIELDS_DS)
BM_DEFINE(CompressorParams, BM_FIELDS_COMP)
BM_DEFINE(ReverbParams, BM_FIELDS_REV)
BM_DEFINE(LimiterParams, BM_FIELDS_LIM)

json save(const EqParams& p) {
  json j;
  j["on"] = p.on;
  json bands = json::array();
  for (const auto& b : p.band) bands.push_back({{"freq", b.freq}, {"gainDb", b.gainDb}, {"q", b.q}});
  j["bands"] = bands;
  return j;
}
void load(const json& j, EqParams& p) {
  if (!j.is_object()) return;
  opt(j, "on", p.on);
  auto it = j.find("bands");
  if (it == j.end() || !it->is_array()) return;
  for (size_t i = 0; i < std::min(it->size(), p.band.size()); ++i) {
    opt((*it)[i], "freq", p.band[i].freq);
    opt((*it)[i], "gainDb", p.band[i].gainDb);
    opt((*it)[i], "q", p.band[i].q);
  }
}

json save(const ChainParams& c) {
  json j;
  json order = json::array();
  for (Module m : c.order) order.push_back(moduleId(m));
  j["order"] = order;
  j["highpass"] = save(c.highPass);
  j["denoise"] = save(c.denoise);
  j["gate"] = save(c.gate);
  j["expander"] = save(c.expander);
  j["agc"] = save(c.agc);
  j["eq"] = save(c.eq);
  j["deesser"] = save(c.deEsser);
  j["compressor"] = save(c.compressor);
  j["reverb"] = save(c.reverb);
  j["limiter"] = save(c.limiter);
  return j;
}
void load(const json& j, ChainParams& c) {
  if (!j.is_object()) return;
  if (auto it = j.find("order"); it != j.end() && it->is_array()) {
    ChainOrder o{};
    int k = 0;
    for (const auto& e : *it) {
      Module m;
      if (k < kModuleCount && e.is_string() && moduleFromId(e.get<std::string>().c_str(), m)) o[k++] = m;
    }
    for (; k < kModuleCount; ++k) o[k] = Module::Count;  // filled in by sanitize
    c.order = sanitizeOrder(o);
  }
  if (j.contains("highpass")) load(j["highpass"], c.highPass);
  if (j.contains("denoise")) load(j["denoise"], c.denoise);
  if (j.contains("gate")) load(j["gate"], c.gate);
  if (j.contains("expander")) load(j["expander"], c.expander);
  if (j.contains("agc")) load(j["agc"], c.agc);
  if (j.contains("eq")) load(j["eq"], c.eq);
  if (j.contains("deesser")) load(j["deesser"], c.deEsser);
  if (j.contains("compressor")) load(j["compressor"], c.compressor);
  if (j.contains("reverb")) load(j["reverb"], c.reverb);
  if (j.contains("limiter")) load(j["limiter"], c.limiter);
}
}  // namespace dsp_json

namespace {
using dsp_json::opt;

std::string envOr(const char* name, const std::string& fallback) {
  const char* v = std::getenv(name);
  return (v && *v) ? std::string(v) : fallback;
}

std::string routeToString(RouteMask r, const Layout& l) {
  std::string s;
  for (int b = 0; b < l.buses(); ++b) {
    if (!((r >> b) & 1u)) continue;
    if (!s.empty()) s += ',';
    s += b < l.aBuses ? "A" + std::to_string(b + 1) : "B" + std::to_string(b - l.aBuses + 1);
  }
  return s;
}

RouteMask routeFromString(const std::string& s, const Layout& l) {
  RouteMask r = 0;
  std::stringstream ss(s);
  std::string tok;
  while (std::getline(ss, tok, ',')) {
    if (tok.size() < 2) continue;
    const int n = std::atoi(tok.c_str() + 1) - 1;
    if (tok[0] == 'A' && n >= 0 && n < l.aBuses) r |= static_cast<RouteMask>(1u << aBusIndex(l, n));
    if (tok[0] == 'B' && n >= 0 && n < l.bBuses) r |= static_cast<RouteMask>(1u << bBusIndex(l, n));
  }
  return r;
}

const char* kDefaultVirtualLabels[kMaxVirtualInputs] = {"Desktop", "Music", "Voice Chat"};
const char* kDefaultBLabels[kMaxBBuses] = {"Stream Mic", "Microphone", "Stream Desktop"};
}  // namespace

Session defaultSessionFor(const Layout& layout) {
  Session s;
  s.layout = layout;
  s.layout.clamp();
  const Layout& l = s.layout;
  s.params = defaultParams(l);
  for (int h = 0; h < l.hwInputs; ++h) s.strips[h].label = h == 0 ? "Microphone" : "Input " + std::to_string(h + 1);
  s.strips[0].target = "@default";
  for (int v = 0; v < l.virtualInputs; ++v) s.strips[l.hwInputs + v].label = kDefaultVirtualLabels[v];
  for (int a = 0; a < l.aBuses; ++a) s.buses[a].label = a == 0 ? "Headphones" : "Output A" + std::to_string(a + 1);
  s.buses[0].target = "@default";
  for (int b = 0; b < l.bBuses; ++b) s.buses[l.aBuses + b].label = kDefaultBLabels[b];
  return s;
}

Session defaultSession() { return defaultSessionFor(Layout{}); }

std::string sessionToJson(const Session& s) {
  const Layout& l = s.layout;
  json j;
  j["format"] = "bunnymix-session";
  j["version"] = s.version;
  j["layout"] = {{"hwInputs", l.hwInputs}, {"virtualInputs", l.virtualInputs}, {"aBuses", l.aBuses}, {"bBuses", l.bBuses}};
  j["engine"] = {{"quantum", s.quantum},
                 {"lastRealDefaultSink", s.lastRealDefaultSink},
                 {"lastRealDefaultSource", s.lastRealDefaultSource}};
  j["ui"] = {{"selectedStrip", s.selectedStrip}, {"welcomeSeen", s.welcomeSeen},
             {"micView", s.micView}, {"micProcessed", s.micProcessed}, {"prefs", s.prefs}};
  json strips = json::array();
  for (int i = 0; i < l.strips(); ++i) {
    const auto& p = s.params.strip[i];
    strips.push_back({{"kind", i < l.hwInputs ? "hardware" : "virtual"},
                      {"label", s.strips[i].label},
                      {"target", s.strips[i].target},
                      {"gainDb", p.gainDb},
                      {"balance", p.balance},
                      {"mute", p.mute},
                      {"solo", p.solo},
                      {"mono", p.mono},
                      {"route", routeToString(p.route, l)},
                      {"chain", dsp_json::save(p.chain)}});
  }
  j["strips"] = strips;
  json buses = json::array();
  for (int b = 0; b < l.buses(); ++b) {
    const auto& p = s.params.bus[b];
    buses.push_back({{"name", b < l.aBuses ? "A" + std::to_string(b + 1) : "B" + std::to_string(b - l.aBuses + 1)},
                     {"label", s.buses[b].label},
                     {"target", s.buses[b].target},
                     {"gainDb", p.gainDb},
                     {"mute", p.mute},
                     {"mono", p.mono},
                     {"eq", dsp_json::save(p.eq)},
                     {"limiter", dsp_json::save(p.limiter)}});
  }
  j["buses"] = buses;
  return j.dump(2);
}

bool sessionFromJson(const std::string& text, Session& out, std::string* error) {
  out = defaultSession();
  json j;
  try {
    j = json::parse(text);
  } catch (const json::exception& e) {
    if (error) *error = e.what();
    return false;
  }
  if (!j.is_object()) {
    if (error) *error = "not a JSON object";
    return false;
  }
  Session s = defaultSession();
  if (auto it = j.find("layout"); it != j.end() && it->is_object()) {
    opt(*it, "hwInputs", s.layout.hwInputs);
    opt(*it, "virtualInputs", s.layout.virtualInputs);
    opt(*it, "aBuses", s.layout.aBuses);
    opt(*it, "bBuses", s.layout.bBuses);
    s.layout.clamp();
    // Layout-appropriate defaults first; the file's values override them.
    s = defaultSessionFor(s.layout);
  }
  opt(j, "version", s.version);
  if (auto it = j.find("engine"); it != j.end() && it->is_object()) {
    opt(*it, "quantum", s.quantum);
    opt(*it, "lastRealDefaultSink", s.lastRealDefaultSink);
    opt(*it, "lastRealDefaultSource", s.lastRealDefaultSource);
  }
  s.quantum = std::clamp(s.quantum, 32, 4096);
  if (auto it = j.find("ui"); it != j.end()) {
    opt(*it, "selectedStrip", s.selectedStrip);
    opt(*it, "welcomeSeen", s.welcomeSeen);
    opt(*it, "micView", s.micView);
    opt(*it, "micProcessed", s.micProcessed);
    if (s.micView != "wave" && s.micView != "spectrum") s.micView = "wave";
    if (auto p = it->find("prefs"); p != it->end() && p->is_object())
      for (auto e = p->begin(); e != p->end(); ++e)
        if (e.value().is_string() && e.key().size() < 64 && e.value().get<std::string>().size() < 256)
          s.prefs[e.key()] = e.value().get<std::string>();
  }
  const Layout& l = s.layout;
  if (auto it = j.find("strips"); it != j.end() && it->is_array()) {
    for (size_t i = 0; i < std::min<size_t>(it->size(), l.strips()); ++i) {
      const json& e = (*it)[i];
      auto& p = s.params.strip[i];
      opt(e, "label", s.strips[i].label);
      opt(e, "target", s.strips[i].target);
      opt(e, "gainDb", p.gainDb);
      opt(e, "balance", p.balance);
      opt(e, "mute", p.mute);
      opt(e, "solo", p.solo);
      opt(e, "mono", p.mono);
      std::string route;
      if (e.contains("route")) {
        opt(e, "route", route);
        p.route = routeFromString(route, l);
      }
      if (e.contains("chain")) dsp_json::load(e["chain"], p.chain);
      p.gainDb = std::clamp(p.gainDb, -60.0f, 12.0f);
      p.balance = std::clamp(p.balance, -1.0f, 1.0f);
    }
  }
  if (auto it = j.find("buses"); it != j.end() && it->is_array()) {
    for (size_t b = 0; b < std::min<size_t>(it->size(), l.buses()); ++b) {
      const json& e = (*it)[b];
      auto& p = s.params.bus[b];
      opt(e, "label", s.buses[b].label);
      opt(e, "target", s.buses[b].target);
      opt(e, "gainDb", p.gainDb);
      opt(e, "mute", p.mute);
      opt(e, "mono", p.mono);
      if (e.contains("eq")) dsp_json::load(e["eq"], p.eq);
      if (e.contains("limiter")) dsp_json::load(e["limiter"], p.limiter);
      p.gainDb = std::clamp(p.gainDb, -60.0f, 12.0f);
    }
  }
  s.selectedStrip = std::clamp(s.selectedStrip, 0, l.strips() - 1);
  out = s;
  return true;
}

namespace {
std::string configBase() {
  const std::string home = envOr("HOME", ".");
  return envOr("XDG_CONFIG_HOME", home + "/.config");
}

/// Writes all of `data` to `fd`; false on error.
bool writeAll(int fd, const std::string& data) {
  const char* p = data.data();
  size_t left = data.size();
  while (left > 0) {
    const ssize_t w = ::write(fd, p, left);
    if (w < 0) {
      if (errno == EINTR) continue;
      return false;
    }
    p += w;
    left -= static_cast<size_t>(w);
  }
  return true;
}
}  // namespace

std::string configDir() { return configBase() + "/bunnymix"; }

bool migrateLegacyConfigDir(std::string* from) {
  const fs::path legacy = fs::path(configBase()) / "dummymix";
  const fs::path current = configDir();
  std::error_code ec;
  if (fs::exists(current, ec) || !fs::is_directory(legacy, ec)) return false;
  fs::copy(legacy, current, fs::copy_options::recursive, ec);
  if (ec) return false;
  if (from) *from = legacy.string();
  return true;
}
std::string statePath() { return configDir() + "/state.json"; }
std::string profilesDir() { return configDir() + "/profiles"; }

bool saveSessionFile(const Session& s, const std::string& path, std::string* error) {
  std::error_code ec;
  fs::create_directories(fs::path(path).parent_path(), ec);
  // Write, fsync, rename, fsync the directory: after a crash or power cut
  // the file is either the old version or the new one, never empty or torn
  // (btrfs and ext4 may otherwise commit the rename before the data).
  const std::string tmp = path + ".tmp";
  const int fd = ::open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0644);
  if (fd < 0) {
    if (error) *error = "cannot write " + tmp;
    return false;
  }
  const bool ok = writeAll(fd, sessionToJson(s) + '\n') && ::fsync(fd) == 0;
  ::close(fd);
  if (!ok) {
    if (error) *error = "write failed: " + tmp;
    fs::remove(tmp, ec);
    return false;
  }
  fs::rename(tmp, path, ec);
  if (ec) {
    if (error) *error = ec.message();
    return false;
  }
  const std::string dir = fs::path(path).parent_path().string();
  if (const int dfd = ::open(dir.empty() ? "." : dir.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC); dfd >= 0) {
    ::fsync(dfd);
    ::close(dfd);
  }
  return true;
}

bool loadSessionFile(const std::string& path, Session& out, std::string* error) {
  std::ifstream f(path);
  if (!f) {
    if (error) *error = "cannot open " + path;
    out = defaultSession();
    return false;
  }
  std::stringstream ss;
  ss << f.rdbuf();
  return sessionFromJson(ss.str(), out, error);
}

std::string sanitizeProfileName(const std::string& name) {
  std::string out;
  for (char c : name) {
    if (std::isalnum(static_cast<unsigned char>(c)) || c == ' ' || c == '-' || c == '_') out += c;
  }
  while (!out.empty() && out.back() == ' ') out.pop_back();
  while (!out.empty() && out.front() == ' ') out.erase(out.begin());
  return out.substr(0, 64);
}

std::vector<std::string> listProfiles() {
  std::vector<std::string> names;
  std::error_code ec;
  for (const auto& e : fs::directory_iterator(profilesDir(), ec)) {
    if (e.is_regular_file() && e.path().extension() == ".json") names.push_back(e.path().stem().string());
  }
  std::sort(names.begin(), names.end());
  return names;
}

bool saveProfile(const Session& s, const std::string& name, std::string* error) {
  const std::string n = sanitizeProfileName(name);
  if (n.empty()) {
    if (error) *error = "empty profile name";
    return false;
  }
  return saveSessionFile(s, profilesDir() + "/" + n + ".json", error);
}

bool loadProfile(const std::string& name, Session& out, std::string* error) {
  const std::string n = sanitizeProfileName(name);
  return loadSessionFile(profilesDir() + "/" + n + ".json", out, error);
}

bool deleteProfile(const std::string& name) {
  const std::string n = sanitizeProfileName(name);
  if (n.empty()) return false;
  std::error_code ec;
  return fs::remove(profilesDir() + "/" + n + ".json", ec);
}

json chainToJson(const dsp::ChainParams& c) { return dsp_json::save(c); }
void chainFromJson(const json& j, dsp::ChainParams& c) { dsp_json::load(j, c); }

std::string virtualInputNodeName(int v) { return "bunnymix.vin" + std::to_string(v + 1); }
std::string virtualMicNodeName(int b) { return "bunnymix.vmic" + std::to_string(b + 1); }

}  // namespace bm
