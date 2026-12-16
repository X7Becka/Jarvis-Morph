#pragma once

#include <stdint.h>

// Small wall-clock animation track. No heap, delay, or accumulated frame error.
// Retargeting samples the old curve first and preserves its current position.
namespace grok_eyes {
inline float ease(float t) {
  if (t <= 0.0f) return 0.0f;
  if (t >= 1.0f) return 1.0f;
  return t * t * (3.0f - 2.0f * t);
}

template <unsigned N> class Tween {
public:
  Tween() : start_(0), duration_(0) {
    for (unsigned i = 0; i < N; ++i) value_[i] = from_[i] = target_[i] = 0;
  }
  void sample(uint32_t now) {
    if (!duration_) return;
    const uint32_t elapsed = now - start_; // also works across millis() wrap
    const float t = ease(static_cast<float>(elapsed) / duration_);
    for (unsigned i = 0; i < N; ++i)
      value_[i] = from_[i] + (target_[i] - from_[i]) * t;
    if (elapsed >= duration_) duration_ = 0;
  }
  void set(const float (&target)[N], uint32_t now, uint16_t duration) {
    sample(now);
    bool same = true;
    for (unsigned i = 0; i < N; ++i) same &= target[i] == target_[i];
    if (same && duration) return; // repeated commands must not stall a tween
    for (unsigned i = 0; i < N; ++i) {
      from_[i] = value_[i];
      target_[i] = target[i];
      if (!duration) value_[i] = target[i];
    }
    start_ = now;
    duration_ = duration;
  }
  float value(unsigned i) const { return value_[i]; }
  float target(unsigned i) const { return target_[i]; }
  bool active() const { return duration_ != 0; }

private:
  float value_[N], from_[N], target_[N];
  uint32_t start_;
  uint16_t duration_;
};
} // namespace grok_eyes
