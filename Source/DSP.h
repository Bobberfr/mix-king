#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace mk
{
constexpr double kPi = 3.14159265358979323846;

// RBJ cookbook biquad (transposed direct form II), two channels of state.
struct Biquad
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
    double z1[2] = { 0.0, 0.0 };
    double z2[2] = { 0.0, 0.0 };

    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0.0; }

    inline float process (int ch, float x) noexcept
    {
        const double in = (double) x;
        const double y = b0 * in + z1[ch];
        z1[ch] = b1 * in - a1 * y + z2[ch];
        z2[ch] = b2 * in - a2 * y;
        return (float) y;
    }

    void highpass (double sr, double f, double q)
    {
        double c, al;
        prep (sr, f, q, c, al);
        set ((1.0 + c) * 0.5, -(1.0 + c), (1.0 + c) * 0.5, 1.0 + al, -2.0 * c, 1.0 - al);
    }

    void lowpass (double sr, double f, double q)
    {
        double c, al;
        prep (sr, f, q, c, al);
        set ((1.0 - c) * 0.5, 1.0 - c, (1.0 - c) * 0.5, 1.0 + al, -2.0 * c, 1.0 - al);
    }

    void peak (double sr, double f, double q, double dB)
    {
        double c, al;
        prep (sr, f, q, c, al);
        const double A = std::pow (10.0, dB / 40.0);
        set (1.0 + al * A, -2.0 * c, 1.0 - al * A, 1.0 + al / A, -2.0 * c, 1.0 - al / A);
    }

    void lowShelf (double sr, double f, double dB)
    {
        double c, al;
        prep (sr, f, 0.70710678, c, al);
        const double A = std::pow (10.0, dB / 40.0);
        const double be = 2.0 * std::sqrt (A) * al;
        set (A * ((A + 1.0) - (A - 1.0) * c + be),
             2.0 * A * ((A - 1.0) - (A + 1.0) * c),
             A * ((A + 1.0) - (A - 1.0) * c - be),
             (A + 1.0) + (A - 1.0) * c + be,
             -2.0 * ((A - 1.0) + (A + 1.0) * c),
             (A + 1.0) + (A - 1.0) * c - be);
    }

    void highShelf (double sr, double f, double dB)
    {
        double c, al;
        prep (sr, f, 0.70710678, c, al);
        const double A = std::pow (10.0, dB / 40.0);
        const double be = 2.0 * std::sqrt (A) * al;
        set (A * ((A + 1.0) + (A - 1.0) * c + be),
             -2.0 * A * ((A - 1.0) + (A + 1.0) * c),
             A * ((A + 1.0) + (A - 1.0) * c - be),
             (A + 1.0) - (A - 1.0) * c + be,
             2.0 * ((A - 1.0) - (A + 1.0) * c),
             (A + 1.0) - (A - 1.0) * c - be);
    }

private:
    static void prep (double sr, double f, double q, double& c, double& al)
    {
        f = std::min (std::max (f, 10.0), sr * 0.45);
        const double w = 2.0 * kPi * f / sr;
        c = std::cos (w);
        al = std::sin (w) / (2.0 * q);
    }

    void set (double nb0, double nb1, double nb2, double na0, double na1, double na2)
    {
        b0 = nb0 / na0;
        b1 = nb1 / na0;
        b2 = nb2 / na0;
        a1 = na1 / na0;
        a2 = na2 / na0;
    }
};

// Stereo circular delay line with linear-interpolated fractional reads.
struct DelayLine
{
    std::vector<float> buf[2];
    int size = 0;
    int w = 0;

    void prepare (int maxSamples)
    {
        size = maxSamples + 4;
        buf[0].assign ((size_t) size, 0.0f);
        buf[1].assign ((size_t) size, 0.0f);
        w = 0;
    }

    void clear()
    {
        std::fill (buf[0].begin(), buf[0].end(), 0.0f);
        std::fill (buf[1].begin(), buf[1].end(), 0.0f);
    }

    inline void write (float l, float r) noexcept
    {
        buf[0][(size_t) w] = l;
        buf[1][(size_t) w] = r;
    }

    inline void advance() noexcept
    {
        if (++w >= size)
            w = 0;
    }

    // delay in samples (>= 1). Call after write(), before advance().
    inline float read (int ch, float d) const noexcept
    {
        d = std::min (std::max (d, 1.0f), (float) (size - 2));
        float rp = (float) w - d;
        if (rp < 0.0f)
            rp += (float) size;
        int i0 = (int) rp;
        const float fr = rp - (float) i0;
        if (i0 >= size)
            i0 -= size;
        int i1 = i0 + 1;
        if (i1 >= size)
            i1 -= size;
        return buf[ch][(size_t) i0] * (1.0f - fr) + buf[ch][(size_t) i1] * fr;
    }
};
} // namespace mk
