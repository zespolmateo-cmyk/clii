// Mateo Clipper Pro – ALCHEMIA: dynamiczny procesor „taśmowy”.
// Gdy sygnał zbliża się do sufitu, tłumi wybrane pasma środka (dzwon) i góry (półka 1. rzędu).
// Poniżej progu wyjście jest dokładnie równe wejściu (korekcja = 0).
//
// Postać równoległa: y = x + kb·BP(x) + ks·HP(x), kb,ks ≤ 0, filtry o stałych współczynnikach –
// zmienia się tylko skalar, więc modulacja nie wprowadza artefaktów przełączania współczynników.
#pragma once

#include "DspCommon.h"

namespace mateo::dsp
{
struct AlchemiaModeConfig
{
    double nominalDb;            // maksymalne tłumienie trybu (odczyt na ekranie)
    double bellHz, bellQ, bellShare;
    double shelfHz, shelfShare;  // udział pasma w tłumieniu nominalnym (dobrane pomiarem, test_alchemia)
    double attackMs, releaseMs, thresholdDb;
};

class Alchemia
{
public:
    static constexpr int kMaxChannels = 2;
    static constexpr AlchemiaModeConfig kModes[2] = {
        // TRYB 1.0 – łagodny: maks. ok. 1 dB
        { 1.0, 2800.0, 0.9, 0.92, 8000.0, 0.92, 2.0, 120.0, -6.0 },
        // TRYB 2.0 – maks. ok. 2 dB, szybszy detektor
        { 2.0, 3400.0, 1.1, 0.96, 9000.0, 0.96, 0.5, 60.0, -6.0 },
    };

    struct Envelope
    {
        double e[2] = { 0.0, 0.0 };
    };

    void configure (double osRate) noexcept
    {
        rate = osRate;
        for (int m = 0; m < 2; ++m)
        {
            const auto& cfg = kModes[m];
            for (int c = 0; c < kMaxChannels; ++c)
            {
                bell[m][c].setBandpass (rate, cfg.bellHz, cfg.bellQ);
                shelf[m][c].setHighpass (rate, cfg.shelfHz);
            }
            attCoef[m]  = std::exp (-1.0 / (cfg.attackMs * 0.001 * rate));
            relCoef[m]  = std::exp (-1.0 / (cfg.releaseMs * 0.001 * rate));
            threshold[m] = dbToGain (cfg.thresholdDb);
        }
        reset();
    }

    void reset() noexcept
    {
        for (int m = 0; m < 2; ++m)
            for (int c = 0; c < kMaxChannels; ++c) { bell[m][c].reset(); shelf[m][c].reset(); }
    }

    // a = poziom / sufit (detektor wspólny lub na kanał)
    void updateEnvelope (Envelope& env, double a) const noexcept
    {
        for (int m = 0; m < 2; ++m)
        {
            const double k = a > env.e[m] ? attCoef[m] : relCoef[m];
            env.e[m] = a + (env.e[m] - a) * k;
        }
    }

    // Tłumienie (dB, wartość dodatnia) dla trybu m przy danej obwiedni i ilości 0..1.
    double attenuationDb (const Envelope& env, int m, double amount01) const noexcept
    {
        const double t0 = threshold[m];
        const double d = clampv ((env.e[m] - t0) / (1.0 - t0), 0.0, 1.0);
        const double s = d * d * (3.0 - 2.0 * d);
        return kModes[m].nominalDb * amount01 * s;
    }

    struct Gains
    {
        double kb[2] = { 0.0, 0.0 }, ks[2] = { 0.0, 0.0 };
    };

    static Gains gainsFor (double att0, double att1) noexcept
    {
        Gains g;
        const double att[2] = { att0, att1 };
        for (int m = 0; m < 2; ++m)
        {
            g.kb[m] = att[m] > 0.0 ? dbToGain (-att[m] * kModes[m].bellShare) - 1.0 : 0.0;
            g.ks[m] = att[m] > 0.0 ? dbToGain (-att[m] * kModes[m].shelfShare) - 1.0 : 0.0;
        }
        return g;
    }

    // modeMix: 0 = TRYB 1.0, 1 = TRYB 2.0 (płynne przejście)
    double processChannel (int c, double x, const Gains& g, double modeMix) noexcept
    {
        const double b0 = bell[0][c].process (x), s0 = shelf[0][c].process (x);
        const double b1 = bell[1][c].process (x), s1 = shelf[1][c].process (x);
        const double corr0 = g.kb[0] * b0 + g.ks[0] * s0;
        const double corr1 = g.kb[1] * b1 + g.ks[1] * s1;
        return x + (1.0 - modeMix) * corr0 + modeMix * corr1;
    }

private:
    double rate = 48000.0;
    Biquad bell[2][kMaxChannels];
    OnePole shelf[2][kMaxChannels];
    double attCoef[2] {}, relCoef[2] {}, threshold[2] {};
};
} // namespace mateo::dsp
