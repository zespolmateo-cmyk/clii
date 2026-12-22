// Mateo Clipper Pro – narzędzia testowe: generatory sygnałów, uruchamianie silnika, analiza.
#pragma once

#include "../Source/dsp/Engine.h"
#include "../Source/dsp/FFT.h"
#include "TestFramework.h"

#include <memory>
#include <random>
#include <vector>

namespace th
{
using namespace mateo::dsp;
using Buffer = std::vector<std::vector<double>>;

// Licznik alokacji (operator new zdefiniowany w test_main.cpp).
extern std::atomic<long long> gAllocCount;
extern std::atomic<bool> gCountAllocs;

inline Buffer makeBuffer (int ch, int n) { return Buffer ((size_t) ch, std::vector<double> ((size_t) n, 0.0)); }

inline std::unique_ptr<Engine> makeEngine (double fs, int ch)
{
    auto e = std::make_unique<Engine>();
    e->prepare (fs, ch);
    return e;
}

// Parametry "wszystko wyłączone": clipper WYŁ., Gold/Alchemia 0, Box Tone wył., tylko mokry 0 dB.
inline EngineParams neutralParams()
{
    EngineParams p;
    p.clipMode = 0;
    p.goldPercent = 0.0;
    p.alchemyPercent = 0.0;
    p.boxOn = false;
    p.dryDb = -60.0;
    p.wetDb = 0.0;
    return p;
}

inline Buffer run (Engine& e, const Buffer& in, const EngineParams& p, int block = 512,
                   bool nonRealtime = false, TransportInfo t = {})
{
    Buffer out = in;
    const int ch = (int) in.size(), n = (int) in[0].size();
    for (int pos = 0; pos < n; pos += block)
    {
        const int len = std::min (block, n - pos);
        double* ptrs[2] = { out[0].data() + pos, ch > 1 ? out[1].data() + pos : nullptr };
        TransportInfo tt = t;
        if (t.hasTime) tt.timeSeconds = t.timeSeconds + (double) pos / e.getSampleRate();
        e.process (ptrs, ch, len, p, tt, nonRealtime);
    }
    return out;
}

inline std::vector<double> sine (int n, double fs, double f, double amp, double phase = 0.0)
{
    std::vector<double> v ((size_t) n);
    for (int i = 0; i < n; ++i) v[(size_t) i] = amp * std::sin (kTwoPi * f * (double) i / fs + phase);
    return v;
}

inline double rms (const std::vector<double>& v, int from, int to)
{
    double s = 0.0;
    for (int i = from; i < to; ++i) s += v[(size_t) i] * v[(size_t) i];
    return std::sqrt (s / std::max (1, to - from));
}

inline double maxAbs (const std::vector<double>& v, int from = 0, int to = -1)
{
    if (to < 0) to = (int) v.size();
    double m = 0.0;
    for (int i = from; i < to; ++i) m = std::max (m, std::abs (v[(size_t) i]));
    return m;
}

// Prawie ciągły szczyt (interpolacja 32×, długi sinc) – odniesienie niezależne od miernika BS.1770.
inline double referencePeak (const std::vector<double>& v)
{
    PolyphaseInterpolator ip;
    ip.prepare (32, 96, 12.0);
    double vals[32];
    double m = 0.0;
    for (double x : v)
    {
        ip.process (x, vals);
        for (double y : vals) m = std::max (m, std::abs (y));
    }
    for (int i = 0; i < 96; ++i)
    {
        ip.process (0.0, vals);
        for (double y : vals) m = std::max (m, std::abs (y));
    }
    return m;
}

inline double truePeakBs1770 (const Buffer& b, double fs)
{
    TruePeakMeter tp;
    tp.prepare (fs);
    const double* ptrs[2] = { b[0].data(), b.size() > 1 ? b[1].data() : nullptr };
    tp.process (ptrs, (int) b.size(), (int) b[0].size());
    return tp.takeBlockMax();
}

// Opóźnienie metodą korelacji wzajemnej z interpolacją paraboliczną.
inline double measureDelay (const std::vector<double>& a, const std::vector<double>& b, int maxLag, int from, int to)
{
    double best = -1e300; int bestLag = 0;
    std::vector<double> c ((size_t) (maxLag + 1));
    for (int lag = 0; lag <= maxLag; ++lag)
    {
        double s = 0.0;
        for (int i = from; i < to; ++i) s += a[(size_t) i] * b[(size_t) (i + lag)];
        c[(size_t) lag] = s;
        if (s > best) { best = s; bestLag = lag; }
    }
    if (bestLag > 0 && bestLag < maxLag)
    {
        const double y0 = c[(size_t) bestLag - 1], y1 = c[(size_t) bestLag], y2 = c[(size_t) bestLag + 1];
        const double den = y0 - 2.0 * y1 + y2;
        if (std::abs (den) > 1e-300) return bestLag + 0.5 * (y0 - y2) / den;
    }
    return bestLag;
}

inline std::vector<double> powerSpectrum (const std::vector<double>& x, int from, int order)
{
    FFT fft (order);
    const int n = fft.size();
    std::vector<FFT::Complex> d ((size_t) n);
    for (int i = 0; i < n; ++i) d[(size_t) i] = FFT::Complex (x[(size_t) (from + i)], 0.0);
    fft.forward (d.data());
    std::vector<double> p ((size_t) n / 2 + 1);
    for (int k = 0; k <= n / 2; ++k) p[(size_t) k] = std::norm (d[(size_t) k]);
    return p;
}

// Szum o ograniczonym paśmie (filtr dolnoprzepustowy 2. rzędu, kilka przejść).
inline std::vector<double> bandNoise (int n, double fs, double fc, unsigned seed, double amp)
{
    std::mt19937 rng (seed);
    std::normal_distribution<double> nd (0.0, 1.0);
    std::vector<double> v ((size_t) n);
    for (auto& x : v) x = nd (rng);
    for (int pass = 0; pass < 3; ++pass)
    {
        Biquad lp; lp.setLowpass (fs, fc, 0.7071);
        for (auto& x : v) x = lp.process (x);
    }
    const double m = maxAbs (v);
    for (auto& x : v) x *= amp / m;
    return v;
}
} // namespace th
