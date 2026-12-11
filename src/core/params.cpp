// SPDX-License-Identifier: GPL-3.0-or-later
#include "params.h"

#include <algorithm>

namespace bm {

void Layout::clamp() {
  hwInputs = std::clamp(hwInputs, 1, kMaxHwInputs);
  virtualInputs = std::clamp(virtualInputs, 0, kMaxVirtualInputs);
  aBuses = std::clamp(aBuses, 1, kMaxABuses);
  bBuses = std::clamp(bBuses, 0, kMaxBBuses);
}

MixerParams defaultParams(const Layout& l) {
  MixerParams p;
  auto bit = [](int busIndex) { return static_cast<RouteMask>(1u << busIndex); };
  const RouteMask a1 = bit(aBusIndex(l, 0));
  const RouteMask b1 = l.bBuses > 0 ? bit(bBusIndex(l, 0)) : 0;
  const RouteMask b2 = l.bBuses > 1 ? bit(bBusIndex(l, 1)) : 0;
  const RouteMask b3 = l.bBuses > 2 ? bit(bBusIndex(l, 2)) : 0;

  // HW1: the microphone. Mono, to the stream mic and chat mic.
  auto& mic = p.strip[0];
  mic.mono = true;
  mic.route = b1 | b2;
  auto& c = mic.chain;
  c.highPass = {true, 80.0f};
  c.denoise.on = true;
  c.denoise.reductionDb = 30.0f;
  c.expander.on = true;
  c.expander.thresholdDb = -50.0f;
  c.expander.ratio = 2.0f;
  c.compressor.on = true;
  c.compressor.thresholdDb = -22.0f;
  c.compressor.ratio = 3.0f;
  c.compressor.makeupDb = 4.0f;
  c.limiter.on = true;
  c.limiter.ceilingDb = -1.0f;

  // Other hardware inputs start mono and unrouted.
  for (int s = 1; s < l.hwInputs; ++s) p.strip[s].mono = true;

  // Virtual inputs (Desktop, Music, Voice Chat) -> headphones + stream desktop mix.
  for (int v = 0; v < l.virtualInputs; ++v) {
    auto& s = p.strip[l.hwInputs + v];
    s.route = a1 | b3;
  }
  if (l.virtualInputs > 1) p.strip[l.hwInputs + 1].gainDb = -6.0f;  // music a bit lower

  // Buses: stream mic gets a safety limiter.
  for (int b = 0; b < l.buses(); ++b) {
    p.bus[b].limiter.on = b >= l.aBuses;
    p.bus[b].limiter.ceilingDb = -1.0f;
  }
  return p;
}

}  // namespace bm
