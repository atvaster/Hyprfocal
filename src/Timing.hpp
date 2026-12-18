#pragma once

#include <algorithm>
#include <chrono>

namespace Timing {
    using Clock = std::chrono::steady_clock;

    inline double msSince(Clock::time_point t) {
        return std::chrono::duration<double, std::milli>(Clock::now() - t).count();
    }

    inline float phase(double elapsed, double start, double length) {
        if (length <= 0)
            return elapsed >= start ? 1.f : 0.f;
        return std::clamp<float>((elapsed - start) / length, 0.f, 1.f);
    }

    inline float smoothstep(float t) {
        t = std::clamp(t, 0.f, 1.f);
        return t * t * (3 - 2 * t);
    }

    inline float smootherstep(float t) {
        t = std::clamp(t, 0.f, 1.f);
        return t * t * t * (t * (t * 6 - 15) + 10);
    }
}
