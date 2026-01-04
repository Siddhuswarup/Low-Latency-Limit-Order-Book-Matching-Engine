#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>

namespace lob {
class LatencyRecorder {
public:
  void reserve(std::size_t n) { samples_.reserve(n); }
  void add(std::uint64_t ns) { samples_.push_back(ns); }
  struct Summary {
    std::uint64_t p50{}, p99{}, min{}, max{};
    double mean{};
    std::size_t n{};
  };
  Summary summarize() const {
    Summary s{};
    s.n = samples_.size();
    if (!s.n) return s;
    auto tmp = samples_;
    std::sort(tmp.begin(), tmp.end());
    s.min = tmp.front();
    s.max = tmp.back();
    s.p50 = tmp[(tmp.size()*50)/100];
    s.p99 = tmp[(tmp.size()*99)/100];
    long double sum = 0;
    for (auto v : samples_) sum += v;
    s.mean = (double)(sum / (long double)s.n);
    return s;
  }
private:
  std::vector<std::uint64_t> samples_;
};
} // namespace lob
