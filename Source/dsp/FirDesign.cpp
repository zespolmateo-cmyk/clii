#include "FirDesign.h"
#include "FFT.h"

#include <cassert>
#include <complex>

namespace mateo::dsp::firdesign
{
double besselI0 (double x)
{
    double sum = 1.0, term = 1.0;
    const double y = x * x * 0.25;
    for (int k = 1; k < 500; ++k)
    {
        term *= y / ((double) k * (double) k);
        sum += term;
        if (term < sum * 1e-17) break;
    }
    return sum;
}

double kaiserBeta (double a)
{
    if (a > 50.0) return 0.1102 * (a - 8.7);
    if (a > 21.0) return 0.5842 * std::pow (a - 21.0, 0.4) + 0.07886 * (a - 21.0);
    return 0.0;
}

std::vector<double> kaiserWindow (int length, double beta)
{
    std::vector<double> w ((size_t) length, 1.0);
    if (length < 2) return w;
    const double denom = besselI0 (beta);
    for (int n = 0; n < length; ++n)
    {
        const double r = 2.0 * (double) n / (double) (length - 1) - 1.0;
        w[(size_t) n] = besselI0 (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / denom;
    }
    return w;
}

int halfbandCentre (double transitionWidth, double attenuationDb)
{
    const double nMinus1 = (attenuationDb - 7.95) / (2.285 * kTwoPi * transitionWidth);
    return std::max (3, (int) std::ceil (nMinus1 * 0.5));
}

std::vector<double> halfband (int centre, double attenuationDb)
{
    const int len = 2 * centre + 1;
    const auto w = kaiserWindow (len, kaiserBeta (attenuationDb));
    std::vector<double> h ((size_t) len, 0.0);
    double oddSum = 0.0;
    for (int n = 0; n < len; ++n)
    {
        const int k = n - centre;
        if (k == 0)            h[(size_t) n] = 0.5;
        else if ((k & 1) != 0) { h[(size_t) n] = std::sin (kPi * k * 0.5) / (kPi * k) * w[(size_t) n]; oddSum += h[(size_t) n]; }
    }
    // Suma współczynników nieparzystych dokładnie 0.5 -> wzmocnienie DC obu faz dokładnie 1.
    const double s = 0.5 / oddSum;
    for (int n = 0; n < len; ++n)
        if (n != centre) h[(size_t) n] *= s;
    return h;
}

std::vector<double> minimumPhase (const std::vector<double>& h, int fftOrder, double floorDb)
{
    using C = std::complex<double>;
    FFT fft (fftOrder);
    const int n = fft.size();
    std::vector<C> X ((size_t) n, C (0.0, 0.0));
    for (size_t i = 0; i < h.size(); ++i) X[i] = C (h[i], 0.0);
    fft.forward (X.data());

    const double floorMag = std::pow (10.0, floorDb / 20.0);
    for (auto& v : X) v = C (std::log (std::max (std::abs (v), floorMag)), 0.0);
    fft.inverse (X.data()); // cepstrum rzeczywiste

    // składanie cepstrum -> sygnał przyczynowy (minimalnofazowy)
    for (int i = 1; i < n / 2; ++i) X[(size_t) i] *= 2.0;
    for (int i = n / 2 + 1; i < n; ++i) X[(size_t) i] = C (0.0, 0.0);

    fft.forward (X.data());
    for (auto& v : X) v = std::exp (v);
    fft.inverse (X.data());

    std::vector<double> out (h.size());
    double sum = 0.0;
    for (size_t i = 0; i < h.size(); ++i) { out[i] = X[i].real(); sum += out[i]; }
    for (auto& v : out) v /= sum; // DC = 1
    return out;
}

std::vector<double> frequencySampled (int length, const std::function<double (double)>& mag,
                                      double sampleRate, double kaiserB, int gridOrder)
{
    using C = std::complex<double>;
    assert ((length & 1) == 1);
    FFT fft (gridOrder);
    const int n = fft.size();
    std::vector<C> X ((size_t) n);
    for (int k = 0; k <= n / 2; ++k)
    {
        const double f = sampleRate * (double) k / (double) n;
        X[(size_t) k] = C (mag (f), 0.0);
        if (k > 0 && k < n / 2) X[(size_t) (n - k)] = X[(size_t) k];
    }
    fft.inverse (X.data()); // odpowiedź zerofazowa, symetryczna wokół 0

    const int m = (length - 1) / 2;
    const auto w = kaiserWindow (length, kaiserB);
    std::vector<double> h ((size_t) length);
    for (int i = 0; i < length; ++i)
    {
        const int idx = ((i - m) % n + n) % n;
        h[(size_t) i] = X[(size_t) idx].real() * w[(size_t) i];
    }
    // wymuszenie idealnej symetrii i DC zgodnego z charakterystyką
    for (int i = 0; i < m; ++i)
    {
        const double avg = 0.5 * (h[(size_t) i] + h[(size_t) (length - 1 - i)]);
        h[(size_t) i] = h[(size_t) (length - 1 - i)] = avg;
    }
    double sum = 0.0;
    for (double v : h) sum += v;
    const double target = mag (0.0);
    for (auto& v : h) v *= target / sum;
    return h;
}

std::vector<double> interpolatorPrototype (int factor, int tapsPerPhase, double kaiserB)
{
    const int len = factor * tapsPerPhase + 1, c = factor * tapsPerPhase / 2;
    const auto w = kaiserWindow (len, kaiserB);
    std::vector<double> h ((size_t) len);
    for (int q = 0; q < len; ++q)
    {
        const double x = (double) (q - c) / (double) factor;
        h[(size_t) q] = (q == c ? 1.0 : std::sin (kPi * x) / (kPi * x)) * w[(size_t) q];
    }
    // każda faza o sumie dokładnie 1 (płaskie DC)
    for (int j = 1; j < factor; ++j)
    {
        double s = 0.0;
        for (int q = j; q < len; q += factor) s += h[(size_t) q];
        for (int q = j; q < len; q += factor) h[(size_t) q] /= s;
    }
    return h;
}

double dcGroupDelay (const std::vector<double>& h)
{
    double num = 0.0, den = 0.0;
    for (size_t i = 0; i < h.size(); ++i) { num += (double) i * h[i]; den += h[i]; }
    return num / den;
}

double magnitudeAt (const std::vector<double>& h, double f)
{
    double re = 0.0, im = 0.0;
    for (size_t i = 0; i < h.size(); ++i)
    {
        re += h[i] * std::cos (kTwoPi * f * (double) i);
        im -= h[i] * std::sin (kTwoPi * f * (double) i);
    }
    return std::sqrt (re * re + im * im);
}
} // namespace mateo::dsp::firdesign
