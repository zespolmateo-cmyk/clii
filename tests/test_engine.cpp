// Mateo Clipper Pro – testy całego toru: latencja, wyrównanie, sufit/true peak, aliasing, obejście,
// trimy, miks, stereo, Zegar Clip, alokacje, losowa automatyzacja.
#include "TestHelpers.h"

using namespace th;
using namespace mtest;

namespace
{
const double kRates[] = { 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0 };
const char* kLevelNames[] = { "HIGH", "PRISTINE", "EXTRA PRISTINE" };
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (latencja, "Zgłaszana latencja = zmierzona (każda konfiguracja)")
{
    note ("| fs | Faza | Poziom | Faktor | Zgłoszona | Zmierzona |\n|---|---|---|---|---|---|");
    for (double fs : kRates)
        for (int phase = 0; phase < 2; ++phase)
            for (int level = 0; level < 3; ++level)
                for (bool boxOn : { false, true })
                {
                    auto p = neutralParams();
                    p.clipMode = 1;                 // CLASSIC, sygnał poniżej kolana -> tor liniowy
                    p.osPhase = phase;
                    p.osLive = level;
                    p.osRender = level;
                    p.boxOn = boxOn;
                    p.boxMode = 0;                  // FLAT (symetryczny)
                    auto e = makeEngine (fs, 1);
                    const int reported = e->reportedLatency (p);
                    const int n = 16384;
                    Buffer in = makeBuffer (1, n);
                    double measured;
                    if (phase == 0)
                    {
                        in[0][1000] = 0.25;
                        auto out = run (*e, in, p);
                        int arg = 0;
                        for (int i = 0; i < n; ++i) if (std::abs (out[0][(size_t) i]) > std::abs (out[0][(size_t) arg])) arg = i;
                        measured = arg - 1000;
                        CHECK (arg - 1000 == reported, "faza liniowa: szczyt odpowiedzi impulsowej dokładnie w miejscu latencji");
                    }
                    else
                    {
                        in[0] = bandNoise (n, fs, std::min (2000.0, fs * 0.04), 7, 0.25);
                        auto out = run (*e, in, p);
                        measured = measureDelay (in[0], out[0], reported + 40, 2000, n - reported - 60);
                        CHECK (std::abs (measured - reported) <= 0.6, "faza minimalna: |zmierzona − zgłoszona| ≤ 0.6 próbki (opóźnienie przy niskich częstotliwościach)");
                    }
                    // stała latencja dla odsłuchu i eksportu
                    auto p2 = p; p2.osRender = 2; p2.osLive = 0;
                    auto p3 = p; p3.osRender = 0; p3.osLive = 2;
                    CHECK (e->reportedLatency (p2) == e->reportedLatency (p3), "latencja identyczna dla odsłuchu i eksportu");
                    if (! boxOn)
                        note ("| " + fmt (fs / 1000.0, 1) + " k | " + (phase == 0 ? "liniowa" : "minimalna") + " | " + kLevelNames[level]
                              + " | " + std::to_string (1 << e->stagesForLevel (level)) + "× | " + std::to_string (reported) + " | " + fmt (measured, 2) + " |");
                }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (delta_cisza, "Suchy i mokry wyrównane: przy wyłączonych modułach DELTA daje ciszę")
{
    double worst = 0.0;
    for (double fs : kRates)
        for (int phase = 0; phase < 2; ++phase)
            for (int level = 0; level < 3; ++level)
                for (int stereo = 0; stereo < 3; ++stereo)
                {
                    auto p = neutralParams();
                    p.delta = true;
                    p.osPhase = phase; p.osLive = level;
                    p.stereoMode = stereo;
                    const int n = (int) (fs * 0.25);
                    Buffer in = makeBuffer (2, n);
                    in[0] = bandNoise (n, fs, 15000.0, 1, 0.5);
                    in[1] = bandNoise (n, fs, 9000.0, 2, 0.4);
                    auto e = makeEngine (fs, 2);
                    auto out = run (*e, in, p);
                    worst = std::max ({ worst, maxAbs (out[0]), maxAbs (out[1]) });
                }
    note ("Maksymalna wartość wyjścia DELTA (wszystkie fs, fazy, poziomy, tryby stereo): " + (worst == 0.0 ? std::string ("dokładnie 0") : fmt (gainToDb (worst), 1) + " dBFS"));
    CHECK (worst <= 1e-15, "DELTA = cisza przy wyłączonych modułach");

    // wyrównanie czasowe suchy (bez oversamplingu) vs mokry, faza liniowa
    for (double fs : { 44100.0, 96000.0 })
    {
        const int n = (int) (fs * 0.5);
        Buffer in = makeBuffer (1, n);
        in[0] = bandNoise (n, fs, 12000.0, 3, 0.5);
        auto pw = neutralParams();
        auto pd = neutralParams(); pd.dryDb = 0.0; pd.wetDb = -60.0;
        auto e1 = makeEngine (fs, 1); auto e2 = makeEngine (fs, 1);
        auto ow = run (*e1, in, pw), od = run (*e2, in, pd);
        double res = 0.0;
        for (int i = 0; i < n; ++i) res = std::max (res, std::abs (ow[0][(size_t) i] - od[0][(size_t) i]));
        note ("Różnica suchy/mokry (szum do 12 kHz, faza liniowa, fs " + fmt (fs, 0) + "): " + fmt (gainToDb (res), 1) + " dBFS");
        CHECK (res < dbToGain (-100.0), "suchy i mokry wyrównane w czasie (różnica < −100 dBFS)");
    }
    // faza minimalna: wyrównanie przy niskich częstotliwościach
    {
        const double fs = 48000.0;
        const int n = (int) fs;
        Buffer in = makeBuffer (1, n);
        in[0] = sine (n, fs, 100.0, 0.5);
        auto pw = neutralParams(); pw.osPhase = 1;
        auto pd = pw; pd.dryDb = 0.0; pd.wetDb = -60.0;
        auto e1 = makeEngine (fs, 1); auto e2 = makeEngine (fs, 1);
        auto ow = run (*e1, in, pw), od = run (*e2, in, pd);
        double res = 0.0;
        for (int i = n / 2; i < n; ++i) res = std::max (res, std::abs (ow[0][(size_t) i] - od[0][(size_t) i]));
        note ("Faza minimalna, sinus 100 Hz −6 dBFS: różnica suchy/mokry " + fmt (gainToDb (res), 1) + " dBFS (faza minimalna z definicji nie jest liniowa – DELTA korzysta z toru odniesienia, więc mimo to daje ciszę).");
        CHECK (res < dbToGain (-40.0), "faza minimalna: wyrównanie przy 100 Hz lepsze niż −40 dBFS");
    }
}

// ---------------------------------------------------------------------------------------------
namespace
{
std::vector<double> stressSignal (int n, double fs, unsigned seed, double amp)
{
    std::mt19937 rng (seed);
    std::uniform_real_distribution<double> u (-1.0, 1.0);
    std::vector<double> v ((size_t) n, 0.0);
    const double freqs[] = { 55.0, 440.0, 3100.0, 9700.0, 15300.0, 19100.0 };
    for (int i = 0; i < n; ++i)
    {
        double s = 0.0;
        for (double f : freqs) if (f < fs * 0.45) s += std::sin (kTwoPi * f * i / fs + f);
        v[(size_t) i] = s / 6.0;
    }
    // impulsy i fragmenty naprzemienne (najgorszy przypadek dla szczytów międzypróbkowych)
    for (int k = 0; k < 40; ++k)
    {
        const int pos = (int) ((0.05 + 0.9 * (k / 40.0)) * n);
        if (k % 3 == 0) v[(size_t) pos] += 2.0 * (k % 2 ? 1 : -1);
        else if (k % 3 == 1) for (int j = 0; j < 16 && pos + j < n; ++j) v[(size_t) (pos + j)] += (j % 2 ? 1.0 : -1.0);
        else for (int j = 0; j < 400 && pos + j < n; ++j) v[(size_t) (pos + j)] += u (rng);
    }
    const double m = maxAbs (v);
    for (auto& x : v) x *= amp / m;
    return v;
}
}

TEST_CASE (sufit_true_peak, "Po anti-overshoot true peak toru mokrego ≤ sufit (każdy oversampling, każda fs)")
{
    note ("Sygnał: wielotony + impulsy + fragmenty naprzemienne + szum, +12 dB ponad sufit; CLASSIC, Filtr Clip wł., Box Tone MODERN wł. (najtrudniejszy przypadek).\nTolerancja: +0.1 dB.\n\n| fs | Faza | Poziom | Sufit | True peak BS.1770 | Szczyt odniesienia 32× |\n|---|---|---|---|---|---|");
    double worstOver = -100.0;
    for (double fs : kRates)
        for (int phase = 0; phase < 2; ++phase)
            for (int level = 0; level < 3; ++level)
                for (double ceilDb : { 0.0, -6.0 })
                {
                    auto p = neutralParams();
                    p.clipMode = 1; p.ceilingDb = ceilDb; p.clipFilter = true;
                    p.boxOn = true; p.boxMode = 2;
                    p.goldPercent = 50.0; p.alchemyPercent = 50.0;
                    p.osPhase = phase; p.osLive = level;
                    const int n = (int) (fs * 0.4);
                    Buffer in = makeBuffer (2, n);
                    in[0] = stressSignal (n, fs, 11, dbToGain (ceilDb + 12.0));
                    in[1] = stressSignal (n, fs, 12, dbToGain (ceilDb + 12.0));
                    auto e = makeEngine (fs, 2);
                    auto out = run (*e, in, p);
                    const double tp = gainToDb (truePeakBs1770 (out, fs));
                    const double refp = gainToDb (std::max (referencePeak (out[0]), referencePeak (out[1])));
                    worstOver = std::max (worstOver, tp - ceilDb);
                    note ("| " + fmt (fs / 1000.0, 1) + " k | " + (phase == 0 ? "lin." : "min.") + " | " + kLevelNames[level] + " | "
                          + fmt (ceilDb, 1) + " | " + fmt (tp, 3) + " dBTP | " + fmt (refp, 3) + " dB |");
                    CHECK (tp <= ceilDb + 0.1, "true peak ≤ sufit + 0.1 dB (fs " + fmt (fs, 0) + ", sufit " + fmt (ceilDb, 1) + ")");
                }
    note ("\nNajwiększe przekroczenie sufitu (BS.1770): " + fmt (worstOver, 3) + " dB.");
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (aliasing, "Aliasing przy 1×/2×/4×/8×/16× (sinusy wysokich częstotliwości)")
{
    const double fs = 44100.0;
    const int order = 16, N = 1 << order;
    note ("HARD, sinus 0 dBFS przy suficie −12 dBFS (12 dB obcinania), anti-overshoot wyłączony (mierzymy sam oversampling).\nWartość = najsilniejszy prążek aliasingu w paśmie 20 Hz–20 kHz względem podstawowej [dBc].\n\n| Częstotliwość | 1× | 2× | 4× | 8× | 16× |\n|---|---|---|---|---|---|");
    for (int bin : { 7430, 14861, 22291 }) // ≈ 5 / 10 / 15 kHz, dokładnie w prążku FFT
    {
        const double f = fs * bin / N;
        std::string row = "| " + fmt (f, 0) + " Hz |";
        double prev = 1e9, first = 0.0, last = 0.0;
        for (int stages = 0; stages <= 4; ++stages)
        {
            auto p = neutralParams();
            p.clipMode = 3; p.ceilingDb = -12.0; p.antiOvershoot = false;
            auto e = makeEngine (fs, 1);
            e->setForcedStages (stages);
            const int n = N + 20000;
            Buffer in = makeBuffer (1, n);
            in[0] = sine (n, fs, f, 1.0);
            auto out = run (*e, in, p);
            const auto P = powerSpectrum (out[0], 20000, order);
            const double fund = P[(size_t) bin];
            const int maxBin = (int) (20000.0 / fs * N), minBin = (int) (20.0 / fs * N);
            double worst = 0.0;
            for (int k = minBin; k <= maxBin; ++k)
            {
                if (k % bin == 0) continue; // harmoniczne (prawidłowe)
                worst = std::max (worst, P[(size_t) k]);
            }
            const double dbc = 10.0 * std::log10 (std::max (worst, 1e-300) / fund);
            row += " " + fmt (dbc, 1) + " |";
            if (stages == 0) first = dbc;
            last = dbc;
            CHECK (dbc <= prev + 3.0, "aliasing nie rośnie przy wyższym oversamplingu (" + fmt (f, 0) + " Hz, " + std::to_string (1 << stages) + "×)");
            prev = dbc;
        }
        note (row);
        CHECK (last <= first - 30.0, "16× redukuje aliasing o co najmniej 30 dB względem 1× (" + fmt (f, 0) + " Hz)");
    }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (filtr_clip, "FILTR CLIP / LPF: mniej wysokich harmonicznych, sufit zachowany przez sam clipper")
{
    const double fs = 44100.0;
    const int order = 15, N = 1 << order, bin = 743; // ≈ 1 kHz dokładnie w prążku
    const double f = fs * bin / N;
    auto hfRatio = [&] (bool filterOn, int mode) {
        auto p = neutralParams();
        p.clipMode = mode; p.ceilingDb = -6.0; p.clipFilter = filterOn; p.antiOvershoot = false;
        auto e = makeEngine (fs, 1);
        const int n = N + 8000;
        Buffer in = makeBuffer (1, n);
        in[0] = sine (n, fs, f, dbToGain (0.0)); // 6 dB ponad sufit
        auto out = run (*e, in, p);
        const auto P = powerSpectrum (out[0], 8000, order);
        double hf = 0.0, all = 0.0;
        for (int k = 1; k <= N / 2; ++k) { all += P[(size_t) k]; if (k * fs / N > 8000.0) hf += P[(size_t) k]; }
        return 10.0 * std::log10 (hf / all);
    };
    note ("Sinus 1 kHz, 6 dB ponad sufit, 4×, bez anti-overshoot. Energia powyżej 8 kHz względem całości:\n\n| Tryb | Filtr wył. | Filtr wł. |\n|---|---|---|");
    for (int mode : { 1, 2, 3 })
    {
        const double off = hfRatio (false, mode), on = hfRatio (true, mode);
        note (std::string ("| ") + (mode == 1 ? "CLASSIC" : mode == 2 ? "MODERN" : "HARD") + " | " + fmt (off, 1) + " dB | " + fmt (on, 1) + " dB |");
        CHECK (on < off - 3.0, "filtr zmniejsza wysokie harmoniczne obcinania o ≥ 3 dB");
    }

    // sufit zachowany przez sam clipper (bez anti-overshoot): 1× -> szczyty próbkowe ≤ sufit
    {
        auto p = neutralParams();
        p.clipMode = 1; p.ceilingDb = -3.0; p.clipFilter = true; p.antiOvershoot = false; p.goldPercent = 80.0;
        auto e = makeEngine (48000.0, 2);
        e->setForcedStages (0);
        const int n = 48000;
        Buffer in = makeBuffer (2, n);
        in[0] = stressSignal (n, 48000.0, 31, dbToGain (9.0));
        in[1] = stressSignal (n, 48000.0, 32, dbToGain (9.0));
        auto out = run (*e, in, p);
        const double peak = std::max (maxAbs (out[0]), maxAbs (out[1]));
        note ("Filtr wł., 1×, bez anti-overshoot, sygnał +12 dB ponad sufit −3 dBFS: szczyt wyjścia " + fmt (gainToDb (peak), 3) + " dBFS.");
        CHECK (peak <= dbToGain (-3.0) * (1.0 + 1e-12), "wygładzone wzmocnienie nigdy nie przekracza sufitu");
    }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (obejscie, "OBEJŚCIE: wyjście bit w bit równe wejściu (z latencją), bez trzasków")
{
    for (double fs : { 44100.0, 96000.0 })
    {
        auto p = neutralParams();
        p.clipMode = 1; p.goldPercent = 80.0; p.alchemyPercent = 60.0; p.boxOn = true;
        p.inTrimDb = 6.0; p.outTrimDb = -3.0;
        p.bypass = true;
        auto e = makeEngine (fs, 2);
        const int L = e->reportedLatency (p);
        const int n = 20000;
        Buffer in = makeBuffer (2, n);
        std::mt19937 rng (5);
        std::uniform_real_distribution<float> u (-1.5f, 1.5f);
        for (auto& ch : in) for (auto& x : ch) x = (double) u (rng); // wartości float
        auto out = run (*e, in, p, 333);
        bool exact = true;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
            {
                const double expect = i >= L ? in[(size_t) c][(size_t) (i - L)] : 0.0;
                if (out[(size_t) c][(size_t) i] != expect) exact = false;
            }
        CHECK (exact, "obejście bit w bit z latencją " + std::to_string (L) + " (fs " + fmt (fs, 0) + ")");
    }

    // przełączanie w trakcie: brak skoków
    {
        const double fs = 48000.0;
        const int n = (int) fs * 2;
        Buffer in = makeBuffer (1, n);
        in[0] = sine (n, fs, 1000.0, 0.5);
        auto p = neutralParams();
        p.clipMode = 1; p.goldPercent = 100.0;
        auto e = makeEngine (fs, 1);
        Buffer out = in;
        double maxStep = 0.0;
        for (int pos = 0, blk = 0; pos < n; pos += 480, ++blk)
        {
            p.bypass = (blk / 7) % 2 == 1;
            double* ptr[1] = { out[0].data() + pos };
            e->process (ptr, 1, std::min (480, n - pos), p, {}, false);
        }
        for (int i = (int) fs / 4; i < n; ++i) maxStep = std::max (maxStep, std::abs (out[0][(size_t) i] - out[0][(size_t) i - 1]));
        const double sineStep = 0.5 * kTwoPi * 1000.0 / fs * dbToGain (6.0);
        note ("Przełączanie obejścia co 70 ms: maks. skok między próbkami " + fmt (maxStep, 4) + " (sinus z Gold: ok. " + fmt (sineStep, 4) + ").");
        CHECK (maxStep < 1.5 * sineStep, "brak trzasków przy przełączaniu obejścia");
    }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (trimy, "DOSTROJENIE: zakresy ±12 dB, POŁĄCZ TRIM i przesunięcie")
{
    const double fs = 48000.0;
    auto measureGain = [&] (EngineParams p) {
        const int n = (int) (fs * 0.5);
        Buffer in = makeBuffer (1, n);
        in[0] = sine (n, fs, 1000.0, dbToGain (-30.0));
        auto e = makeEngine (fs, 1);
        auto out = run (*e, in, p);
        return gainToDb (rms (out[0], n / 2, n) / rms (in[0], n / 2, n));
    };
    struct Case { const char* name; double in, out; bool link; double off; double expect; };
    const Case cases[] = {
        { "wejście +6", 6, 0, false, 0, 6 },
        { "wyjście −12", 0, -12, false, 0, -12 },
        { "wejście +20 (ograniczone do +12)", 20, 0, false, 0, 12 },
        { "wyjście −20 (ograniczone do −12)", 0, -20, false, 0, -12 },
        { "POŁĄCZ: wejście +5 -> wyjście −5", 5, 9, true, 0, 0 },
        { "POŁĄCZ + przesunięcie +2", 5, 0, true, 2, 2 },
        { "POŁĄCZ: wejście −8, przesunięcie −1.5", -8, 0, true, -1.5, -1.5 },
        { "POŁĄCZ: wejście +12, przesunięcie −6 (wyjście −18 -> −12)", 12, 0, true, -6, 0 },
    };
    note ("| Przypadek | Wzmocnienie | Oczekiwane |\n|---|---|---|");
    for (const auto& c : cases)
    {
        auto p = neutralParams();
        p.inTrimDb = c.in; p.outTrimDb = c.out; p.trimLink = c.link; p.trimOffsetDb = c.off;
        const double g = measureGain (p);
        note (std::string ("| ") + c.name + " | " + fmt (g, 3) + " dB | " + fmt (c.expect, 1) + " dB |");
        CHECK_NEAR (g, c.expect, 0.01, c.name);
    }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (miks, "MIKS RÓWNOLEGŁY: suchy, mokry, POWIĄŻ, DELTA")
{
    const double fs = 48000.0;
    const int n = (int) (fs * 0.5);
    Buffer in = makeBuffer (1, n);
    in[0] = bandNoise (n, fs, 10000.0, 9, 0.3);

    // sam suchy = wejście opóźnione, bit w bit
    {
        auto p = neutralParams(); p.dryDb = 0.0; p.wetDb = -60.0; p.clipMode = 1; p.goldPercent = 100.0;
        auto e = makeEngine (fs, 1);
        const int L = e->reportedLatency (p);
        auto out = run (*e, in, p);
        bool exact = true;
        for (int i = L + 2000; i < n; ++i) if (out[0][(size_t) i] != in[0][(size_t) (i - L)]) exact = false;
        CHECK (exact, "suchy = wejście opóźnione o latencję (bez oversamplingu)");
    }
    // POWIĄŻ: mokry −6 dB -> suchy = 1 − 0.501; przy przezroczystym torze suma ≈ wejście
    {
        auto p = neutralParams(); p.mixLink = true; p.wetDb = -6.0;
        auto e = makeEngine (fs, 1);
        const int L = e->reportedLatency (p);
        auto out = run (*e, in, p);
        double res = 0.0;
        for (int i = L + 4000; i < n; ++i) res = std::max (res, std::abs (out[0][(size_t) i] - in[0][(size_t) (i - L)]));
        CHECK (res < 1e-4, "POWIĄŻ: suchy + mokry sumują się do 1 (różnica " + fmt (gainToDb (res), 1) + " dBFS)");
    }
    // DELTA przy aktywnym Gold = różnica sygnału przetworzonego i wejściowego
    {
        auto p = neutralParams(); p.clipMode = 1; p.goldPercent = 100.0;
        auto pd = p; pd.delta = true;
        auto e1 = makeEngine (fs, 1), e2 = makeEngine (fs, 1), e3 = makeEngine (fs, 1);
        auto wetOut = run (*e1, in, p);
        auto deltaOut = run (*e2, in, pd);
        auto refP = neutralParams();
        auto refOut = run (*e3, in, refP);
        double err = 0.0;
        for (int i = 4000; i < n; ++i) err = std::max (err, std::abs (deltaOut[0][(size_t) i] - (wetOut[0][(size_t) i] - refOut[0][(size_t) i])));
        CHECK (err < 1e-12, "DELTA = przetworzony − wejściowy (wyrównany czasowo)");
        CHECK (maxAbs (deltaOut[0], 4000, n) > 0.01, "DELTA niezerowa, gdy Gold pracuje");
    }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (wycisz_i_fala, "Przyciski M, MIKS RÓWNOLEGŁY 0–100 % i bufor przebiegu FALA")
{
    const double fs = 48000.0;
    const int n = (int) (fs * 0.5);
    Buffer in = makeBuffer (1, n);
    in[0] = bandNoise (n, fs, 10000.0, 3, 0.3);

    // M mokry: zostaje sam suchy (bit w bit); M suchy: zostaje sam mokry
    {
        auto p = neutralParams(); p.dryDb = 0.0; p.wetDb = 0.0; p.wetMute = true;
        auto e = makeEngine (fs, 1);
        const int L = e->reportedLatency (p);
        auto out = run (*e, in, p);
        bool exact = true;
        for (int i = L + 2000; i < n; ++i) if (out[0][(size_t) i] != in[0][(size_t) (i - L)]) exact = false;
        CHECK (exact, "M mokry: wyjście = sam suchy (wejście opóźnione)");
    }
    {
        auto p = neutralParams(); p.dryDb = 0.0; p.wetDb = 0.0; p.dryMute = true;
        auto pw = neutralParams();
        auto e1 = makeEngine (fs, 1), e2 = makeEngine (fs, 1);
        auto a = run (*e1, in, p), b = run (*e2, in, pw);
        double err = 0.0;
        for (int i = 4000; i < n; ++i) err = std::max (err, std::abs (a[0][(size_t) i] - b[0][(size_t) i]));
        CHECK (err < 1e-12, "M suchy: wyjście = sam mokry");
    }
    {
        auto p = neutralParams(); p.dryDb = 0.0; p.dryMute = true; p.wetMute = true;
        auto e = makeEngine (fs, 1);
        auto out = run (*e, in, p);
        CHECK (maxAbs (out[0], 4000, n) == 0.0, "oba M: cisza");
    }
    // MIKS RÓWNOLEGŁY 0 %: wejście wyrównane w czasie (bit w bit), 50 %: połowa drogi do toru przetworzonego
    {
        auto p = neutralParams(); p.clipMode = 1; p.goldPercent = 100.0; p.mixPercent = 0.0;
        auto e = makeEngine (fs, 1);
        const int L = e->reportedLatency (p);
        auto out = run (*e, in, p);
        bool exact = true;
        for (int i = L + 2000; i < n; ++i) if (out[0][(size_t) i] != in[0][(size_t) (i - L)]) exact = false;
        CHECK (exact, "MIKS 0 %: wyjście = wejście opóźnione o latencję");
        auto p100 = p; p100.mixPercent = 100.0;
        auto p50 = p;  p50.mixPercent = 50.0;
        auto e1 = makeEngine (fs, 1), e2 = makeEngine (fs, 1);
        auto o100 = run (*e1, in, p100), o50 = run (*e2, in, p50);
        double err = 0.0;
        for (int i = L + 2000; i < n; ++i)
            err = std::max (err, std::abs (o50[0][(size_t) i] - 0.5 * (o100[0][(size_t) i] + in[0][(size_t) (i - L)])));
        CHECK (err < 1e-12, "MIKS 50 %: średnia wejścia i toru przetworzonego");
    }
    // FALA: jeden wpis co 5 ms, wartość = szczyt wejścia w oknie
    {
        auto p = neutralParams();
        auto e = makeEngine (fs, 1);
        const unsigned before = e->meters().waveWrite.load();
        auto out = run (*e, in, p);
        const unsigned written = e->meters().waveWrite.load() - before;
        CHECK ((int) written == n / 240, "liczba wpisów = " + std::to_string (written) + " (oczekiwane " + std::to_string (n / 240) + ")");
        bool match = true;
        for (unsigned k = 0; k < written && k < 50; ++k)
        {
            const double want = maxAbs (in[0], (int) k * 240, (int) (k + 1) * 240);
            const double got = e->meters().waveIn[(before + k) % MeterState::kWaveSize].load();
            if (std::abs (got - want) > 1e-6) match = false;
        }
        CHECK (match, "wpisy FALA = szczyt wejścia w oknach 5 ms");
    }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (wyrownanie_glosnosci, "WYRÓWNAJ GŁOŚNOŚĆ: odsłuch na poziomie wejścia, wyłączone przy eksporcie, obejście bez zmian")
{
    const double fs = 48000.0;
    const int n = (int) (fs * 8.0);
    Buffer in = makeBuffer (2, n);
    in[0] = bandNoise (n, fs, 4000.0, 11, 0.1);
    in[1] = bandNoise (n, fs, 4000.0, 12, 0.1);
    auto p = neutralParams(); p.inTrimDb = 6.0; p.clipMode = 0; p.loudnessMatch = true;  // +6 dB bez obcinania
    // na żywo: wyjście ściszone o ok. 6 dB (do głośności wejścia)
    {
        auto e = makeEngine (fs, 2);
        auto out = run (*e, in, p, 512, false);
        const double rIn = rms (in[0], n - (int) fs, n), rOut = rms (out[0], n - (int) fs, n);
        const double diff = 20.0 * std::log10 (rOut / rIn);
        CHECK (std::abs (diff) < 0.6, "na żywo: wyjście w ±0.6 dB od wejścia (jest " + std::to_string (diff) + " dB)");
        CHECK (e->meters().loudnessMatchActive.load(), "flaga aktywności = true");
        const double g = e->meters().loudnessMatchDb.load();
        CHECK (std::abs (g + 6.0) < 0.6, "korekta ≈ −6 dB (jest " + std::to_string (g) + ")");
    }
    // eksport (offline): bez korekty, wynik identyczny jak z wyłączoną funkcją
    {
        auto e1 = makeEngine (fs, 2), e2 = makeEngine (fs, 2);
        auto p0 = p; p0.loudnessMatch = false;
        auto a = run (*e1, in, p, 512, true), b = run (*e2, in, p0, 512, true);
        bool same = true;
        for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) if (a[(size_t) c][(size_t) i] != b[(size_t) c][(size_t) i]) same = false;
        CHECK (same, "render offline: bit w bit jak bez wyrównania");
        CHECK (! e1->meters().loudnessMatchActive.load(), "render offline: flaga aktywności = false");
    }
    // obejście: surowe wejście (opóźnione) bit w bit, także z włączonym wyrównaniem
    {
        auto pb = p; pb.bypass = true;
        auto e = makeEngine (fs, 2);
        const int L = e->reportedLatency (pb);
        auto out = run (*e, in, pb, 512, false);
        bool exact = true;
        for (int i = L + 1000; i < n; ++i) if (out[0][(size_t) i] != in[0][(size_t) (i - L)]) exact = false;
        CHECK (exact, "obejście: wyjście = wejście (bit w bit)");
    }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (mierniki_etap3, "Mierniki trybów skali: RMS, VU wejścia, bufor widma, historia przycięcia")
{
    const double fs = 48000.0;
    const int n = (int) (fs * 2.0);
    Buffer in = makeBuffer (1, n);
    in[0] = sine (n, fs, 1000.0, 0.5);
    auto p = neutralParams(); p.clipMode = 0;
    auto e = makeEngine (fs, 1);
    auto out = run (*e, in, p);
    auto& m = e->meters();
    const double rmsRef = 0.5 / std::sqrt (2.0);
    CHECK (std::abs (m.outRms.load() - rmsRef) / rmsRef < 0.03, "RMS wyjścia sinusa 0.5 = 0.354 (±3 %)");
    CHECK (std::abs (m.inRms.load() - rmsRef) / rmsRef < 0.03, "RMS wejścia = 0.354 (±3 %)");
    CHECK (std::abs (m.inVu.load() - rmsRef) / rmsRef < 0.03, "VU wejścia skalibrowane do wartości skutecznej sinusa");
    // bufor widma: ostatnie próbki = wyjście
    const unsigned w = m.specWrite.load();
    bool match = true;
    for (int k = 1; k <= 1000; ++k)
        if (std::abs (m.specOut[(w - (unsigned) k) % MeterState::kSpecSize].load() - out[0][(size_t) (n - k)]) > 1e-6) match = false;
    CHECK (match, "bufor widma = ostatnie próbki wyjścia");
    // historia przycięcia: sinus 0 dBFS + 6 dB w HARD przy suficie −6 → przycięcie ok. 6 dB
    {
        auto ph = neutralParams(); ph.clipMode = 3; ph.ceilingDb = -6.0;
        auto e2 = makeEngine (fs, 1);
        Buffer loud = makeBuffer (1, n); loud[0] = sine (n, fs, 100.0, 1.0);
        run (*e2, loud, ph);
        const unsigned ww = e2->meters().waveWrite.load();
        const float gr = e2->meters().waveGr[(ww - 1) % MeterState::kWaveSize].load();
        CHECK (std::abs (gr - 6.0f) < 0.5f, "historia przycięcia ≈ 6 dB (jest " + std::to_string (gr) + ")");
    }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (stereo, "STEREO: POŁĄCZONY / L-P / M-S")
{
    const double fs = 48000.0;
    const int n = (int) (fs * 0.5);
    auto p = neutralParams();
    p.clipMode = 1; p.ceilingDb = -6.0; p.goldPercent = 70.0; p.alchemyPercent = 70.0; p.clipFilter = true;

    // L/P: sygnał tylko w L -> P dokładnie zero
    {
        Buffer in = makeBuffer (2, n);
        in[0] = stressSignal (n, fs, 3, 1.0);
        auto q = p; q.stereoMode = 1;
        auto e = makeEngine (fs, 2);
        auto out = run (*e, in, q);
        CHECK (maxAbs (out[1]) == 0.0, "L/P: kanały niezależne (P pozostaje ciszą)");
        CHECK (maxAbs (out[0]) > 0.1, "L/P: kanał L przetworzony");
    }
    // M/S: sygnał mono -> L == P bit w bit
    {
        Buffer in = makeBuffer (2, n);
        in[0] = stressSignal (n, fs, 4, 1.0);
        in[1] = in[0];
        auto q = p; q.stereoMode = 2;
        auto e = makeEngine (fs, 2);
        auto out = run (*e, in, q);
        CHECK (out[0] == out[1], "M/S: sygnał mono pozostaje mono (bok = 0)");
    }
    // POŁĄCZONY: wspólna redukcja -> stosunek L/P zachowany
    {
        Buffer in = makeBuffer (2, n);
        in[0] = stressSignal (n, fs, 5, 1.0);
        in[1] = in[0];
        for (auto& x : in[1]) x *= 0.5;
        auto q = p; q.stereoMode = 0; q.clipFilter = false;
        auto e = makeEngine (fs, 2);
        auto out = run (*e, in, q);
        double err = 0.0;
        for (int i = 0; i < n; ++i) err = std::max (err, std::abs (out[0][(size_t) i] - 2.0 * out[1][(size_t) i]));
        CHECK (err < 1e-12, "POŁĄCZONY: ta sama redukcja w obu kanałach, obraz stereo zachowany (błąd " + fmt (err, 15) + ")");
    }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (zegar_clip, "ZEGAR CLIP: wartość i czas zgodne z sygnałem testowym")
{
    for (double fs : { 44100.0, 48000.0, 96000.0 })
    {
        const int n = (int) (fs * 2.5);
        Buffer in = makeBuffer (1, n);
        const double t0 = 1.25, ceilDb = -6.0, overDb = 4.0;
        for (int i = 0; i < n; ++i)
        {
            const double t = i / fs;
            // obwiednia: −20 dBFS z gładkim „garbem” do (sufit + 4 dB) dokładnie w t0; szczyt sinusa w t0
            const double bump = std::exp (-0.5 * std::pow ((t - t0) / 0.010, 2.0));
            const double ampDb = -20.0 + (ceilDb + overDb + 20.0) * bump;
            in[0][(size_t) i] = dbToGain (ampDb) * std::cos (kTwoPi * 1000.0 * (t - t0));
        }
        auto p = neutralParams(); p.clipMode = 3; p.ceilingDb = ceilDb;
        auto e = makeEngine (fs, 1);
        TransportInfo ti; ti.hasTime = true; ti.timeSeconds = 10.0;
        run (*e, in, p, 512, false, ti);
        const double maxDb = e->meters().clockMaxDb.load();
        const double time = e->meters().clockTimeSeconds.load();
        note ("fs " + fmt (fs, 0) + ": MAKS. CLIP " + fmt (maxDb, 3) + " dB (oczekiwano 4.000), czas " + fmt (time, 4) + " s (oczekiwano 11.2500)");
        CHECK_NEAR (maxDb, overDb, 0.05, "Zegar Clip: maksymalne obcięcie");
        CHECK_NEAR (time, 10.0 + t0, 0.002, "Zegar Clip: czas w utworze z pozycji transportu");

        e->requestClipClockReset();
        Buffer quiet = makeBuffer (1, 512);
        run (*e, quiet, p, 512, false, ti);
        CHECK (e->meters().clockMaxDb.load() == 0.0f, "RESET zeruje Zegar Clip");
    }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (alokacje, "0 alokacji w wątku audio przy dowolnych zmianach parametrów")
{
    for (double fs : { 44100.0, 192000.0 })
    {
        auto e = makeEngine (fs, 2);
        const int blk = 512;
        Buffer buf = makeBuffer (2, blk);
        std::mt19937 rng (77);
        std::uniform_real_distribution<double> u (0.0, 1.0);
        EngineParams p;
        e->process (std::vector<double*> { buf[0].data(), buf[1].data() }.data(), 2, blk, p, {}, false); // pierwsza konfiguracja

        double* ptrs[2] = { buf[0].data(), buf[1].data() };
        gAllocCount = 0;
        gCountAllocs = true;
        for (int b = 0; b < 600; ++b)
        {
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < blk; ++i) buf[(size_t) c][(size_t) i] = (u (rng) * 2.0 - 1.0) * 1.5;
            if (b % 5 == 0)
            {
                p.inTrimDb = u (rng) * 24 - 12; p.outTrimDb = u (rng) * 24 - 12; p.trimLink = u (rng) > 0.5; p.trimOffsetDb = u (rng) * 24 - 12;
                p.clipMode = (int) (u (rng) * 4); p.ceilingDb = -u (rng) * 24; p.clipFilter = u (rng) > 0.5;
                p.goldPercent = u (rng) * 100; p.goldRange = u (rng) > 0.5; p.goldCharacter = u (rng) > 0.5; p.goldUnity = u (rng) > 0.5;
                p.alchemyPercent = u (rng) * 100; p.alchemyMode = u (rng) > 0.5;
                p.boxOn = u (rng) > 0.5; p.boxMode = (int) (u (rng) * 3);
                p.dryDb = -u (rng) * 60; p.wetDb = -u (rng) * 60; p.mixLink = u (rng) > 0.5; p.delta = u (rng) > 0.8;
                p.stereoMode = (int) (u (rng) * 3); p.antiOvershoot = u (rng) > 0.2; p.bypass = u (rng) > 0.85;
                if (b % 50 == 0) { p.osPhase = u (rng) > 0.5; p.osLive = (int) (u (rng) * 3); p.osRender = (int) (u (rng) * 3); }
            }
            e->process (ptrs, 2, blk, p, {}, b % 97 == 0);
            if (b == 300) { e->requestClipClockReset(); e->requestLoudnessReset(); }
        }
        gCountAllocs = false;
        note ("fs " + fmt (fs, 0) + ": alokacje w 600 blokach z losowymi zmianami (także oversamplingu, fazy, stereo, odsłuch/eksport): " + std::to_string (gAllocCount.load()));
        CHECK (gAllocCount.load() == 0, "brak alokacji w wątku audio");
    }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (losowa_automatyzacja, "Losowa automatyzacja wszystkich parametrów: wyjście zawsze skończone")
{
    long long samples = 0;
    bool finite = true;
    for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
        for (int ch = 1; ch <= 2; ++ch)
        {
            auto e = makeEngine (fs, ch);
            std::mt19937 rng ((unsigned) (fs + ch));
            std::uniform_real_distribution<double> u (0.0, 1.0);
            EngineParams p;
            Buffer buf = makeBuffer (ch, 4096);
            for (int b = 0; b < 120; ++b)
            {
                const int len = 1 + (int) (u (rng) * 4095);
                const int kind = b % 6;
                for (int c = 0; c < ch; ++c)
                    for (int i = 0; i < len; ++i)
                    {
                        double x = u (rng) * 2 - 1;
                        if (kind == 1) x *= 10.0;        // +20 dB
                        if (kind == 2) x = 0.0;          // cisza
                        if (kind == 3) x *= 1e-310;      // denormale
                        if (kind == 4) x = (i % 2 ? 1.0 : -1.0) * 4.0; // Nyquist
                        buf[(size_t) c][(size_t) i] = x;
                    }
                p.inTrimDb = u (rng) * 24 - 12; p.outTrimDb = u (rng) * 24 - 12; p.trimLink = u (rng) > 0.5; p.trimOffsetDb = u (rng) * 24 - 12;
                p.clipMode = (int) (u (rng) * 4); p.ceilingDb = -u (rng) * 24; p.clipFilter = u (rng) > 0.5;
                p.goldPercent = u (rng) * 100; p.goldRange = u (rng) > 0.5; p.goldCharacter = u (rng) > 0.5; p.goldUnity = u (rng) > 0.5;
                p.alchemyPercent = u (rng) * 100; p.alchemyMode = u (rng) > 0.5; p.boxOn = u (rng) > 0.5; p.boxMode = (int) (u (rng) * 3);
                p.dryDb = -u (rng) * 60; p.wetDb = -u (rng) * 60; p.mixLink = u (rng) > 0.5; p.mixOffsetDb = u (rng) * 24 - 12; p.delta = u (rng) > 0.7;
                p.osPhase = u (rng) > 0.5; p.osLive = (int) (u (rng) * 3); p.osRender = (int) (u (rng) * 3);
                p.stereoMode = (int) (u (rng) * 3); p.antiOvershoot = u (rng) > 0.3; p.bypass = u (rng) > 0.8;
                double* ptrs[2] = { buf[0].data(), ch > 1 ? buf[1].data() : nullptr };
                e->process (ptrs, ch, len, p, {}, u (rng) > 0.8);
                for (int c = 0; c < ch; ++c)
                    for (int i = 0; i < len; ++i)
                        if (! std::isfinite (buf[(size_t) c][(size_t) i])) finite = false;
                samples += len;
            }
        }
    note ("Przetworzono " + std::to_string (samples) + " próbek z losowymi parametrami i sygnałami skrajnymi.");
    CHECK (finite, "wszystkie próbki wyjściowe skończone");
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (vu_balistyka, "VU wyjścia: kalibracja RMS sinusa i czas narastania 300 ms")
{
    const double fs = 48000.0;
    auto e = makeEngine (fs, 2);
    auto p = neutralParams();
    const int L = e->reportedLatency (p);
    const int n = (int) (fs * 1.5), blk = 48; // odczyt co 1 ms
    const double amp = std::pow (10.0, -18.0 / 20.0) * std::sqrt (2.0); // RMS −18 dBFS
    Buffer buf = makeBuffer (2, blk);
    std::vector<double> vu;
    for (int pos = 0; pos < n; pos += blk)
    {
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < blk; ++i) buf[(size_t) c][(size_t) i] = amp * std::sin (kTwoPi * 1000.0 * (pos + i) / fs);
        double* ptrs[2] = { buf[0].data(), buf[1].data() };
        e->process (ptrs, 2, blk, p, {}, false);
        vu.push_back (e->meters().outVu.load());
    }
    const double finalDb = gainToDb (vu.back());
    int t99 = 0;
    for (size_t i = 0; i < vu.size(); ++i) if (vu[i] < 0.99 * vu.back()) t99 = (int) i;
    const double riseMs = (double) (t99 + 1) - 1000.0 * L / fs;
    note ("Sinus 1 kHz o RMS −18 dBFS: VU " + fmt (finalDb, 2) + " dBFS RMS, narastanie do 99 %: " + fmt (riseMs, 0) + " ms (norma VU: 300 ms).");
    CHECK_NEAR (finalDb, -18.0, 0.1, "kalibracja: VU pokazuje RMS sinusa");
    CHECK_NEAR (riseMs, 300.0, 25.0, "czas narastania 99 % ≈ 300 ms");
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (mierniki_toru, "Mierniki toru: wejście po Input Trim, wyjście po Output Trim")
{
    const double fs = 48000.0;
    const int n = (int) (fs * 4);
    Buffer in = makeBuffer (2, n);
    in[0] = sine (n, fs, 1000.0, dbToGain (-23.0));
    in[1] = in[0];
    auto p = neutralParams();
    p.inTrimDb = 3.0; p.outTrimDb = -5.0;
    auto e = makeEngine (fs, 2);
    run (*e, in, p);
    const double inM = e->meters().inMomentary.load(), outM = e->meters().outMomentary.load();
    note ("Sinus 1 kHz −23 dBFS stereo, trim wejścia +3, wyjścia −5: LUFS wej. " + fmt (inM, 2) + ", wyj. " + fmt (outM, 2));
    CHECK_NEAR (inM, -20.0, 0.1, "miernik wejścia po Input Trim");
    CHECK_NEAR (outM, -25.0, 0.1, "miernik wyjścia po Output Trim");
    const double peakIn = e->meters().inPeak[0].exchange (0.0f);
    CHECK_NEAR (gainToDb (peakIn), -20.0, 0.05, "szczyt wejścia po Input Trim");
}
