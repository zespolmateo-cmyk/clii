// Mateo Clipper Pro – projektowanie filtrów FIR (wywoływane tylko poza wątkiem audio).
#pragma once

#include "DspCommon.h"
#include <functional>
#include <vector>

namespace mateo::dsp::firdesign
{
double besselI0 (double x);
double kaiserBeta (double attenuationDb);
std::vector<double> kaiserWindow (int length, double beta);

// Rząd (indeks środka M) filtru półpasmowego dla zadanej szerokości pasma przejściowego
// (znormalizowanej do częstotliwości próbkowania etapu) i tłumienia.
int halfbandCentre (double transitionWidth, double attenuationDb);

// Filtr półpasmowy o fazie liniowej, długość 2M+1, wzmocnienie DC = 1.
std::vector<double> halfband (int centre, double attenuationDb);

// Wersja minimalnofazowa o tej samej charakterystyce amplitudowej (metoda homomorficzna / cepstrum).
std::vector<double> minimumPhase (const std::vector<double>& h, int fftOrder = 16, double floorDb = -160.0);

// FIR o fazie liniowej (długość nieparzysta) z zadanej charakterystyki amplitudowej mag(fHz).
std::vector<double> frequencySampled (int length, const std::function<double (double)>& mag,
                                      double sampleRate, double kaiserB, int gridOrder = 15);

// Prototyp interpolatora wielofazowego factor×, tapsPerPhase współczynników na fazę.
// Długość factor*tapsPerPhase+1, faza 0 jest czystym opóźnieniem o tapsPerPhase/2 próbek.
std::vector<double> interpolatorPrototype (int factor, int tapsPerPhase, double kaiserB);

double dcGroupDelay (const std::vector<double>& h);
double magnitudeAt (const std::vector<double>& h, double cyclesPerSample);
} // namespace mateo::dsp::firdesign
