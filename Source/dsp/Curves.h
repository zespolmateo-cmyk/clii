// Mateo Clipper Pro – krzywe clippera (CLASSIC / MODERN / HARD) i krzywa GOLD.
// Wszystkie krzywe działają na sygnale znormalizowanym do sufitu: u = |x| / sufit.
#pragma once

#include "DspCommon.h"

namespace mateo::dsp
{
enum class ClipMode { Off = 0, Classic = 1, Modern = 2, Hard = 3 };

struct ClipCurve
{
    // CLASSIC: średnie kolano od −3 dB poniżej sufitu, nasycenie tanh (ciągła pochodna, asymptota = sufit).
    static constexpr double kClassicKnee = 0.70794578438413791; // −3 dB
    // MODERN: szersze, łagodniejsze kolano od −6 dB, krzywa algebraiczna (wolniej dochodzi do sufitu).
    static constexpr double kModernKnee  = 0.50118723362727224; // −6 dB
    static constexpr double kModernP     = 2.5;

    static double kneeStart (ClipMode m) noexcept
    {
        switch (m)
        {
            case ClipMode::Classic: return kClassicKnee;
            case ClipMode::Modern:  return kModernKnee;
            case ClipMode::Hard:    return 1.0;
            case ClipMode::Off:     return 1.0e300;
            default:                return 1.0e300;
        }
    }

    // u >= 0, wynik >= 0, wynik <= 1 dla trybów aktywnych.
    static double shape (ClipMode m, double u) noexcept
    {
        switch (m)
        {
            case ClipMode::Hard:
                return u < 1.0 ? u : 1.0;
            case ClipMode::Classic:
            {
                constexpr double k = kClassicKnee;
                if (u <= k) return u;
                return k + (1.0 - k) * std::tanh ((u - k) / (1.0 - k));
            }
            case ClipMode::Modern:
            {
                constexpr double k = kModernKnee;
                if (u <= k) return u;
                const double z = (u - k) / (1.0 - k);
                const double zp = z * z * std::sqrt (z); // z^2.5
                return k + (1.0 - k) * z / std::pow (1.0 + zp, 1.0 / kModernP);
            }
            case ClipMode::Off:
                return u;
            default:
                return u;
        }
    }
};

enum class GoldCharacter { Classic = 0, Modern = 1 };

struct GoldCurve
{
    static constexpr double kFullDb   = 6.0; // tryb pełny
    static constexpr double kGentleDb = 2.5; // tryb łagodny (masteringowy)

    // Waga podbicia w(a): w(0)=1, w(1)=0, w'(1)=0 (gładkie przejście w 0 dB przy suficie).
    // CLASSIC: (1−a²)²  – podbicie rozłożone na cały zakres, większa gęstość.
    // MODERN:  (1−a)³   – podbicie skupione na najcichszych partiach, głośna treść prawie nietknięta.
    static double weight (GoldCharacter c, double a) noexcept
    {
        if (a >= 1.0) return 0.0;
        if (c == GoldCharacter::Classic)
        {
            const double t = 1.0 - a * a;
            return t * t;
        }
        const double t = 1.0 - a;
        return t * t * t;
    }

    static double gainDb (GoldCharacter c, double maxDb, double amount01, double a) noexcept
    {
        return maxDb * amount01 * weight (c, a);
    }
};

// Statyczna krzywa transferu toru mokrego (GOLD → CLIPPER) dla ekranu „Krzywa transferu”.
// Wejście i wyjście liniowo (amplituda). Alchemia (dynamiczna, zależna od częstotliwości) nie jest częścią krzywej.
inline double staticTransfer (int clipMode, double ceilingDb, double goldPercent, int goldRange, int goldCharacter, double inLin) noexcept
{
    const double c = dbToGain (ceilingDb);
    const double a = std::abs (inLin) / c;
    double g = 1.0;
    if (goldPercent > 0.0 && a < 1.0)
        g = dbToGain (GoldCurve::gainDb ((GoldCharacter) goldCharacter, goldRange == 1 ? GoldCurve::kGentleDb : GoldCurve::kFullDb,
                                         goldPercent * 0.01, a));
    return ClipCurve::shape ((ClipMode) clipMode, a * g) * c;
}
} // namespace mateo::dsp
