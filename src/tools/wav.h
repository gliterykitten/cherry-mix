// SPDX-License-Identifier: GPL-3.0-or-later
// Minimal WAV reader/writer (PCM 16/24/32-bit and IEEE float), enough for the
// offline processor and the quality tests. Not a general-purpose library.
#pragma once

#include <string>
#include <vector>

namespace bm::wav {

struct Audio {
  int sampleRate = 48000;
  int channels = 1;
  std::vector<float> samples;  // interleaved
  size_t frames() const { return channels ? samples.size() / channels : 0; }
};

bool read(const std::string& path, Audio& out, std::string* error = nullptr);
/// Writes 32-bit float WAV.
bool write(const std::string& path, const Audio& a, std::string* error = nullptr);

}  // namespace bm::wav
