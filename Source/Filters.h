// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>

struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1 = 0, z2 = 0;

    float process(float x) noexcept {
        double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return static_cast<float>(y);
    }

    void reset() noexcept { z1 = z2 = 0.0; }
};

namespace Filters {

// Q = 1/sqrt(2) for Butterworth; two cascaded = LR4
static constexpr double kButterworthQ = 0.7071067811865476; // 1/sqrt(2)

inline void setLP(Biquad& bq, double fc, double fs, double Q = kButterworthQ) {
    double w0    = 2.0 * M_PI * fc / fs;
    double alpha = std::sin(w0) / (2.0 * Q);
    double cw    = std::cos(w0);
    double a0inv = 1.0 / (1.0 + alpha);
    bq.b0 = (1.0 - cw) * 0.5 * a0inv;
    bq.b1 = (1.0 - cw) * a0inv;
    bq.b2 = bq.b0;
    bq.a1 = -2.0 * cw * a0inv;
    bq.a2 = (1.0 - alpha) * a0inv;
}

inline void setHP(Biquad& bq, double fc, double fs, double Q = kButterworthQ) {
    double w0    = 2.0 * M_PI * fc / fs;
    double alpha = std::sin(w0) / (2.0 * Q);
    double cw    = std::cos(w0);
    double a0inv = 1.0 / (1.0 + alpha);
    bq.b0 =  (1.0 + cw) * 0.5 * a0inv;
    bq.b1 = -(1.0 + cw) * a0inv;
    bq.b2 =  bq.b0;
    bq.a1 = -2.0 * cw * a0inv;
    bq.a2 = (1.0 - alpha) * a0inv;
}

// 2nd-order allpass, Q = sqrt(2)/2 so phase matches LR4 LP+HP
inline void setAP(Biquad& bq, double fc, double fs, double Q = kButterworthQ) {
    double w0    = 2.0 * M_PI * fc / fs;
    double alpha = std::sin(w0) / (2.0 * Q);
    double cw    = std::cos(w0);
    double a0inv = 1.0 / (1.0 + alpha);
    bq.b0 = (1.0 - alpha) * a0inv;
    bq.b1 = -2.0 * cw * a0inv;
    bq.b2 = 1.0;            // (1+alpha)/(1+alpha)
    bq.a1 = bq.b1;
    bq.a2 = bq.b0;
}

} // namespace Filters
