// SPDX-License-Identifier: GPL-3.0-or-later
#include "wav.h"

#include <cstdint>
#include <cstring>
#include <fstream>

namespace bm::wav {

namespace {
uint32_t u32(const unsigned char* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | (uint32_t(p[3]) << 24); }
uint16_t u16(const unsigned char* p) { return static_cast<uint16_t>(p[0] | (p[1] << 8)); }
void put32(std::ofstream& f, uint32_t v) {
  const unsigned char b[4] = {uint8_t(v), uint8_t(v >> 8), uint8_t(v >> 16), uint8_t(v >> 24)};
  f.write(reinterpret_cast<const char*>(b), 4);
}
void put16(std::ofstream& f, uint16_t v) {
  const unsigned char b[2] = {uint8_t(v), uint8_t(v >> 8)};
  f.write(reinterpret_cast<const char*>(b), 2);
}
bool fail(std::string* e, const char* m) {
  if (e) *e = m;
  return false;
}
}  // namespace

bool read(const std::string& path, Audio& out, std::string* error) {
  std::ifstream f(path, std::ios::binary);
  if (!f) return fail(error, "cannot open file");
  std::vector<unsigned char> data((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  if (data.size() < 12 || std::memcmp(data.data(), "RIFF", 4) || std::memcmp(data.data() + 8, "WAVE", 4))
    return fail(error, "not a RIFF/WAVE file");
  int format = 0, bits = 0;
  size_t pos = 12;
  const unsigned char* pcm = nullptr;
  size_t pcmLen = 0;
  while (pos + 8 <= data.size()) {
    const unsigned char* h = data.data() + pos;
    const uint32_t len = u32(h + 4);
    if (pos + 8 + len > data.size()) break;
    if (!std::memcmp(h, "fmt ", 4) && len >= 16) {
      format = u16(h + 8);
      out.channels = u16(h + 10);
      out.sampleRate = static_cast<int>(u32(h + 12));
      bits = u16(h + 22);
      if (format == 0xFFFE && len >= 40) format = u16(h + 32);  // WAVE_FORMAT_EXTENSIBLE subformat
    } else if (!std::memcmp(h, "data", 4)) {
      pcm = h + 8;
      pcmLen = len;
    }
    pos += 8 + len + (len & 1);
  }
  if (!pcm || out.channels <= 0) return fail(error, "missing fmt or data chunk");
  const int bytes = bits / 8;
  if (bytes <= 0) return fail(error, "bad bit depth");
  const size_t n = pcmLen / bytes;
  out.samples.resize(n);
  for (size_t i = 0; i < n; ++i) {
    const unsigned char* p = pcm + i * bytes;
    float v = 0.0f;
    if (format == 3 && bits == 32) std::memcpy(&v, p, 4);
    else if (format == 1 && bits == 16) v = int16_t(u16(p)) / 32768.0f;
    else if (format == 1 && bits == 24) v = (int32_t(u32(p) << 8) >> 8) / 8388608.0f;
    else if (format == 1 && bits == 32) v = int32_t(u32(p)) / 2147483648.0f;
    else return fail(error, "unsupported sample format");
    out.samples[i] = v;
  }
  return true;
}

bool write(const std::string& path, const Audio& a, std::string* error) {
  std::ofstream f(path, std::ios::binary | std::ios::trunc);
  if (!f) return fail(error, "cannot write file");
  const uint32_t dataBytes = static_cast<uint32_t>(a.samples.size() * 4);
  f.write("RIFF", 4);
  put32(f, 36 + dataBytes);
  f.write("WAVEfmt ", 8);
  put32(f, 16);
  put16(f, 3);
  put16(f, static_cast<uint16_t>(a.channels));
  put32(f, static_cast<uint32_t>(a.sampleRate));
  put32(f, static_cast<uint32_t>(a.sampleRate * a.channels * 4));
  put16(f, static_cast<uint16_t>(a.channels * 4));
  put16(f, 32);
  f.write("data", 4);
  put32(f, dataBytes);
  f.write(reinterpret_cast<const char*>(a.samples.data()), dataBytes);
  return f.good() || fail(error, "write failed");
}

}  // namespace bm::wav
