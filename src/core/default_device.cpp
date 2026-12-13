// SPDX-License-Identifier: GPL-3.0-or-later
#include "default_device.h"

#include <utility>

namespace bm {

bool isBunnyMixNodeName(const std::string& name) { return name.rfind("bunnymix.", 0) == 0; }

bool isDefaultCandidate(const DefaultCandidate& c, bool source) {
  if (isBunnyMixNodeName(c.name)) return false;
  return source ? c.mediaClass.rfind("Audio/Source", 0) == 0 : c.mediaClass == "Audio/Sink";
}

std::string pickDefaultDevice(const std::vector<DefaultCandidate>& nodes, const std::string& sessionDefault,
                              const std::string& lastRealDefault, bool source) {
  auto usable = [&](const std::string& name) {
    if (name.empty()) return false;
    for (const auto& c : nodes)
      if (c.name == name) return isDefaultCandidate(c, source);
    return false;
  };
  if (usable(sessionDefault)) return sessionDefault;
  if (usable(lastRealDefault)) return lastRealDefault;

  const DefaultCandidate* best = nullptr;
  auto rank = [&](const DefaultCandidate& c) {
    // Sources: real hardware before other applications' virtual sources.
    const int hw = (!source || c.mediaClass == "Audio/Source") ? 1 : 0;
    return std::pair<int, int>(hw, c.priority);
  };
  for (const auto& c : nodes) {
    if (!isDefaultCandidate(c, source)) continue;
    if (!best || rank(c) > rank(*best) || (rank(c) == rank(*best) && c.id < best->id)) best = &c;
  }
  return best ? best->name : std::string();
}

}  // namespace bm
