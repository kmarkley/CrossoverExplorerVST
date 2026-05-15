// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>

// ─────────────────────────────────────────────────────────────────────────────
// Biquad — transposed Direct Form II second-order IIR section.
//
// State variables z1/z2 hold the two delay-line values.  The transposed form
// avoids the adder at the input node, reducing numerical sensitivity and making
// it straightforward to process one sample at a time without a temp variable.
// ─────────────────────────────────────────────────────────────────────────────
struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1 = 0, z2 = 0;

    /// Process one sample and advance state.  Thread-safe only if called from
    /// a single thread (processBlock); coefficients must not change mid-block.
    float process(float x) noexcept {
        double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return static_cast<float>(y);
    }

    /// Clear delay-line state.  Call on stream restart or before a filter-type
    /// change to prevent stale samples from causing a click.
    void reset() noexcept { z1 = z2 = 0.0; }
};

// ─────────────────────────────────────────────────────────────────────────────
// Filters — biquad coefficient factories.
//
// All functions use the Audio EQ Cookbook (R. Bristow-Johnson) formulas with
// Q = 1/√2 (Butterworth) by default.  Two cascaded LP or HP sections produce a
// 4th-order Linkwitz-Riley filter; their sum is maximally flat in magnitude.
// The AP section is designed so that LP + AP + HP sums flat in both magnitude
// and phase, useful for auditioning individual bands against a time-aligned mix.
// ─────────────────────────────────────────────────────────────────────────────
namespace Filters {

static constexpr double kButterworthQ = 0.7071067811865476; ///< 1/√2

/// 2nd-order Butterworth low-pass.  Cascade two stages for a 4th-order LR4.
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

/// 2nd-order Butterworth high-pass.  Cascade two stages for a 4th-order LR4.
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

/// 2nd-order allpass, Q = 1/√2, phase-matched to the LR4 LP+HP pair.
/// Adding this output to LP and HP outputs gives a flat magnitude and phase sum,
/// allowing each band to be auditioned independently without comb filtering.
inline void setAP(Biquad& bq, double fc, double fs, double Q = kButterworthQ) {
    double w0    = 2.0 * M_PI * fc / fs;
    double alpha = std::sin(w0) / (2.0 * Q);
    double cw    = std::cos(w0);
    double a0inv = 1.0 / (1.0 + alpha);
    bq.b0 = (1.0 - alpha) * a0inv;
    bq.b1 = -2.0 * cw * a0inv;
    bq.b2 = 1.0;        // (1+alpha)/(1+alpha) — numerator mirrors denominator
    bq.a1 = bq.b1;
    bq.a2 = bq.b0;
}

} // namespace Filters
