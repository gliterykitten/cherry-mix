// SPDX-License-Identifier: GPL-3.0-or-later
// Tiny test harness — no external framework needed.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace bmtest {

inline int& failures() { static int f = 0; return f; }
inline int& checks() { static int c = 0; return c; }

#define BM_CHECK(cond, ...)                                                  \
  do {                                                                       \
    ++bmtest::checks();                                                      \
    if (!(cond)) {                                                           \
      ++bmtest::failures();                                                  \
      std::printf("  FAIL %s:%d: %s — ", __FILE__, __LINE__, #cond);         \
      std::printf(__VA_ARGS__);                                              \
      std::printf("\n");                                                     \
    }                                                                        \
  } while (0)

struct Case {
  const char* name;
  std::function<void()> fn;
};
inline std::vector<Case>& cases() { static std::vector<Case> c; return c; }
struct Reg {
  Reg(const char* n, std::function<void()> f) { cases().push_back({n, std::move(f)}); }
};
#define BM_TEST(name) \
  static void name(); \
  static bmtest::Reg reg_##name(#name, name); \
  static void name()

inline int runAll() {
  for (auto& c : cases()) {
    const int before = failures();
    c.fn();
    std::printf("%s %s\n", failures() == before ? "  ok  " : "  FAIL", c.name);
  }
  std::printf("\n%d checks, %d failures\n", checks(), failures());
  return failures() == 0 ? 0 : 1;
}

inline std::vector<float> sine(float freq, float ampLin, int n, float fs = 48000.0f) {
  std::vector<float> v(n);
  for (int i = 0; i < n; ++i) v[i] = ampLin * std::sin(2.0 * M_PI * freq * i / fs);
  return v;
}
inline std::vector<float> noise(float rmsLin, int n, unsigned seed = 1) {
  std::mt19937 g(seed);
  std::normal_distribution<float> d(0.0f, rmsLin);
  std::vector<float> v(n);
  for (auto& x : v) x = d(g);
  return v;
}
inline double rms(const float* x, int n) {
  double s = 0;
  for (int i = 0; i < n; ++i) s += double(x[i]) * x[i];
  return std::sqrt(s / std::max(n, 1));
}
inline double db(double lin) { return 20.0 * std::log10(std::max(lin, 1e-12)); }
inline float peak(const float* x, int n) {
  float p = 0;
  for (int i = 0; i < n; ++i) p = std::max(p, std::fabs(x[i]));
  return p;
}

}  // namespace bmtest
