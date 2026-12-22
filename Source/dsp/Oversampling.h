// Mateo Clipper Pro – oversampling kaskadą etapów 2× (filtry półpasmowe), faza liniowa lub minimalna.
#pragma once

#include "DspCommon.h"
#include <vector>

namespace mateo::dsp
{
enum class OsPhase { Linear = 0, Minimum = 1 };
constexpr int kMaxOsStages = 4; // do 16×

struct PolyComponent
{
    int offset = 0;
    std::vector<double> c;
    int len() const noexcept { return (int) c.size(); }
};

struct HalfbandStageDesign
{
    std::vector<double> h;     // prototyp (DC = 1), częstotliwość etapu = 2× wejście
    PolyComponent up[2];       // fazy parzysta / nieparzysta (współczynniki × 2)
    PolyComponent down[2];     // strumień parzysty / nieparzysty
    double groupDelay = 0.0;   // opóźnienie grupowe przy DC, w próbkach etapu
    int historyLength = 1;
};

// Projekty filtrów (niezależne od częstotliwości próbkowania) – liczone raz, poza wątkiem audio.
class OversamplingDesigns
{
public:
    static const OversamplingDesigns& instance();

    const HalfbandStageDesign& stage (int k, OsPhase p) const { return designs[(int) p][k - 1]; }

    // Opóźnienie całego toru góra+dół w próbkach bazowych (dla fazy minimalnej ułamkowe, przy DC).
    double latency (int numStages, OsPhase p) const;
    int historyLength (int k) const;

    static constexpr double kPassbandEdge = 0.4535; // 20 kHz przy 44.1 kHz (znormalizowane do fs bazowej)
    static constexpr double kAttenuationDb = 120.0;

private:
    OversamplingDesigns();
    HalfbandStageDesign designs[2][kMaxOsStages];
};

class UpStage
{
public:
    void prepare (int historyLen) { hist.prepare (historyLen); }
    void setDesign (const HalfbandStageDesign* d) noexcept { design = d; hist.reset(); }
    void reset() noexcept { hist.reset(); }
    void process (const double* in, double* out, int n) noexcept;

private:
    const HalfbandStageDesign* design = nullptr;
    History hist;
};

class DownStage
{
public:
    void prepare (int historyLen) { he.prepare (historyLen); ho.prepare (historyLen); }
    void setDesign (const HalfbandStageDesign* d) noexcept { design = d; reset(); }
    void reset() noexcept { he.reset(); ho.reset(); lastOdd = 0.0; }
    void process (const double* in, double* out, int n) noexcept; // in: 2n, out: n

private:
    const HalfbandStageDesign* design = nullptr;
    History he, ho;
    double lastOdd = 0.0;
};

class UpChain
{
public:
    void prepare (int maxChunk);
    void configure (int numStages, OsPhase phase) noexcept;
    void reset() noexcept;
    int getFactor() const noexcept { return 1 << numStages; }
    double* process (const double* in, int n) noexcept; // zwraca wewnętrzny bufor n*factor

private:
    int numStages = 0;
    UpStage stages[kMaxOsStages];
    std::vector<double> buf[kMaxOsStages + 1];
};

class DownChain
{
public:
    void prepare (int maxChunk);
    void configure (int numStages, OsPhase phase) noexcept;
    void reset() noexcept;
    void process (const double* osIn, double* out, int n) noexcept;

private:
    int numStages = 0;
    DownStage stages[kMaxOsStages];
    std::vector<double> buf[kMaxOsStages];
};
} // namespace mateo::dsp
