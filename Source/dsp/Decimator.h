// 2x -> 1x decimator: 10th-order elliptic IIR (0.05 dB ripple, -96 dB stop band).
// IIR = no added latency (zero-latency playing), unlike linear-phase FIR half-bands.
#pragma once

namespace libella
{
class Decimator2x
{
public:
    void reset() { for (auto& z : st) z[0] = z[1] = 0.0; }

    float process (float a, float b) // two oversampled samples in, one out
    {
        filter (a);
        return (float) filter (b);
    }

    // single-sample pass through the same low-pass (used as a 2x interpolation filter)
    double filterOnce (double x) { return filter (x); }

private:
    static constexpr int N = 5;
    // b0, b1, b2, a1, a2  (a0 = 1); designed with scipy.signal.ellip(10, 0.05, 96, 0.45)
    static constexpr double C[N][5] = {
        { 0.0029455409038514377, 0.0055638575850600796, 0.0029455409038514368, -1.0045011993244, 0.29492758969431299 },
        { 1, 1.2730911204927147, 0.99999999999999978, -0.78752382430103818, 0.46010974604815391 },
        { 1, 0.70881253464510441, 1, -0.52972322942616334, 0.66371117894749387 },
        { 1, 0.38831187487077512, 0.99999999999999989, -0.34875840230751715, 0.82612831436337719 },
        { 1, 0.25330071721606773, 1.0000000000000002, -0.26640890337596568, 0.94621245714060176 },
    };
    double st[N][2] {};

    double filter (double x)
    {
        for (int i = 0; i < N; ++i) // transposed direct form II
        {
            const double y = C[i][0] * x + st[i][0];
            st[i][0] = C[i][1] * x - C[i][3] * y + st[i][1];
            st[i][1] = C[i][2] * x - C[i][4] * y;
            x = y;
        }
        return x;
    }
};
} // namespace libella
