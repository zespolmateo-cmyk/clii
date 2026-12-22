// Mateo Clipper Pro – interpolator wielofazowy (detekcja szczytów międzypróbkowych).
// Używany przez anti-overshoot i miernik TRUE PEAK.
#pragma once

#include "DspCommon.h"
#include "FirDesign.h"
#include <vector>

namespace mateo::dsp
{
class PolyphaseInterpolator
{
public:
    void prepare (int newFactor, int newTapsPerPhase, double kaiserB)
    {
        factor = std::max (1, newFactor);
        taps   = std::max (2, newTapsPerPhase & ~1);
        phases.assign ((size_t) factor, {});
        if (factor > 1)
        {
            const auto h = firdesign::interpolatorPrototype (factor, taps, kaiserB);
            for (int j = 0; j < factor; ++j)
                for (int t = 0; t * factor + j < (int) h.size(); ++t)
                    phases[(size_t) j].push_back (h[(size_t) (t * factor + j)]);
        }
        else
        {
            phases[0].assign ((size_t) taps + 1, 0.0);
            phases[0][(size_t) taps / 2] = 1.0;
        }
        hist.prepare (taps + 1);
    }

    void reset() noexcept { hist.reset(); }
    int getFactor() const noexcept { return factor; }
    int getDelay() const noexcept { return taps / 2; }

    // out[j] = wartość w chwili (n − delay) + j/factor, j = 0..factor−1. out[0] jest dokładnie x[n − delay].
    void process (double x, double* out) noexcept
    {
        hist.push (x);
        const double* d = hist.data();
        out[0] = d[taps / 2];
        for (int j = 1; j < factor; ++j)
        {
            const auto& c = phases[(size_t) j];
            out[j] = dot (c.data(), d, (int) c.size());
        }
    }

private:
    int factor = 1, taps = 2;
    std::vector<std::vector<double>> phases;
    History hist;
};

// Detektor szczytu międzypróbkowego: interpolacja factor× + paraboliczne doprecyzowanie wierzchołka.
// process(x) zwraca szczyt |x(t)| w przedziale [τ, τ+1), τ = n − getDelay().
class IntersamplePeakDetector
{
public:
    static constexpr int kMaxFactor = 16;

    void prepare (int factor, int tapsPerPhase, double kaiserB)
    {
        interp.prepare (std::min (factor, kMaxFactor), tapsPerPhase, kaiserB);
        reset();
    }
    void reset() noexcept
    {
        interp.reset();
        std::fill (std::begin (prev), std::end (prev), 0.0);
        std::fill (std::begin (cur), std::end (cur), 0.0);
        prevLeft = 0.0;
    }
    int getDelay() const noexcept { return interp.getDelay() + 1; }
    int getFactor() const noexcept { return interp.getFactor(); }

    double process (double x) noexcept
    {
        const int f = interp.getFactor();
        interp.process (x, cur);
        double best = 0.0;
        for (int j = 0; j < f; ++j)
        {
            const double v = std::abs (prev[j]);
            const double l = j == 0 ? std::abs (prevLeft) : std::abs (prev[j - 1]);
            const double r = j == f - 1 ? std::abs (cur[0]) : std::abs (prev[j + 1]);
            double pk = v;
            if (v >= l && v >= r)
            {
                const double den = l - 2.0 * v + r;
                if (den < 0.0) pk = v - (l - r) * (l - r) / (8.0 * den);
            }
            best = std::max (best, pk);
        }
        prevLeft = prev[f - 1];
        std::copy (cur, cur + f, prev);
        return best;
    }

private:
    PolyphaseInterpolator interp;
    double prev[kMaxFactor] {}, cur[kMaxFactor] {};
    double prevLeft = 0.0;
};
} // namespace mateo::dsp
