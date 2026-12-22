// Mateo Clipper Pro – mierniki: głośność ITU-R BS.1770-4 / EBU R128 (M, S, I) i TRUE PEAK.
#pragma once

#include "DspCommon.h"
#include "Interpolator.h"
#include <cstdint>
#include <vector>

namespace mateo::dsp
{
// Miernik głośności: filtr K, bloki 400 ms co 100 ms, okno 3 s, bramkowanie bezwzględne (−70 LUFS)
// i względne (−10 LU). Pomiar zintegrowany na histogramie (0.01 LU) – bez alokacji, bez limitu czasu.
class LoudnessMeter
{
public:
    static constexpr int kMaxChannels = 2;
    static constexpr double kHistMin = -70.0, kHistMax = 10.0, kHistStep = 0.01;

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        subLen = std::max (1, (int) std::lround (fs * 0.1));
        const int bins = (int) std::lround ((kHistMax - kHistMin) / kHistStep);
        histEnergy.assign ((size_t) bins, 0.0);
        histCount.assign ((size_t) bins, 0);
        setupKWeighting();
        reset();
    }

    void reset() noexcept
    {
        for (int c = 0; c < kMaxChannels; ++c) { shelf[c].reset(); highpass[c].reset(); }
        subAcc = 0.0; subCount = 0; ringPos = 0; ringFilled = 0;
        std::fill (std::begin (ring), std::end (ring), 0.0);
        momentary = shortTerm = kSilence;
        resetIntegrated();
    }

    void resetIntegrated() noexcept
    {
        std::fill (histEnergy.begin(), histEnergy.end(), 0.0);
        std::fill (histCount.begin(), histCount.end(), 0u);
        integrated = kSilence;
    }

    void process (const double* const* ch, int numCh, int n) noexcept
    {
        for (int i = 0; i < n; ++i)
        {
            double e = 0.0;
            for (int c = 0; c < numCh; ++c)
            {
                const double y = highpass[c].process (shelf[c].process (ch[c][i]));
                e += y * y; // wagi kanałów L/P (i mono) = 1.0
            }
            subAcc += e;
            if (++subCount >= subLen) finishSubBlock();
        }
    }

    double getMomentary()  const noexcept { return momentary; }
    double getShortTerm()  const noexcept { return shortTerm; }
    double getIntegrated() const noexcept { return integrated; }

    static constexpr double kSilence = -200.0;
    static double energyToLufs (double e) noexcept { return e > 0.0 ? -0.691 + 10.0 * std::log10 (e) : kSilence; }

private:
    double fs = 48000.0;
    Biquad shelf[kMaxChannels], highpass[kMaxChannels];
    int subLen = 4800, subCount = 0;
    double subAcc = 0.0;
    double ring[30] {};
    int ringPos = 0, ringFilled = 0;
    std::vector<double> histEnergy;
    std::vector<uint32_t> histCount;
    double momentary = kSilence, shortTerm = kSilence, integrated = kSilence;

    void setupKWeighting() noexcept
    {
        // Współczynniki filtru K wyznaczane dla dowolnej fs z prototypu analogowego (BS.1770-4).
        {
            const double f0 = 1681.974450955533, g = 3.999843853973347, q = 0.7071752369554196;
            const double k = std::tan (kPi * f0 / fs), vh = std::pow (10.0, g / 20.0), vb = std::pow (vh, 0.4996667741545416);
            const double a0 = 1.0 + k / q + k * k;
            Biquad b;
            b.b0 = (vh + vb * k / q + k * k) / a0;
            b.b1 = 2.0 * (k * k - vh) / a0;
            b.b2 = (vh - vb * k / q + k * k) / a0;
            b.a1 = 2.0 * (k * k - 1.0) / a0;
            b.a2 = (1.0 - k / q + k * k) / a0;
            for (auto& s : shelf) s = b;
        }
        {
            const double f0 = 38.13547087602444, q = 0.5003270373238773;
            const double k = std::tan (kPi * f0 / fs), a0 = 1.0 + k / q + k * k;
            Biquad b;
            b.b0 = 1.0; b.b1 = -2.0; b.b2 = 1.0;
            b.a1 = 2.0 * (k * k - 1.0) / a0;
            b.a2 = (1.0 - k / q + k * k) / a0;
            for (auto& h : highpass) h = b;
        }
    }

    void finishSubBlock() noexcept
    {
        ring[ringPos] = subAcc / (double) subLen;
        ringPos = (ringPos + 1) % 30;
        ringFilled = std::min (30, ringFilled + 1);
        subAcc = 0.0;
        subCount = 0;

        auto meanOfLast = [this] (int count)
        {
            double s = 0.0;
            for (int k = 1; k <= count; ++k) s += ring[(ringPos - k + 30) % 30];
            return s / (double) count;
        };

        if (ringFilled >= 4)
        {
            const double blockEnergy = meanOfLast (4);
            momentary = energyToLufs (blockEnergy);
            if (momentary > kHistMin) addBlock (momentary, blockEnergy);
        }
        shortTerm = ringFilled >= 30 ? energyToLufs (meanOfLast (30)) : (ringFilled >= 4 ? energyToLufs (meanOfLast (ringFilled)) : kSilence);
    }

    void addBlock (double lufs, double energy) noexcept
    {
        const int bins = (int) histEnergy.size();
        const int b = clampv ((int) std::floor ((lufs - kHistMin) / kHistStep), 0, bins - 1);
        histEnergy[(size_t) b] += energy;
        histCount[(size_t) b] += 1u;

        double sumE = 0.0; uint64_t cnt = 0;
        for (int i = 0; i < bins; ++i) { sumE += histEnergy[(size_t) i]; cnt += histCount[(size_t) i]; }
        if (cnt == 0) { integrated = kSilence; return; }
        const double relGate = energyToLufs (sumE / (double) cnt) - 10.0;

        double gE = 0.0; uint64_t gC = 0;
        for (int i = 0; i < bins; ++i)
        {
            const double lo = kHistMin + (double) i * kHistStep;
            if (lo >= relGate || (lo + kHistStep > relGate && histCount[(size_t) i] > 0
                                  && energyToLufs (histEnergy[(size_t) i] / histCount[(size_t) i]) > relGate))
            {
                gE += histEnergy[(size_t) i];
                gC += histCount[(size_t) i];
            }
        }
        integrated = gC > 0 ? energyToLufs (gE / (double) gC) : kSilence;
    }
};

// TRUE PEAK (BS.1770-4, Aneks 2: oversampling ≥ 4×). Tu: interpolacja do ≥ 352.8 kHz (8× przy 44.1/48 kHz,
// 4× przy 88.2/96, 2× przy 176.4/192) + paraboliczne doprecyzowanie wierzchołka między punktami siatki.
class TruePeakMeter
{
public:
    static constexpr int kMaxChannels = 2;
    static constexpr int kTaps = 64;

    static int factorFor (double fs) noexcept { return fs < 80000.0 ? 8 : (fs < 160000.0 ? 4 : 2); }

    void prepare (double fs)
    {
        for (auto& d : det) d.prepare (factorFor (fs), kTaps, 5.0);
        reset();
    }
    void reset() noexcept
    {
        for (auto& d : det) d.reset();
        blockMax = 0.0;
    }
    void process (const double* const* ch, int numCh, int n) noexcept
    {
        for (int c = 0; c < numCh; ++c)
            for (int i = 0; i < n; ++i)
                blockMax = std::max (blockMax, det[c].process (ch[c][i]));
    }
    double takeBlockMax() noexcept { const double m = blockMax; blockMax = 0.0; return m; }

private:
    IntersamplePeakDetector det[kMaxChannels];
    double blockMax = 0.0;
};
} // namespace mateo::dsp
