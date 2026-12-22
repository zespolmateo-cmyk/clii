// Mateo Clipper Pro – ANTI-OVERSHOOT: ogranicznik szczytów międzypróbkowych z wyprzedzeniem,
// działający po downsamplingu i BOX TONE. Gwarantuje, że wyjście toru mokrego nie przekracza sufitu.
//
// Zasada (bez alokacji w wątku audio):
//  1. detekcja szczytu w przedziale między próbkami (interpolacja 4×),
//  2. wymagane wzmocnienie r = sufit / szczyt (≤ 1),
//  3. minimum kroczące z okna L (wyprzedzenie) + powolny powrót (release),
//  4. średnia krocząca z L próbek -> gładkie wzmocnienie, które na pewno jest ≤ r w chwili szczytu.
#pragma once

#include "DspCommon.h"
#include "Interpolator.h"
#include <vector>

namespace mateo::dsp
{
class AntiOvershoot
{
public:
    static constexpr int kMaxChannels = 2;
    static constexpr int kInterpTaps = 64;     // filtr interpolatora (na fazę), Kaiser β = 5
    static constexpr int kNeighbourhood = 12;  // wzmocnienie ≤ wymaganego także ±K próbek wokół szczytu
    static constexpr double kSafetyDb = 0.03;  // zapas na niedokładność interpolacji

    // Interpolacja do ≥ 352.8 kHz: 8× przy 44.1/48 kHz, 4× przy 88.2/96, 2× przy 176.4/192.
    static int factorFor (double fs) noexcept { return fs < 80000.0 ? 8 : (fs < 160000.0 ? 4 : 2); }

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        lookahead = std::max (16, (int) std::lround (0.001 * fs)); // 1 ms
        releaseCoef = std::exp (-1.0 / (0.030 * fs));              // 30 ms
        for (int c = 0; c < kMaxChannels; ++c)
        {
            detector[c].prepare (factorFor (fs), kInterpTaps, 5.0);
            audioDelay[c].prepare (latency() + 1);
        }
        for (auto& g : groups) g.prepare (lookahead, kNeighbourhood);
        reset();
    }

    void reset() noexcept
    {
        for (int c = 0; c < kMaxChannels; ++c)
        {
            detector[c].reset();
            audioDelay[c].clear();
            prevInterval[c] = 0.0;
        }
        for (auto& g : groups) g.reset();
        lastMaxGr = 1.0;
    }

    int latency() const noexcept { return detector[0].getDelay() + lookahead + kNeighbourhood - 1; }

    // Przetwarza blok w miejscu. linked = wspólne wzmocnienie dla wszystkich kanałów.
    void process (double* const* ch, int numCh, int n, double ceilingLin, bool enabled, bool linked) noexcept
    {
        const double target = ceilingLin * dbToGain (-kSafetyDb);
        double minGain = 1.0;
        const int lat = latency();

        for (int i = 0; i < n; ++i)
        {
            double peak[kMaxChannels] = { 0.0, 0.0 };
            for (int c = 0; c < numCh; ++c)
            {
                const double p = detector[c].process (ch[c][i]);
                peak[c] = std::max (p, prevInterval[c]); // przedział przed i po próbce
                prevInterval[c] = p;
            }

            if (linked || numCh == 1)
            {
                double p = peak[0];
                for (int c = 1; c < numCh; ++c) p = std::max (p, peak[c]);
                const double r = (enabled && p > target) ? target / p : 1.0;
                const double g = groups[0].step (r, releaseCoef);
                minGain = std::min (minGain, g);
                for (int c = 0; c < numCh; ++c) ch[c][i] = audioDelay[c].process (ch[c][i], lat) * g;
            }
            else
            {
                for (int c = 0; c < numCh; ++c)
                {
                    const double r = (enabled && peak[c] > target) ? target / peak[c] : 1.0;
                    const double g = groups[c].step (r, releaseCoef);
                    minGain = std::min (minGain, g);
                    ch[c][i] = audioDelay[c].process (ch[c][i], lat) * g;
                }
            }
        }
        lastMaxGr = minGain;
    }

    double lastMaxReductionDb() const noexcept { return -gainToDb (lastMaxGr); }

private:
    struct GainGroup
    {
        int L = 16, W = 16; // W = okno minimum (L + 2K)
        std::vector<double> dqVal, ring;
        std::vector<long long> dqIdx;
        int dqHead = 0, dqCount = 0, ringPos = 0, sinceRecompute = 0;
        long long index = 0;
        double smoothed = 1.0, sum = 16.0;

        void prepare (int lookaheadSamples, int neighbourhood)
        {
            L = lookaheadSamples;
            W = L + 2 * neighbourhood;
            dqVal.assign ((size_t) W + 1, 1.0);
            dqIdx.assign ((size_t) W + 1, 0);
            ring.assign ((size_t) L, 1.0);
        }
        void reset() noexcept
        {
            std::fill (ring.begin(), ring.end(), 1.0);
            dqHead = dqCount = ringPos = sinceRecompute = 0;
            index = 0;
            smoothed = 1.0;
            sum = (double) L;
        }
        double step (double r, double relCoef) noexcept
        {
            const int cap = W + 1;
            // minimum kroczące z ostatnich W = L + 2K wartości r
            while (dqCount > 0)
            {
                const int back = (dqHead + dqCount - 1) % cap;
                if (dqVal[(size_t) back] >= r) --dqCount; else break;
            }
            const int slot = (dqHead + dqCount) % cap;
            dqVal[(size_t) slot] = r;
            dqIdx[(size_t) slot] = index;
            ++dqCount;
            while (dqIdx[(size_t) dqHead] <= index - W) { dqHead = (dqHead + 1) % cap; --dqCount; }
            const double m = dqVal[(size_t) dqHead];
            ++index;

            // powrót (release) tylko w górę, zawsze ≤ m
            if (m <= smoothed || m - smoothed < 1.0e-12) smoothed = m;
            else smoothed = m + (smoothed - m) * relCoef;

            // średnia krocząca z L wartości
            sum += smoothed - ring[(size_t) ringPos];
            ring[(size_t) ringPos] = smoothed;
            ringPos = (ringPos + 1) % L;
            if (++sinceRecompute >= L)
            {
                sinceRecompute = 0;
                double s = 0.0;
                for (double v : ring) s += v;
                sum = s;
            }
            return std::min (1.0, sum / (double) L);
        }
    };

    double fs = 48000.0, releaseCoef = 0.0;
    int lookahead = 48;
    IntersamplePeakDetector detector[kMaxChannels];
    DelayLine audioDelay[kMaxChannels];
    double prevInterval[kMaxChannels] {};
    GainGroup groups[kMaxChannels];
    double lastMaxGr = 1.0;
};
} // namespace mateo::dsp
