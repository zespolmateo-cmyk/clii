// Mateo Clipper Pro – BOX TONE: subtelny kontur góry w fazie liniowej + filtr ultradźwiękowy.
// Płasko poniżej 1 kHz. FIR symetryczny (faza liniowa), latencja stała niezależnie od trybu i włączenia.
#pragma once

#include "DspCommon.h"
#include "FirDesign.h"
#include <vector>

namespace mateo::dsp
{
enum class BoxMode { Flat = 0, Classic = 1, Modern = 2 };

class BoxTone
{
public:
    static constexpr int kMaxChannels = 2;
    static constexpr int kNumModes = 3;

    // Docelowa charakterystyka amplitudowa (liniowo) – wspólna dla projektowania i testów.
    static double targetMagnitude (BoxMode m, double f)
    {
        // filtr ultradźwiękowy: płasko do 20 kHz, łagodne zejście (kosinus) do zera przy 32 kHz
        double us = 1.0;
        if (f > 32000.0) us = 0.0;
        else if (f > 20000.0) us = 0.5 * (1.0 + std::cos (kPi * (f - 20000.0) / 12000.0));

        switch (m)
        {
            case BoxMode::Flat:
                return us;
            case BoxMode::Classic: // łagodny LPF (charakterystyka 1. rzędu, fc = 30 kHz)
                return us / std::sqrt (1.0 + (f / 30000.0) * (f / 30000.0));
            case BoxMode::Modern:
            {
                // delikatny kontur: +1.0 dB narastające (kosinus) między 5 a 11 kHz (środek ok. 8 kHz)
                double liftDb = 0.0;
                if (f >= 11000.0) liftDb = 1.0;
                else if (f > 5000.0) liftDb = 0.5 * (1.0 - std::cos (kPi * (f - 5000.0) / 6000.0));
                const double lpf = 1.0 / std::sqrt (1.0 + (f / 28000.0) * (f / 28000.0)); // lekki LPF
                return us * dbToGain (liftDb) * lpf;
            }
        }
        return us;
    }

    static int lengthFor (double fs) noexcept { return fs <= 50000.0 ? 255 : (fs <= 100000.0 ? 511 : 1023); }

    void prepare (double sampleRate, int maxChunk)
    {
        fs = sampleRate;
        len = lengthFor (fs);
        for (int m = 0; m < kNumModes; ++m)
            coeffs[m] = firdesign::frequencySampled (len, [m] (double f) { return targetMagnitude ((BoxMode) m, f); }, fs, 7.0);
        for (auto& h : hist) h.prepare (len);
        xfade.assign ((size_t) maxChunk, 0.0);
        fadeLen = std::max (1, (int) std::lround (0.02 * fs));
        reset();
    }

    void reset() noexcept
    {
        for (auto& h : hist) h.reset();
        fadePos = -1;
        initialised = false;
    }

    int latency() const noexcept { return (len - 1) / 2; }
    const std::vector<double>& coefficients (BoxMode m) const noexcept { return coeffs[(int) m]; }

    // Wywołać raz na blok (przed processChannel). Zmiany włącz/tryb przechodzą płynnym przenikaniem 20 ms.
    void beginChunk (int n, bool enabled, int mode) noexcept
    {
        const int wanted = enabled ? clampv (mode, 0, kNumModes - 1) : -1; // -1 = samo opóźnienie
        if (! initialised) { cur = from = wanted; initialised = true; }
        if (fadePos < 0 && wanted != cur)
        {
            from = cur;
            cur = wanted;
            fadePos = 0;
        }
        chunkFading = fadePos >= 0;
        if (chunkFading)
        {
            for (int i = 0; i < n; ++i)
                xfade[(size_t) i] = std::min (1.0, (double) (fadePos + i + 1) / (double) fadeLen);
            fadePos += n;
            if (fadePos >= fadeLen) fadePos = -1;
        }
    }

    void processChannel (int ch, const double* in, double* out, int n) noexcept
    {
        auto& h = hist[ch];
        const int mid = latency();
        for (int i = 0; i < n; ++i)
        {
            h.push (in[i]);
            const double* d = h.data();
            const double yc = cur < 0 ? d[mid] : dot (coeffs[cur].data(), d, len);
            if (chunkFading)
            {
                const double yp = from < 0 ? d[mid] : dot (coeffs[from].data(), d, len);
                out[i] = yp + (yc - yp) * xfade[(size_t) i];
            }
            else
                out[i] = yc;
        }
    }

private:
    double fs = 48000.0;
    int len = 255;
    std::vector<double> coeffs[kNumModes];
    History hist[kMaxChannels];
    std::vector<double> xfade;
    int fadeLen = 960, fadePos = -1;
    int cur = -1, from = -1;
    bool initialised = false, chunkFading = false;
};
} // namespace mateo::dsp
