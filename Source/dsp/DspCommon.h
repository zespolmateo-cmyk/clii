// Mateo Clipper Pro – wspólne narzędzia DSP (C++17, bez zależności od JUCE).
// Cały tor sygnału pracuje w 64-bit double.
#pragma once

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <vector>

namespace mateo::dsp
{
constexpr double kPi         = 3.141592653589793238462643383279502884;
constexpr double kTwoPi      = 2.0 * kPi;
constexpr double kLn10Over20 = 0.115129254649702284200899572734; // ln(10)/20

inline double dbToGain (double db) noexcept { return std::exp (db * kLn10Over20); }

inline double gainToDb (double g, double floorDb = -240.0) noexcept
{
    return g > 0.0 ? std::max (floorDb, 20.0 * std::log10 (g)) : floorDb;
}

template <typename T>
inline T clampv (T v, T lo, T hi) noexcept { return v < lo ? lo : (v > hi ? hi : v); }

inline int nextPow2 (int v) noexcept
{
    int p = 1;
    while (p < v) p <<= 1;
    return p;
}

// Liniowa rampa parametru (bez alokacji). Długość w próbkach ustawiana w prepare.
class LinearRamp
{
public:
    void setLength (int samples) noexcept { length = std::max (1, samples); }
    void reset (double v) noexcept { current = target = v; remaining = 0; step = 0.0; }

    void setTarget (double t) noexcept
    {
        if (std::abs (t - target) <= 0.0) return; // dokładnie ten sam cel – bez restartu rampy
        target    = t;
        remaining = length;
        step      = (target - current) / (double) remaining;
    }

    double next() noexcept
    {
        if (remaining > 0)
        {
            if (--remaining == 0) current = target;
            else                  current += step;
        }
        return current;
    }

    double getCurrent() const noexcept { return current; }
    double getTarget()  const noexcept { return target; }
    bool   isRamping()  const noexcept { return remaining > 0; }

private:
    double current = 0.0, target = 0.0, step = 0.0;
    int remaining = 0, length = 1;
};

// Linia opóźniająca o stałej pojemności i zmiennym (całkowitym) opóźnieniu.
class DelayLine
{
public:
    void prepare (int maxDelaySamples)
    {
        buf.assign ((size_t) nextPow2 (std::max (2, maxDelaySamples + 1)), 0.0);
        mask  = (int) buf.size() - 1;
        write = 0;
    }
    void clear (double fillValue = 0.0) noexcept { std::fill (buf.begin(), buf.end(), fillValue); write = 0; }
    int capacity() const noexcept { return mask; }

    double process (double x, int delay) noexcept
    {
        buf[(size_t) write] = x;
        const double y = buf[(size_t) ((write - delay) & mask)];
        write = (write + 1) & mask;
        return y;
    }

private:
    std::vector<double> buf;
    int mask = 0, write = 0;
};

// Historia próbek w podwójnym buforze: data()[j] == x[n - j], ciągły dostęp do ostatnich N próbek.
class History
{
public:
    void prepare (int len)
    {
        size = std::max (1, len);
        buf.assign ((size_t) (2 * size), 0.0);
        pos = 0;
    }
    void reset() noexcept { std::fill (buf.begin(), buf.end(), 0.0); pos = 0; }

    void push (double x) noexcept
    {
        pos = (pos == 0 ? size : pos) - 1;
        buf[(size_t) pos]          = x;
        buf[(size_t) (pos + size)] = x;
    }
    const double* data() const noexcept { return buf.data() + pos; }
    int length() const noexcept { return size; }

private:
    std::vector<double> buf;
    int size = 1, pos = 0;
};

// Iloczyn skalarny z czterema akumulatorami (kompilator może go zwektoryzować bez -ffast-math).
inline double dot (const double* a, const double* b, int n) noexcept
{
    double s0 = 0.0, s1 = 0.0, s2 = 0.0, s3 = 0.0;
    int i = 0;
    for (; i + 3 < n; i += 4)
    {
        s0 += a[i]     * b[i];
        s1 += a[i + 1] * b[i + 1];
        s2 += a[i + 2] * b[i + 2];
        s3 += a[i + 3] * b[i + 3];
    }
    for (; i < n; ++i) s0 += a[i] * b[i];
    return (s0 + s1) + (s2 + s3);
}

// Biquad w postaci transponowanej II (double).
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1 = 0, z2 = 0;

    void reset() noexcept { z1 = z2 = 0.0; }
    double process (double x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    // RBJ: pasmowoprzepustowy o wzmocnieniu 0 dB w środku pasma (faza 0 w środku).
    void setBandpass (double fs, double f0, double q) noexcept
    {
        const double w0 = kTwoPi * f0 / fs, alpha = std::sin (w0) / (2.0 * q), a0 = 1.0 + alpha;
        b0 = alpha / a0; b1 = 0.0; b2 = -alpha / a0;
        a1 = -2.0 * std::cos (w0) / a0; a2 = (1.0 - alpha) / a0;
    }
    // RBJ: dolnoprzepustowy 2. rzędu.
    void setLowpass (double fs, double f0, double q) noexcept
    {
        const double w0 = kTwoPi * f0 / fs, alpha = std::sin (w0) / (2.0 * q), c = std::cos (w0), a0 = 1.0 + alpha;
        b0 = (1.0 - c) * 0.5 / a0; b1 = (1.0 - c) / a0; b2 = b0;
        a1 = -2.0 * c / a0; a2 = (1.0 - alpha) / a0;
    }
};

// Filtr 1. rzędu (biliniowy z prewarpingiem).
struct OnePole
{
    double b0 = 1, b1 = 0, a1 = 0, x1 = 0, y1 = 0;
    void reset() noexcept { x1 = y1 = 0.0; }
    void setHighpass (double fs, double fc) noexcept
    {
        const double k = std::tan (kPi * fc / fs);
        b0 = 1.0 / (1.0 + k); b1 = -b0; a1 = (k - 1.0) / (k + 1.0);
    }
    double process (double x) noexcept
    {
        const double y = b0 * x + b1 * x1 - a1 * y1;
        x1 = x; y1 = y;
        return y;
    }
};

// Wygładzanie wzmocnienia z wyprzedzeniem: minimum kroczące z B próbek + średnia krocząca z B próbek.
// Wynik w chwili n−(B−1) jest ≤ wymaganego wzmocnienia w tej chwili (gwarancja sufitu), a sygnał
// wzmocnienia ma ograniczone pasmo (filtr dolnoprzepustowy na redukcji). Bez alokacji po prepare.
class MinBoxSmoother
{
public:
    void prepare (int maxLength)
    {
        cap = std::max (2, maxLength) + 1;
        dqVal.assign ((size_t) cap, 1.0);
        dqIdx.assign ((size_t) cap, 0);
        ring.assign ((size_t) cap, 1.0);
        setLength (2);
    }
    void setLength (int b) noexcept
    {
        len = clampv (b, 1, cap - 1);
        reset();
    }
    int length() const noexcept { return len; }
    void reset() noexcept
    {
        std::fill (ring.begin(), ring.end(), 1.0);
        head = count = ringPos = since = 0;
        index = 0;
        sum = (double) len;
    }
    double step (double r) noexcept
    {
        while (count > 0)
        {
            const int back = (head + count - 1) % cap;
            if (dqVal[(size_t) back] >= r) --count; else break;
        }
        const int slot = (head + count) % cap;
        dqVal[(size_t) slot] = r;
        dqIdx[(size_t) slot] = index;
        ++count;
        while (dqIdx[(size_t) head] <= index - len) { head = (head + 1) % cap; --count; }
        const double m = dqVal[(size_t) head];
        ++index;
        sum += m - ring[(size_t) ringPos];
        ring[(size_t) ringPos] = m;
        ringPos = (ringPos + 1) % len;
        if (++since >= len)
        {
            since = 0;
            double s = 0.0;
            for (int i = 0; i < len; ++i) s += ring[(size_t) i];
            sum = s;
        }
        return std::min (1.0, sum / (double) len);
    }

private:
    std::vector<double> dqVal, ring;
    std::vector<long long> dqIdx;
    int cap = 3, len = 2, head = 0, count = 0, ringPos = 0, since = 0;
    long long index = 0;
    double sum = 2.0;
};

// Wartość "max od ostatniego odczytu" dla mierników (atomowo, bez blokad).
template <typename AtomicT, typename V>
inline void atomicMax (AtomicT& a, V v) noexcept
{
    V cur = a.load (std::memory_order_relaxed);
    while (v > cur && ! a.compare_exchange_weak (cur, v, std::memory_order_relaxed)) {}
}

} // namespace mateo::dsp
