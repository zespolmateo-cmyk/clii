// Mateo Clipper Pro – testy modułów: krzywe, Gold, Alchemia, Box Tone, LUFS, True Peak, oversampling.
#include "TestHelpers.h"

using namespace th;
using namespace mtest;

// ---------------------------------------------------------------------------------------------
TEST_CASE (krzywe_clippera, "Krzywe CLASSIC / MODERN / HARD zgodne ze wzorami")
{
    // niezależna implementacja wzorów z dokumentacji
    auto refClassic = [] (double u) { const double k = std::pow (10.0, -3.0 / 20.0); return u <= k ? u : k + (1 - k) * std::tanh ((u - k) / (1 - k)); };
    auto refModern  = [] (double u) { const double k = std::pow (10.0, -6.0 / 20.0); if (u <= k) return u; const double z = (u - k) / (1 - k); return k + (1 - k) * z / std::pow (1 + std::pow (z, 2.5), 0.4); };
    auto refHard    = [] (double u) { return std::min (u, 1.0); };

    double maxErr = 0.0;
    bool monotonic = true, bounded = true, hardLinear = true;
    for (auto mode : { ClipMode::Classic, ClipMode::Modern, ClipMode::Hard })
    {
        double prev = -1.0;
        for (int i = 0; i <= 40000; ++i)
        {
            const double u = (double) i * 0.0001; // 0 … 4 (+12 dB)
            const double y = ClipCurve::shape (mode, u);
            const double r = mode == ClipMode::Classic ? refClassic (u) : mode == ClipMode::Modern ? refModern (u) : refHard (u);
            maxErr = std::max (maxErr, std::abs (y - r));
            if (y < prev - 1e-15) monotonic = false;
            if (y > 1.0 + 1e-15) bounded = false;
            if (mode == ClipMode::Hard && u <= 1.0 && y != u) hardLinear = false;
            prev = y;
        }
    }
    CHECK (maxErr < 1e-12, "krzywe zgodne ze wzorami, maks. błąd " + fmt (maxErr, 15));
    CHECK (monotonic, "krzywe monotoniczne");
    CHECK (bounded, "krzywe nie przekraczają sufitu");
    CHECK (hardLinear, "HARD: sygnał dokładnie liniowy aż do sufitu");

    // ciągłość nachylenia na początku kolana (brak załamania)
    for (auto mode : { ClipMode::Classic, ClipMode::Modern })
    {
        const double k = ClipCurve::kneeStart (mode), h = 1e-7;
        const double slope = (ClipCurve::shape (mode, k + h) - ClipCurve::shape (mode, k)) / h;
        CHECK_NEAR (slope, 1.0, 1e-4, "nachylenie 1 na początku kolana");
    }

    note ("| Wejście względem sufitu | CLASSIC | MODERN | HARD |\n|---|---|---|---|");
    for (double db : { -9.0, -6.0, -3.0, -1.0, 0.0, 3.0, 6.0, 12.0 })
    {
        const double u = dbToGain (db);
        note ("| " + fmt (db, 1) + " dB | " + fmt (gainToDb (ClipCurve::shape (ClipMode::Classic, u)), 2) + " dB | "
              + fmt (gainToDb (ClipCurve::shape (ClipMode::Modern, u)), 2) + " dB | "
              + fmt (gainToDb (ClipCurve::shape (ClipMode::Hard, u)), 2) + " dB |");
    }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (gold_krzywa, "GOLD: podbicie ok. 6 dB / 2.5 dB i wygaszanie przy suficie")
{
    for (auto ch : { GoldCharacter::Classic, GoldCharacter::Modern })
        for (double maxDb : { GoldCurve::kFullDb, GoldCurve::kGentleDb })
        {
            const std::string name = std::string (ch == GoldCharacter::Classic ? "CLASSIC" : "MODERN") + " " + fmt (maxDb, 1) + " dB";
            CHECK_NEAR (GoldCurve::gainDb (ch, maxDb, 1.0, 1e-6), maxDb, 1e-3, name + ": maks. podbicie przy niskim poziomie");
            CHECK_NEAR (GoldCurve::gainDb (ch, maxDb, 1.0, 1.0), 0.0, 1e-12, name + ": 0 dB przy suficie");
            CHECK_NEAR (GoldCurve::gainDb (ch, maxDb, 1.0, 2.0), 0.0, 1e-12, name + ": 0 dB powyżej sufitu");
            CHECK_NEAR (GoldCurve::gainDb (ch, maxDb, 0.5, 1e-6), maxDb * 0.5, 1e-3, name + ": gałka 50% = połowa podbicia");
            // transfer monotoniczny (brak zawijania) i ≤ sufit
            double prev = 0.0; bool mono = true, below = true;
            for (int i = 1; i <= 10000; ++i)
            {
                const double a = i * 0.0001;
                const double y = a * dbToGain (GoldCurve::gainDb (ch, maxDb, 1.0, a));
                if (y < prev) mono = false;
                if (y > 1.0 + 1e-12) below = false;
                prev = y;
            }
            CHECK (mono, name + ": transfer monotoniczny");
            CHECK (below, name + ": wyjście Gold nie przekracza sufitu dla wejścia ≤ sufit");
        }

    note ("| Poziom względem sufitu | CLASSIC pełny | MODERN pełny | CLASSIC łagodny | MODERN łagodny |\n|---|---|---|---|---|");
    for (double db : { -40.0, -24.0, -18.0, -12.0, -6.0, -3.0, -1.0, 0.0 })
    {
        const double a = dbToGain (db);
        note ("| " + fmt (db, 0) + " dB | +" + fmt (GoldCurve::gainDb (GoldCharacter::Classic, 6.0, 1.0, a), 2) + " dB | +"
              + fmt (GoldCurve::gainDb (GoldCharacter::Modern, 6.0, 1.0, a), 2) + " dB | +"
              + fmt (GoldCurve::gainDb (GoldCharacter::Classic, 2.5, 1.0, a), 2) + " dB | +"
              + fmt (GoldCurve::gainDb (GoldCharacter::Modern, 2.5, 1.0, a), 2) + " dB |");
    }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (gold_unity, "GOLD: KOMP. UNITY kompensuje przyrost głośności")
{
    const double fs = 48000.0;
    const int n = (int) (fs * 6);
    Buffer in = makeBuffer (2, n);
    in[0] = sine (n, fs, 220.0, dbToGain (-20.0));
    in[1] = sine (n, fs, 330.0, dbToGain (-20.0));

    auto p = neutralParams();
    p.clipMode = 1;
    p.goldPercent = 100.0;

    auto e1 = makeEngine (fs, 2);
    p.goldUnity = false;
    auto outOff = run (*e1, in, p);
    auto e2 = makeEngine (fs, 2);
    p.goldUnity = true;
    auto outOn = run (*e2, in, p);

    const int a = n - (int) fs, b = n;
    const double inRms  = rms (in[0], a - 200, b - 200);
    const double offRms = rms (outOff[0], a, b);
    const double onRms  = rms (outOn[0], a, b);
    const double gainOff = gainToDb (offRms / inRms), gainOn = gainToDb (onRms / inRms);
    note ("Sinus −20 dBFS, Gold 100% (pełny, CLASSIC): przyrost bez Unity " + fmt (gainOff, 2) + " dB, z Unity " + fmt (gainOn, 2) + " dB.");
    CHECK (gainOff > 4.0, "Gold bez Unity podnosi poziom cichego sygnału o kilka dB");
    CHECK_NEAR (gainOn, 0.0, 0.3, "Unity przywraca poziom wejściowy");
    CHECK (maxAbs (outOn[0], a, b) < maxAbs (outOff[0], a, b), "Unity obniża szczyty");
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (alchemia, "ALCHEMIA: maks. tłumienie ok. 2 dB (1 dB), tylko przy suficie")
{
    const double rate = 44100.0 * 4;
    auto measure = [&] (int mode, double freq, double level) -> double
    {
        Alchemia al;
        al.configure (rate);
        Alchemia::Envelope env;
        const int n = (int) (rate * 0.6);
        double ein = 0.0, eout = 0.0;
        for (int i = 0; i < n; ++i)
        {
            const double x = level * std::sin (kTwoPi * freq * i / rate);
            al.updateEnvelope (env, std::abs (x));
            const double att0 = mode == 0 ? al.attenuationDb (env, 0, 1.0) : 0.0;
            const double att1 = mode == 1 ? al.attenuationDb (env, 1, 1.0) : 0.0;
            const double y = al.processChannel (0, x, Alchemia::gainsFor (att0, att1), (double) mode);
            if (i > n / 2) { ein += x * x; eout += y * y; }
        }
        return -10.0 * std::log10 (eout / ein);
    };

    for (int mode = 0; mode < 2; ++mode)
    {
        const double nominal = Alchemia::kModes[mode].nominalDb;
        double maxAtt = 0.0, fAtMax = 0.0;
        std::string row = "| TRYB " + std::string (mode == 0 ? "1.0" : "2.0") + " |";
        for (double f : { 100.0, 500.0, 1000.0, 2000.0, 3000.0, 4000.0, 6000.0, 8000.0, 12000.0, 16000.0, 20000.0 })
        {
            const double att = measure (mode, f, 1.0);
            row += " " + fmt (att, 2) + " |";
            if (att > maxAtt) { maxAtt = att; fAtMax = f; }
        }
        if (mode == 0) note ("Tłumienie [dB] dla sinusa na poziomie sufitu:\n\n| Tryb | 100 | 500 | 1k | 2k | 3k | 4k | 6k | 8k | 12k | 16k | 20k |\n|---|---|---|---|---|---|---|---|---|---|---|---|");
        note (row);
        CHECK_NEAR (maxAtt, nominal, 0.15 * nominal, "maks. tłumienie trybu (przy " + fmt (fAtMax, 0) + " Hz)");
        CHECK (measure (mode, 100.0, 1.0) < 0.15, "bas (100 Hz) praktycznie nietknięty");
        CHECK (measure (mode, 3000.0, dbToGain (-12.0)) == 0.0, "poniżej progu (−12 dB) wyjście = wejście");
    }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (box_tone, "BOX TONE: płasko poniżej 1 kHz, faza liniowa")
{
    note ("| fs | Tryb | 1 kHz | 2 kHz | 5 kHz | 8 kHz | 10 kHz | 12 kHz | 16 kHz | 18 kHz | 20 kHz |\n|---|---|---|---|---|---|---|---|---|---|---|");
    for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        BoxTone bt;
        bt.prepare (fs, 256);
        for (int m = 0; m < 3; ++m)
        {
            const auto& h = bt.coefficients ((BoxMode) m);
            bool symmetric = true;
            for (size_t i = 0; i < h.size() / 2; ++i)
                if (h[i] != h[h.size() - 1 - i]) symmetric = false;
            CHECK (symmetric, "współczynniki symetryczne (faza liniowa), fs " + fmt (fs, 0));
            CHECK ((int) h.size() == 2 * bt.latency() + 1, "latencja = (N−1)/2");

            double maxDev = 0.0;
            for (int i = 1; i <= 200; ++i)
            {
                const double f = 1000.0 * i / 200.0;
                maxDev = std::max (maxDev, std::abs (gainToDb (firdesign::magnitudeAt (h, f / fs))));
            }
            CHECK (maxDev < 0.05, "płasko poniżej 1 kHz (odchyłka " + fmt (maxDev, 4) + " dB), tryb " + std::to_string (m) + ", fs " + fmt (fs, 0));

            std::string row = "| " + fmt (fs / 1000.0, 1) + " k | " + (m == 0 ? "FLAT" : m == 1 ? "CLASSIC" : "MODERN") + " |";
            for (double f : { 1000.0, 2000.0, 5000.0, 8000.0, 10000.0, 12000.0, 16000.0, 18000.0, 20000.0 })
                row += " " + fmt (gainToDb (firdesign::magnitudeAt (h, f / fs)), 2) + " |";
            note (row);
        }
    }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (lufs_ebu3341, "LUFS zgodne z sygnałami EBU Tech 3341 (przypadki 1–5)")
{
    struct Seg { double db, sec; };
    struct Case { const char* name; std::vector<Seg> segs; double expectI, expectM; };
    const std::vector<Case> cases = {
        { "Przypadek 1: −23 dBFS, 20 s", { { -23, 20 } }, -23.0, -23.0 },
        { "Przypadek 2: −33 dBFS, 20 s", { { -33, 20 } }, -33.0, -33.0 },
        { "Przypadek 3: −36/−23/−36", { { -36, 10 }, { -23, 60 }, { -36, 10 } }, -23.0, -200 },
        { "Przypadek 4: −72/−36/−23/−36/−72", { { -72, 10 }, { -36, 10 }, { -23, 60 }, { -36, 10 }, { -72, 10 } }, -23.0, -200 },
        { "Przypadek 5: −26/−20/−26", { { -26, 20 }, { -20, 20.1 }, { -26, 20 } }, -23.0, -200 },
    };
    note ("Sinus 1 kHz stereo (oba kanały). Tolerancja EBU: ±0.1 LU.\n\n| Sygnał | fs | I (LUFS) | M (LUFS) | S (LUFS) |\n|---|---|---|---|---|");
    for (double fs : { 48000.0, 44100.0 })
        for (const auto& c : cases)
        {
            LoudnessMeter lm;
            lm.prepare (fs);
            std::vector<double> l, r;
            double phase = 0.0;
            for (const auto& s : c.segs)
            {
                const int n = (int) std::lround (s.sec * fs);
                const double a = dbToGain (s.db);
                for (int i = 0; i < n; ++i)
                {
                    const double v = a * std::sin (phase);
                    phase += kTwoPi * 1000.0 / fs;
                    l.push_back (v);
                }
            }
            r = l;
            const double* ptrs[2] = { l.data(), r.data() };
            lm.process (ptrs, 2, (int) l.size());
            note (std::string ("| ") + c.name + " | " + fmt (fs / 1000.0, 1) + " k | " + fmt (lm.getIntegrated(), 2) + " | "
                  + fmt (lm.getMomentary(), 2) + " | " + fmt (lm.getShortTerm(), 2) + " |");
            CHECK_NEAR (lm.getIntegrated(), c.expectI, 0.1, std::string (c.name) + " – zintegrowana");
            if (c.expectM > -100)
            {
                CHECK_NEAR (lm.getMomentary(), c.expectM, 0.1, std::string (c.name) + " – chwilowa (M)");
                CHECK_NEAR (lm.getShortTerm(), c.expectM, 0.1, std::string (c.name) + " – krótkoterminowa (S)");
            }
        }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (true_peak_bs1770, "TRUE PEAK zgodny z ITU-R BS.1770-4")
{
    note ("| Sygnał | fs | Szczyt próbkowy | True peak (zmierzony) | Oczekiwany |\n|---|---|---|---|---|");
    for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        struct Sig { const char* name; std::vector<double> v; double expect; };
        const int n = (int) fs;
        std::vector<Sig> sigs;
        // fs/4 z przesunięciem 45°: próbki = 0.707·A, rzeczywisty szczyt = A
        {
            std::vector<double> v ((size_t) n);
            for (int i = 0; i < n; ++i) v[(size_t) i] = 0.5 * std::sin (kPi * i / 2.0 + kPi / 4.0);
            sigs.push_back ({ "fs/4, faza 45°, A = −6.02 dB", v, gainToDb (0.5) });
        }
        sigs.push_back ({ "997 Hz, 0 dBFS", sine (n, fs, 997.0, 1.0), 0.0 });
        sigs.push_back ({ "10 kHz, −3 dBFS, faza 30°", sine (n, fs, 10000.0, dbToGain (-3.0), 0.5236), -3.0 });
        for (auto& s : sigs)
        {
            // łagodne narastanie 20 ms – mierzymy stan ustalony (nagły start daje prawdziwy przerost Gibbsa)
            const int fade = (int) (0.02 * fs);
            for (int i = 0; i < fade; ++i) s.v[(size_t) i] *= 0.5 - 0.5 * std::cos (kPi * i / fade);
            Buffer b { s.v };
            const double tp = gainToDb (truePeakBs1770 (b, fs));
            note (std::string ("| ") + s.name + " | " + fmt (fs / 1000.0, 1) + " k | " + fmt (gainToDb (maxAbs (s.v)), 2) + " dBFS | "
                  + fmt (tp, 2) + " dBTP | " + fmt (s.expect, 2) + " dBTP |");
            CHECK (tp <= s.expect + 0.2 && tp >= s.expect - 0.4, std::string (s.name) + ": tolerancja +0.2/−0.4 dB (EBU Tech 3341)");
        }
    }
}

// ---------------------------------------------------------------------------------------------
TEST_CASE (oversampling_filtry, "Oversampling: filtry półpasmowe i latencja etapów")
{
    const auto& ds = OversamplingDesigns::instance();
    note ("| Etap | Faza | Długość | Opóźnienie (próbki etapu) | Tłumienie zaporowe | Tętnienia |\n|---|---|---|---|---|---|");
    for (int ph = 0; ph < 2; ++ph)
        for (int k = 1; k <= kMaxOsStages; ++k)
        {
            const auto& s = ds.stage (k, (OsPhase) ph);
            const double pass = OversamplingDesigns::kPassbandEdge / (double) (1 << k), stop = 0.5 - pass;
            double ripple = 0.0, stopMax = -400.0;
            for (int i = 0; i <= 1000; ++i)
            {
                ripple = std::max (ripple, std::abs (gainToDb (firdesign::magnitudeAt (s.h, pass * i / 1000.0))));
                stopMax = std::max (stopMax, gainToDb (firdesign::magnitudeAt (s.h, stop + (0.5 - stop) * i / 1000.0)));
            }
            note ("| " + std::to_string (k) + " (" + std::to_string (1 << k) + "×) | " + (ph == 0 ? "liniowa" : "minimalna") + " | "
                  + std::to_string (s.h.size()) + " | " + fmt (s.groupDelay, 3) + " | " + fmt (stopMax, 1) + " dB | " + fmt (ripple, 6) + " dB |");
            CHECK (stopMax < -110.0, "tłumienie zaporowe > 110 dB");
            CHECK (ripple < 0.001, "tętnienia pasma przepustowego < 0.001 dB");
        }
}
