// Movement of the controls. Every moving value is a spring, so that a change in the middle of a movement goes on from where it is,
// at the speed it has, and never jumps. A spring is described by how long it takes and how much it bounces, as Apple's are:
// stiffness = (2 pi / duration)^2, damping = 4 pi (1 - bounce) / duration, mass 1.
#pragma once
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace motion {
struct Spring { float x = 0, v = 0; bool seen = false; unsigned frame = 0; };
inline std::unordered_map<int, Spring> all;
inline bool on = true;         // off when Windows is told to show no animations
inline bool moving = false;    // something has not arrived yet: draw another frame
inline float dt = 1 / 60.f; inline unsigned frame = 1;

inline void begin(float seconds) { dt = std::clamp(seconds, .001f, .05f); moving = false; frame++; }
inline void set(int key, float x, float v = 0) { all[key] = {x, v, true, 0}; }
inline float speed(int key) { return all[key].v; }
inline float to(int key, float target, float duration = .3f, float bounce = 0) {
    Spring& s = all[key];
    if (!s.seen || !on) { s = {target, 0, true, frame}; return target; }
    if (s.frame == frame) return s.x;      // asked twice in one frame: one step
    s.frame = frame;
    const float w = 6.2831853f / duration, k = w * w, c = 2 * w * (1 - bounce);
    const int n = std::max(1, (int)std::ceil(dt / .004f)); const float h = dt / n;
    for (int i = 0; i < n; i++) { s.v += (k * (target - s.x) - c * s.v) * h; s.x += s.v * h; }
    const float close = std::max(.002f, std::fabs(target) * .0002f);
    if (std::fabs(target - s.x) < close && std::fabs(s.v) < close * 20) { s.x = target; s.v = 0; } else moving = true;
    return s.x;
}
inline void readSettings() { BOOL b = TRUE; if (SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &b, 0)) on = b != FALSE; }
}
