/* cp-app: how loud a sample stream is, for the log ("silent", or its peak).
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

#include <cstddef>
#include <cstdint>

namespace openentune {
namespace carplay {

/* add() the samples; every(ms) is true when a report is due: after the first
 * 2 s, then every 10 s.  take() gives the peak (0..32767) since the last. */
class LevelMeter {
 public:
  void reset() { peak_ = 0; since_ = 0; first_ = true; }
  void add(const int16_t *s, size_t n) {
    for (size_t i = 0; i < n; ++i) {
      const int v = s[i] < 0 ? -static_cast<int>(s[i]) : s[i];
      if (v > peak_) peak_ = v > 32767 ? 32767 : v;
    }
  }
  bool due(int64_t nowMs) {
    if (since_ == 0) {
      since_ = nowMs ? nowMs : 1;
      return false;
    }
    if (nowMs - since_ < (first_ ? 2000 : 10000)) return false;
    since_ = nowMs;
    first_ = false;
    return true;
  }
  int take() {
    const int p = peak_;
    peak_ = 0;
    return p;
  }

 private:
  int peak_ = 0;
  int64_t since_ = 0;
  bool first_ = true;
};

}  // namespace carplay
}  // namespace openentune
