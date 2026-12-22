// Mateo Clipper Pro – silnik DSP (cały tor sygnału, 64-bit double, bez JUCE).
//
// Input Trim → miernik wejścia → rozdział:
//   SUCHY: kopia sprzed oversamplingu, opóźniona o latencję toru mokrego
//   MOKRY: upsampling → GOLD → ALCHEMIA → CLIPPER (+ FILTR CLIP) → downsampling → BOX TONE
//          → ANTI-OVERSHOOT → KOMP. UNITY
// → mikser SUCHY/MOKRY (+ DELTA) → Output Trim → miernik wyjścia → OBEJŚCIE (przenikanie, bit w bit)
#pragma once

#include "Alchemia.h"
#include "AntiOvershoot.h"
#include "BoxTone.h"
#include "Curves.h"
#include "DspCommon.h"
#include "Meters.h"
#include "Oversampling.h"

#include <atomic>
#include <vector>

namespace mateo::dsp
{
// Wartości parametrów w jednostkach naturalnych (procesor wtyczki czyta je z APVTS raz na blok).
struct EngineParams
{
    double inTrimDb = 0.0, outTrimDb = 0.0;
    bool   trimLink = false;
    double trimOffsetDb = 0.0;

    int    clipMode = 1;          // 0 WYŁ., 1 CLASSIC, 2 MODERN, 3 HARD
    double ceilingDb = 0.0;       // 0 … −24 dBFS
    bool   clipFilter = false;

    double goldPercent = 0.0;     // 0 … 100
    int    goldRange = 0;         // 0 PEŁNY (6 dB), 1 ŁAGODNY (2.5 dB)
    int    goldCharacter = 0;     // 0 CLASSIC, 1 MODERN
    bool   goldUnity = false;

    double alchemyPercent = 0.0;  // 0 … 100
    int    alchemyMode = 0;       // 0 = 1.0, 1 = 2.0

    bool   boxOn = false;
    int    boxMode = 1;           // 0 FLAT, 1 CLASSIC, 2 MODERN

    double dryDb = -60.0, wetDb = 0.0; // −60 = −∞
    bool   mixLink = false;
    double mixOffsetDb = 0.0;
    bool   delta = false;
    bool   dryMute = false, wetMute = false;  // przyciski M
    double mixPercent = 100.0;                // MIKS RÓWNOLEGŁY 0–100 %
    bool   loudnessMatch = false;             // WYRÓWNAJ GŁOŚNOŚĆ – tylko odsłuch (nigdy przy eksporcie)

    int    osPhase = 0;           // 0 LINIOWA, 1 MINIMALNA
    int    osLive = 0;            // 0 HIGH, 1 PRISTINE, 2 EXTRA PRISTINE
    int    osRender = 2;
    bool   antiOvershoot = true;

    int    stereoMode = 0;        // 0 POŁĄCZONY, 1 L/P, 2 M/S
    bool   bypass = false;
};

struct TransportInfo
{
    bool   hasTime = false;
    double timeSeconds = 0.0;     // pozycja transportu DAW na początku bloku
};

// Odczyty dla interfejsu – zapisywane przez wątek audio, czytane przez wątek GUI (atomowo, bez blokad).
struct MeterState
{
    std::atomic<float> inPeak[2] { {0.0f}, {0.0f} };   // max |x| od ostatniego odczytu (liniowo)
    std::atomic<float> outPeak[2] { {0.0f}, {0.0f} };
    std::atomic<float> inMomentary { -200.0f }, inShortTerm { -200.0f }, inIntegrated { -200.0f };
    std::atomic<float> outMomentary { -200.0f }, outShortTerm { -200.0f }, outIntegrated { -200.0f };
    std::atomic<float> outTruePeak { 0.0f };           // max od ostatniego odczytu (liniowo)
    std::atomic<float> outTruePeakHold { 0.0f };       // max od resetu (liniowo)
    std::atomic<float> clipReductionDb { 0.0f };       // PRZYCIĘCIE – max od ostatniego odczytu
    std::atomic<float> aoReductionDb { 0.0f };         // anti-overshoot – max od ostatniego odczytu
    std::atomic<float> goldGainDb { 0.0f };            // bieżące wzmocnienie Gold (okno ~300 ms)
    std::atomic<float> alchemyAttDb { 0.0f };          // tłumienie Alchemii – max od ostatniego odczytu
    std::atomic<float> unityGainDb { 0.0f };           // bieżąca kompensacja Unity
    std::atomic<float> clipperInPeak { 0.0f };         // szczyt na wejściu clippera (do punktu na krzywej transferu)
    std::atomic<float> outVu { 0.0f };                 // VU wyjścia: równoważnik RMS sinusa, balistyka 300 ms (liniowo)
    std::atomic<float> clockMaxDb { 0.0f };            // ZEGAR CLIP – maksymalne obcięcie od resetu
    std::atomic<double> clockTimeSeconds { -1.0 };     // czas w utworze (−1 = brak pozycji DAW)
    std::atomic<int> latencySamples { 0 };
    std::atomic<int> osFactor { 1 };

    // Przebieg w czasie (przycisk FALA): szczyt co 5 ms – wejście clippera (po trimie) i wyjście; bufor pierścieniowy bez blokad.
    static constexpr int kWaveSize = 4096;
    std::atomic<float> waveIn[kWaveSize] {};
    std::atomic<float> waveOut[kWaveSize] {};
    std::atomic<float> waveGr[kWaveSize] {};          // PRZYCIĘCIE clippera w oknie (dB) – tryb „Animowana”
    std::atomic<unsigned> waveWrite { 0 };

    // Etap 3
    std::atomic<float> inVu { 0.0f };                  // VU wejścia (po trimie), jak outVu
    std::atomic<float> inRms { 0.0f }, outRms { 0.0f }; // RMS (τ 300 ms, max kanałów) – K-System
    std::atomic<float> loudnessMatchDb { 0.0f };       // bieżące wzmocnienie WYRÓWNAJ GŁOŚNOŚĆ (dB)
    std::atomic<bool>  loudnessMatchActive { false };  // false: wyłączone albo eksport offline
    std::atomic<float> rawShortTerm { -200.0f };       // LUFS (3 s) surowego wejścia – odniesienie wyrównania

    // Widmo (tryb FFT): suma kanałów /2 wejścia (po trimie) i wyjścia, ostatnie próbki
    static constexpr int kSpecSize = 8192;
    std::atomic<float> specIn[kSpecSize] {};
    std::atomic<float> specOut[kSpecSize] {};
    std::atomic<unsigned> specWrite { 0 };
};

class Engine
{
public:
    static constexpr int kChunk = 256;
    static constexpr int kMaxChannels = 2;
    static constexpr double kMinusInfDb = -60.0;
    static constexpr int kFadeSamples = 128;

    void prepare (double sampleRate, int numChannels);
    void reset();

    void process (double* const* channels, int numChannels, int numSamples,
                  const EngineParams& p, const TransportInfo& t, bool nonRealtime) noexcept;

    // Latencja zgłaszana do DAW: stała dla odsłuchu i eksportu (krótszy tor jest dopełniany opóźnieniem).
    int reportedLatency (const EngineParams& p) const noexcept;
    int stagesForLevel (int level) const noexcept;
    int osLatencyInt (int stages, OsPhase phase) const noexcept;

    int    getActiveStages() const noexcept { return active.stages; }
    double getSampleRate() const noexcept { return fs; }
    int    getBoxLatency() const noexcept { return box.latency(); }
    int    getAoLatency() const noexcept { return ao.latency(); }
    int    getActiveLatency() const noexcept { return active.latency; }
    int    getClipLookahead() const noexcept { return clipLookahead; }

    MeterState& meters() noexcept { return meterState; }
    void requestClipClockReset() noexcept { clockResetRequest.store (true); }
    void requestLoudnessReset() noexcept { loudnessResetRequest.store (true); }

    // Tylko testy: wymuszenie liczby etapów 2× (0 = 1×, … 4 = 16×), −1 = normalnie.
    void setForcedStages (int s) noexcept { forcedStages = s; }

private:
    struct Topology
    {
        int stages = -1;
        OsPhase phase = OsPhase::Linear;
        int stereo = 0;
        int latency = 0;
        bool operator!= (const Topology& o) const noexcept
        {
            return stages != o.stages || phase != o.phase || stereo != o.stereo || latency != o.latency;
        }
    };

    Topology desiredTopology (const EngineParams& p, int numCh, bool nonRealtime) const noexcept;
    void applyTopology (const Topology& t) noexcept;
    void setTargets (const EngineParams& p, int numCh, bool immediate) noexcept;
    void processChunk (double* const* io, int numCh, int n, int blockOffset, const TransportInfo& t) noexcept;
    void runOversampled (double* const* os, int numCh, int nBase) noexcept;

    double fs = 48000.0, osRate = 48000.0;
    int prepared = 0;
    int forcedStages = -1;
    bool immediateConfig = true;

    Topology active;
    enum class Fade { None, Out, In } fadeState = Fade::None;
    int fadePos = 0;

    // parametry bieżące
    ClipMode clipModeTarget = ClipMode::Classic;
    int stereoNow = 0;
    bool aoEnabled = true;
    bool boxOnNow = false;
    int boxModeNow = 1;

    // rampy w częstotliwości bazowej
    LinearRamp rIn, rOut, rDry, rWet, rDelta, rMix, rBypass, rUnity;
    // rampy w częstotliwości oversamplingu
    LinearRamp rCeil, rGoldAmt, rGoldMax, rGoldChar, rAlchAmt, rAlchMode, rClipFilter;
    ClipMode clipCur = ClipMode::Classic, clipFrom = ClipMode::Classic;
    int clipFadePos = -1, clipFadeLen = 1;
    double ceilingBaseLin = 1.0;

    // moduły
    UpChain up[kMaxChannels];
    DownChain downWet[kMaxChannels], downRef[kMaxChannels];
    Alchemia alchemia;
    Alchemia::Envelope alchEnv[kMaxChannels];
    bool alchActive = false;
    // FILTR CLIP / LPF: dolnoprzepustowe wygładzenie sygnału redukcji clippera (wyprzedzenie ok. 0.1 ms)
    int clipLookahead = 4;                 // w próbkach bazowych (stałe dla danej fs)
    MinBoxSmoother clipSmooth[kMaxChannels];
    DelayLine clipSigDelay[kMaxChannels], clipReqDelay[kMaxChannels];
    BoxTone box;
    AntiOvershoot ao;
    DelayLine dryDelay[kMaxChannels], bypassDelay[kMaxChannels], refDelay[kMaxChannels], wetPad[kMaxChannels];
    int padSamples = 0;

    // KOMP. UNITY i odczyt Gold
    double unityEin = 0.0, unityEout = 0.0, unityAlpha = 0.0, unityComp = 1.0;
    double dispEin = 0.0, dispEout = 0.0, dispAlpha = 0.0;

    // mierniki
    LoudnessMeter inLoud, outLoud, rawLoud;
    TruePeakMeter outTp;
    MeterState meterState;
    std::atomic<bool> clockResetRequest { false }, loudnessResetRequest { false };
    double clockMaxDb = 0.0;
    double vu1[kMaxChannels] {}, vu2[kMaxChannels] {}, vuCoef = 0.0;
    double waveAccIn = 0.0, waveAccOut = 0.0, waveAccGr = 0.0;
    double vuIn1[kMaxChannels] {}, vuIn2[kMaxChannels] {};
    double msIn[kMaxChannels] {}, msOut[kMaxChannels] {}, rmsCoef = 0.0;
    bool lmWanted = false, nonRealtimeNow = false;
    double lmGain = 1.0, lmTarget = 1.0, lmCoef = 0.0;
    int waveCount = 0, waveLen = 220;

    // statystyki bloku z pętli oversamplingu
    double chunkMaxGr = 1.0, chunkMaxAlch = 0.0, chunkClipperIn = 0.0;
    int chunkMaxGrIndex = 0;

    // bufory robocze (alokowane w prepare)
    std::vector<double> raw[kMaxChannels], xin[kMaxChannels], wetIn[kMaxChannels], wet[kMaxChannels],
                        ref[kMaxChannels], dry[kMaxChannels], rawDel[kMaxChannels];
    std::vector<double> gIn, gOut, gDry, gWet, gDelta, gMix, gBypass, gUnity, gFade, unityPerSample;
};
} // namespace mateo::dsp
