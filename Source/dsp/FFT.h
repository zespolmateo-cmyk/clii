// Mateo Clipper Pro – zespolona FFT radix-2 (double).
// Używana do projektowania filtrów (poza wątkiem audio), w testach i później w trybie widmowym.
#pragma once

#include "DspCommon.h"
#include <complex>
#include <vector>

namespace mateo::dsp
{
class FFT
{
public:
    using Complex = std::complex<double>;

    FFT() = default;
    explicit FFT (int order) { prepare (order); }

    void prepare (int newOrder)
    {
        order = newOrder;
        n     = 1 << order;
        twiddles.resize ((size_t) (n / 2));
        for (int i = 0; i < n / 2; ++i)
            twiddles[(size_t) i] = std::polar (1.0, -kTwoPi * (double) i / (double) n);
        rev.resize ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            int r = 0;
            for (int b = 0; b < order; ++b)
                if (i & (1 << b)) r |= 1 << (order - 1 - b);
            rev[(size_t) i] = r;
        }
    }

    int size() const noexcept { return n; }

    void forward (Complex* d) const noexcept { transform (d, false); }

    void inverse (Complex* d) const noexcept
    {
        transform (d, true);
        const double s = 1.0 / (double) n;
        for (int i = 0; i < n; ++i) d[i] *= s;
    }

private:
    int order = 0, n = 0;
    std::vector<Complex> twiddles;
    std::vector<int> rev;

    void transform (Complex* d, bool inv) const noexcept
    {
        for (int i = 0; i < n; ++i)
            if (i < rev[(size_t) i]) std::swap (d[i], d[rev[(size_t) i]]);

        for (int len = 2; len <= n; len <<= 1)
        {
            const int half = len / 2, stride = n / len;
            for (int i = 0; i < n; i += len)
                for (int j = 0; j < half; ++j)
                {
                    Complex w = twiddles[(size_t) (j * stride)];
                    if (inv) w = std::conj (w);
                    const Complex t = w * d[i + j + half];
                    d[i + j + half] = d[i + j] - t;
                    d[i + j] += t;
                }
        }
    }
};
} // namespace mateo::dsp
