#include "Engine.h"

namespace mateo::dsp
{
namespace
{
constexpr double kRampSeconds = 0.020;

double dbParamToGain (double db) noexcept
{
    return db <= Engine::kMinusInfDb + 1.0e-9 ? 0.0 : dbToGain (db);
}

inline double goldGain (double a, double maxDb, double amount, double charMix) noexcept
{
    if (a >= 1.0) return 1.0;
    double w;
    if (charMix <= 0.0)      w = GoldCurve::weight (GoldCharacter::Classic, a);
    else if (charMix >= 1.0) w = GoldCurve::weight (GoldCharacter::Modern, a);
    else
    {
        const double wc = GoldCurve::weight (GoldCharacter::Classic, a);
        w = wc + (GoldCurve::weight (GoldCharacter::Modern, a) - wc) * charMix;
    }
    return std::exp (maxDb * amount * w * kLn10Over20);
}
} // namespace

void Engine::prepare (double sampleRate, int numChannels)
{
    fs = sampleRate;
    prepared = clampv (numChannels, 1, kMaxChannels);

    for (int c = 0; c < kMaxChannels; ++c)
    {
        up[c].prepare (kChunk);
        downWet[c].prepare (kChunk);
        downRef[c].prepare (kChunk);
    }
    box.prepare (fs, kChunk);
    ao.prepare (fs);
    clipLookahead = std::max (2, (int) std::lround (fs * 0.0001));
    for (int c = 0; c < kMaxChannels; ++c)
    {
        const int maxB = clipLookahead * (1 << kMaxOsStages) + 1;
        clipSmooth[c].prepare (maxB);
        clipSigDelay[c].prepare (maxB);
        clipReqDelay[c].prepare (maxB);
    }

    int maxOs = 0;
    for (int s = 0; s <= kMaxOsStages; ++s)
        for (auto ph : { OsPhase::Linear, OsPhase::Minimum })
            maxOs = std::max (maxOs, osLatencyInt (s, ph));
    const int maxLat = maxOs + clipLookahead + box.latency() + ao.latency() + 8;
    for (int c = 0; c < kMaxChannels; ++c)
    {
        dryDelay[c].prepare (maxLat);
        bypassDelay[c].prepare (maxLat);
        refDelay[c].prepare (maxLat);
        wetPad[c].prepare (maxOs + 8);
    }

    inLoud.prepare (fs);
    outLoud.prepare (fs);
    rawLoud.prepare (fs);
    rmsCoef = 1.0 - std::exp (-1.0 / (0.3 * fs));
    lmCoef = 1.0 - std::exp (-1.0 / (0.4 * fs));
    outTp.prepare (fs);

    for (int c = 0; c < kMaxChannels; ++c)
        for (auto* v : { &raw[c], &xin[c], &wetIn[c], &wet[c], &ref[c], &dry[c], &rawDel[c] })
            v->assign ((size_t) kChunk, 0.0);
    for (auto* v : { &gIn, &gOut, &gDry, &gWet, &gDelta, &gMix, &gBypass, &gUnity, &gFade, &unityPerSample })
        v->assign ((size_t) kChunk, 1.0);

    const int baseRamp = (int) std::lround (kRampSeconds * fs);
    for (auto* r : { &rIn, &rOut, &rDry, &rWet, &rDelta, &rMix }) r->setLength (baseRamp);
    rBypass.setLength ((int) std::lround (0.010 * fs));
    // VU: dwa człony 1. rzędu (krytycznie tłumione), 99 % wychylenia po 300 ms
    vuCoef = 1.0 - std::exp (-1.0 / ((0.300 / 6.64) * fs));
    waveLen = std::max (1, (int) std::lround (fs * 0.005));
    rUnity.setLength ((int) std::lround (0.050 * fs));

    reset();
}

void Engine::reset()
{
    for (int c = 0; c < kMaxChannels; ++c)
    {
        up[c].reset();
        downWet[c].reset();
        downRef[c].reset();
        dryDelay[c].clear();
        bypassDelay[c].clear();
        refDelay[c].clear();
        wetPad[c].clear();
        clipSmooth[c].reset();
        clipSigDelay[c].clear();
        clipReqDelay[c].clear (1.0); // wzmocnienie 1 = brak redukcji
        alchEnv[c] = {};
    }
    alchemia.reset();
    box.reset();
    ao.reset();
    inLoud.reset();
    outLoud.reset();
    rawLoud.reset();
    lmGain = lmTarget = 1.0;
    for (int c = 0; c < kMaxChannels; ++c) { vuIn1[c] = vuIn2[c] = msIn[c] = msOut[c] = 0.0; }
    outTp.reset();
    unityEin = unityEout = dispEin = dispEout = 0.0;
    unityComp = 1.0;
    clockMaxDb = 0.0;
    meterState.clockMaxDb.store (0.0f);
    meterState.clockTimeSeconds.store (-1.0);
    meterState.outTruePeakHold.store (0.0f);
    for (int c = 0; c < kMaxChannels; ++c) vu1[c] = vu2[c] = 0.0;
    meterState.outVu.store (0.0f);
    active = Topology {};
    fadeState = Fade::None;
    fadePos = 0;
    clipFadePos = -1;
    alchActive = false;
    immediateConfig = true;
}

int Engine::stagesForLevel (int level) const noexcept
{
    const int base = fs < 80000.0 ? 2 : 1; // 44.1/48 kHz: 4×/8×/16×, 88.2 kHz i wyżej: 2×/4×/8×
    return clampv (base + clampv (level, 0, 2), 0, kMaxOsStages);
}

int Engine::osLatencyInt (int stages, OsPhase phase) const noexcept
{
    return (int) std::lround (OversamplingDesigns::instance().latency (stages, phase));
}

int Engine::reportedLatency (const EngineParams& p) const noexcept
{
    const auto phase = p.osPhase == 1 ? OsPhase::Minimum : OsPhase::Linear;
    int os;
    if (forcedStages >= 0)
        os = osLatencyInt (forcedStages, phase);
    else
        os = std::max (osLatencyInt (stagesForLevel (p.osLive), phase), osLatencyInt (stagesForLevel (p.osRender), phase));
    return os + clipLookahead + box.latency() + ao.latency();
}

Engine::Topology Engine::desiredTopology (const EngineParams& p, int numCh, bool nonRealtime) const noexcept
{
    Topology t;
    t.phase   = p.osPhase == 1 ? OsPhase::Minimum : OsPhase::Linear;
    t.stages  = forcedStages >= 0 ? clampv (forcedStages, 0, kMaxOsStages)
                                  : stagesForLevel (nonRealtime ? p.osRender : p.osLive);
    t.stereo  = numCh == 2 ? clampv (p.stereoMode, 0, 2) : 0;
    t.latency = reportedLatency (p);
    return t;
}

void Engine::applyTopology (const Topology& t) noexcept
{
    active = t;
    osRate = fs * (double) (1 << t.stages);
    for (int c = 0; c < kMaxChannels; ++c)
    {
        up[c].configure (t.stages, t.phase);
        downWet[c].configure (t.stages, t.phase);
        downRef[c].configure (t.stages, t.phase);
        clipSmooth[c].setLength (clipLookahead * (1 << t.stages) + 1);
        clipSigDelay[c].clear();
        clipReqDelay[c].clear (1.0);
        alchEnv[c] = {};
    }
    padSamples = std::max (0, t.latency - (osLatencyInt (t.stages, t.phase) + clipLookahead + box.latency() + ao.latency()));
    alchemia.configure (osRate);
    alchActive = false;

    const int osRamp = (int) std::lround (kRampSeconds * osRate);
    for (auto* r : { &rCeil, &rGoldAmt, &rGoldMax, &rGoldChar, &rAlchAmt, &rAlchMode, &rClipFilter }) r->setLength (osRamp);
    clipFadeLen = std::max (1, (int) std::lround (0.010 * osRate));
    unityAlpha  = std::exp (-1.0 / (1.5 * osRate));
    dispAlpha   = std::exp (-1.0 / (0.3 * osRate));
    stereoNow = t.stereo;

    meterState.latencySamples.store (t.latency);
    meterState.osFactor.store (1 << t.stages);
}

void Engine::setTargets (const EngineParams& p, int, bool immediate) noexcept
{
    const double inDb  = clampv (p.inTrimDb, -12.0, 12.0);
    const double outDb = p.trimLink ? clampv (-inDb + clampv (p.trimOffsetDb, -12.0, 12.0), -12.0, 12.0)
                                    : clampv (p.outTrimDb, -12.0, 12.0);
    const double wetG = dbParamToGain (clampv (p.wetDb, kMinusInfDb, 0.0));
    const double dryG = p.mixLink ? clampv ((1.0 - wetG) * dbToGain (clampv (p.mixOffsetDb, -12.0, 12.0)), 0.0, 1.0)
                                  : dbParamToGain (clampv (p.dryDb, kMinusInfDb, 0.0));

    rIn.setTarget (dbToGain (inDb));
    rOut.setTarget (dbToGain (outDb));
    rDry.setTarget (p.dryMute ? 0.0 : dryG);
    rWet.setTarget (p.wetMute ? 0.0 : wetG);
    rDelta.setTarget (p.delta ? 1.0 : 0.0);
    rMix.setTarget (clampv (p.mixPercent, 0.0, 100.0) * 0.01);
    rBypass.setTarget (p.bypass ? 1.0 : 0.0);
    lmWanted = p.loudnessMatch;
    rUnity.setTarget (p.goldUnity ? 1.0 : 0.0);

    ceilingBaseLin = dbToGain (clampv (p.ceilingDb, -24.0, 0.0));
    rCeil.setTarget (ceilingBaseLin);
    rGoldAmt.setTarget (clampv (p.goldPercent, 0.0, 100.0) * 0.01);
    rGoldMax.setTarget (p.goldRange == 1 ? GoldCurve::kGentleDb : GoldCurve::kFullDb);
    rGoldChar.setTarget (p.goldCharacter == 1 ? 1.0 : 0.0);
    rAlchAmt.setTarget (clampv (p.alchemyPercent, 0.0, 100.0) * 0.01);
    rAlchMode.setTarget (p.alchemyMode == 1 ? 1.0 : 0.0);
    rClipFilter.setTarget (p.clipFilter ? 1.0 : 0.0);

    clipModeTarget = (ClipMode) clampv (p.clipMode, 0, 3);
    aoEnabled  = p.antiOvershoot && clipModeTarget != ClipMode::Off;
    boxOnNow   = p.boxOn;
    boxModeNow = clampv (p.boxMode, 0, 2);

    if (immediate)
    {
        for (auto* r : { &rIn, &rOut, &rDry, &rWet, &rDelta, &rMix, &rBypass, &rUnity,
                         &rCeil, &rGoldAmt, &rGoldMax, &rGoldChar, &rAlchAmt, &rAlchMode, &rClipFilter })
            r->reset (r->getTarget());
        clipCur = clipFrom = clipModeTarget;
        clipFadePos = -1;
    }
}

void Engine::process (double* const* channels, int numChannels, int numSamples,
                      const EngineParams& p, const TransportInfo& t, bool nonRealtime) noexcept
{
    if (numSamples <= 0 || prepared == 0) return;
    const int numCh = clampv (numChannels, 1, prepared);
    nonRealtimeNow = nonRealtime;

    if (clockResetRequest.exchange (false))
    {
        clockMaxDb = 0.0;
        meterState.clockMaxDb.store (0.0f);
        meterState.clockTimeSeconds.store (-1.0);
    }
    if (loudnessResetRequest.exchange (false))
    {
        inLoud.resetIntegrated();
        outLoud.resetIntegrated();
        meterState.outTruePeakHold.store (0.0f);
    }

    const Topology want = desiredTopology (p, numCh, nonRealtime);
    if (immediateConfig)
    {
        applyTopology (want);
        setTargets (p, numCh, true);
        immediateConfig = false;
        fadeState = Fade::None;
    }
    else
    {
        setTargets (p, numCh, false);
        if (fadeState == Fade::None && want != active) { fadeState = Fade::Out; fadePos = 0; }
    }

    int offset = 0;
    while (offset < numSamples)
    {
        int len = std::min (kChunk, numSamples - offset);
        if (fadeState == Fade::Out) len = std::min (len, kFadeSamples - fadePos);

        for (int i = 0; i < len; ++i)
        {
            const double k = (double) (fadePos + i + 1) / (double) kFadeSamples;
            gFade[(size_t) i] = fadeState == Fade::Out ? std::max (0.0, 1.0 - k)
                              : fadeState == Fade::In  ? std::min (1.0, k) : 1.0;
        }

        double* io[kMaxChannels] = { channels[0] + offset, numCh > 1 ? channels[1] + offset : nullptr };
        processChunk (io, numCh, len, offset, t);

        if (fadeState != Fade::None)
        {
            fadePos += len;
            if (fadePos >= kFadeSamples)
            {
                fadePos = 0;
                if (fadeState == Fade::Out)
                {
                    applyTopology (desiredTopology (p, numCh, nonRealtime));
                    fadeState = Fade::In;
                }
                else
                    fadeState = Fade::None;
            }
        }
        offset += len;
    }

    meterState.inMomentary.store ((float) inLoud.getMomentary());
    meterState.inShortTerm.store ((float) inLoud.getShortTerm());
    meterState.inIntegrated.store ((float) inLoud.getIntegrated());
    meterState.outMomentary.store ((float) outLoud.getMomentary());
    meterState.outShortTerm.store ((float) outLoud.getShortTerm());
    meterState.outIntegrated.store ((float) outLoud.getIntegrated());
    meterState.goldGainDb.store ((float) (dispEin > 1.0e-20 ? 10.0 * std::log10 (dispEout / dispEin) : 0.0));
    meterState.unityGainDb.store ((float) gainToDb (1.0 + rUnity.getCurrent() * (unityComp - 1.0)));
}

void Engine::processChunk (double* const* io, int numCh, int n, int blockOffset, const TransportInfo& t) noexcept
{
    const size_t un = (size_t) n;
    for (size_t i = 0; i < un; ++i)
    {
        gIn[i] = rIn.next();
        gOut[i] = rOut.next();
        gDry[i] = rDry.next();
        gWet[i] = rWet.next();
        gDelta[i] = rDelta.next();
        gMix[i] = rMix.next();
        gBypass[i] = rBypass.next();
        gUnity[i] = rUnity.next();
    }

    const int L = active.latency;

    // wejście, obejście (surowe wejście opóźnione), Input Trim, miernik wejścia
    for (int c = 0; c < numCh; ++c)
    {
        double peak = 0.0;
        for (size_t i = 0; i < un; ++i)
        {
            const double r = io[c][i];
            raw[c][i] = r;
            rawDel[c][i] = bypassDelay[c].process (r, L);
            const double x = r * gIn[i];
            xin[c][i] = x;
            peak = std::max (peak, std::abs (x));
            vuIn1[c] += (std::abs (x) - vuIn1[c]) * vuCoef;
            vuIn2[c] += (vuIn1[c] - vuIn2[c]) * vuCoef;
            msIn[c] += (x * x - msIn[c]) * rmsCoef;
            dry[c][i] = dryDelay[c].process (x, L);
        }
        atomicMax (meterState.inPeak[c], (float) peak);
    }
    {
        const double* ptrs[kMaxChannels] = { xin[0].data(), xin[1].data() };
        inLoud.process (ptrs, numCh, n);
        const double* rp[kMaxChannels] = { raw[0].data(), raw[1].data() };
        rawLoud.process (rp, numCh, n);
    }

    // M/S (kodowanie) – liniowe, więc może być przed upsamplingiem
    const bool ms = numCh == 2 && stereoNow == 2;
    for (size_t i = 0; i < un; ++i)
    {
        if (ms)
        {
            wetIn[0][i] = 0.5 * (xin[0][i] + xin[1][i]);
            wetIn[1][i] = 0.5 * (xin[0][i] - xin[1][i]);
        }
        else
            for (int c = 0; c < numCh; ++c) wetIn[c][i] = xin[c][i];
    }

    // upsampling; tor referencyjny dla DELTA = ten sam sygnał przez identyczny downsampling, bez obróbki
    double* os[kMaxChannels] = { nullptr, nullptr };
    for (int c = 0; c < numCh; ++c)
    {
        os[c] = up[c].process (wetIn[c].data(), n);
        downRef[c].process (os[c], ref[c].data(), n);
    }

    runOversampled (os, numCh, n);

    for (int c = 0; c < numCh; ++c) downWet[c].process (os[c], wet[c].data(), n);

    if (ms)
        for (size_t i = 0; i < un; ++i)
        {
            const double wm = wet[0][i], wsd = wet[1][i];
            wet[0][i] = wm + wsd; wet[1][i] = wm - wsd;
            const double rm = ref[0][i], rsd = ref[1][i];
            ref[0][i] = rm + rsd; ref[1][i] = rm - rsd;
        }

    // BOX TONE (faza liniowa) przed ANTI-OVERSHOOT, żeby jego przerosty też były pilnowane
    box.beginChunk (n, boxOnNow, boxModeNow);
    for (int c = 0; c < numCh; ++c) box.processChannel (c, wet[c].data(), wet[c].data(), n);

    {
        double* wp[kMaxChannels] = { wet[0].data(), wet[1].data() };
        ao.process (wp, numCh, n, ceilingBaseLin, aoEnabled, stereoNow != 1);
    }

    const int refLat = clipLookahead + box.latency() + ao.latency() + padSamples;
    for (int c = 0; c < numCh; ++c)
    {
        double peak = 0.0;
        for (size_t i = 0; i < un; ++i)
        {
            double w = wetPad[c].process (wet[c][i], padSamples);
            const double rf = refDelay[c].process (ref[c][i], refLat);
            w *= 1.0 + gUnity[i] * (unityPerSample[i] - 1.0); // KOMP. UNITY (tylko tłumienie, ≤ 0 dB)

            double normal = gDry[i] * dry[c][i] + gWet[i] * w;
            // MIKS RÓWNOLEGŁY 0–100 %: przenikanie wejścia (wyrównanego w czasie) i wyniku sekcji SUCHY/MOKRY
            if (gMix[i] < 1.0) normal = dry[c][i] + (normal - dry[c][i]) * gMix[i];
            double y = normal;
            if (gDelta[i] > 0.0)
            {
                const double d = gWet[i] * (w - rf);
                y = normal + (d - normal) * gDelta[i];
            }
            y *= gOut[i];

            const double b = gBypass[i];
            if (b >= 1.0)     y = rawDel[c][i];
            else if (b > 0.0) y = y + (rawDel[c][i] - y) * b;

            if (gFade[i] != 1.0) y *= gFade[i];
            io[c][i] = y;
            peak = std::max (peak, std::abs (y));
            vu1[c] += (std::abs (y) - vu1[c]) * vuCoef;
            vu2[c] += (vu1[c] - vu2[c]) * vuCoef;
            msOut[c] += (y * y - msOut[c]) * rmsCoef;
        }
        atomicMax (meterState.outPeak[c], (float) peak);
    }
    // przebieg FALA: szczyt w oknach 5 ms (+ PRZYCIĘCIE bloku dla trybu „Animowana”)
    const double chunkGrDb = gainToDb (chunkMaxGr, 0.0);
    waveAccGr = std::max (waveAccGr, chunkGrDb);
    {
        // widmo: suma kanałów / liczba kanałów, wejście i wyjście
        const unsigned w0 = meterState.specWrite.load (std::memory_order_relaxed);
        const double k = 1.0 / (double) numCh;
        for (size_t i = 0; i < un; ++i)
        {
            double si = 0.0, so = 0.0;
            for (int c = 0; c < numCh; ++c) { si += xin[c][i]; so += io[c][i]; }
            const unsigned idx = (w0 + (unsigned) i) % MeterState::kSpecSize;
            meterState.specIn[idx].store ((float) (si * k), std::memory_order_relaxed);
            meterState.specOut[idx].store ((float) (so * k), std::memory_order_relaxed);
        }
        meterState.specWrite.store (w0 + (unsigned) un, std::memory_order_release);
    }
    for (size_t i = 0; i < un; ++i)
    {
        double mi = 0.0, mo = 0.0;
        for (int c = 0; c < numCh; ++c) { mi = std::max (mi, std::abs (xin[c][i])); mo = std::max (mo, std::abs (io[c][i])); }
        waveAccIn = std::max (waveAccIn, mi);
        waveAccOut = std::max (waveAccOut, mo);
        if (++waveCount >= waveLen)
        {
            const unsigned w = meterState.waveWrite.load (std::memory_order_relaxed);
            meterState.waveIn[w % MeterState::kWaveSize].store ((float) waveAccIn, std::memory_order_relaxed);
            meterState.waveOut[w % MeterState::kWaveSize].store ((float) waveAccOut, std::memory_order_relaxed);
            meterState.waveGr[w % MeterState::kWaveSize].store ((float) waveAccGr, std::memory_order_relaxed);
            meterState.waveWrite.store (w + 1, std::memory_order_release);
            waveAccIn = waveAccOut = 0.0;
            waveAccGr = chunkGrDb;  // okno zaczęte w tym bloku też należy do jego przycięcia
            waveCount = 0;
        }
    }
    {
        // średnia wyprostowana × π/(2√2) = wartość skuteczna dla sinusa (kalibracja VU)
        double vu = 0.0;
        for (int c = 0; c < numCh; ++c) vu = std::max (vu, vu2[c]);
        meterState.outVu.store ((float) (vu * 1.1107207345395915));
        double vi = 0.0, ri = 0.0, ro = 0.0;
        for (int c = 0; c < numCh; ++c) { vi = std::max (vi, vuIn2[c]); ri = std::max (ri, msIn[c]); ro = std::max (ro, msOut[c]); }
        meterState.inVu.store ((float) (vi * 1.1107207345395915));
        meterState.inRms.store ((float) std::sqrt (ri));
        meterState.outRms.store ((float) std::sqrt (ro));
    }
    {
        const double* ptrs[kMaxChannels] = { io[0], numCh > 1 ? io[1] : nullptr };
        outLoud.process (ptrs, numCh, n);
        outTp.process (ptrs, numCh, n);
        const float tp = (float) outTp.takeBlockMax();
        atomicMax (meterState.outTruePeak, tp);
        atomicMax (meterState.outTruePeakHold, tp);
    }

    // WYRÓWNAJ GŁOŚNOŚĆ: odsłuch na żywo przy głośności surowego wejścia (LUFS 3 s). Mierniki powyżej pokazują
    // wyjście bez tej korekty (tak jak przy eksporcie). Przy renderowaniu offline korekta jest zawsze wyłączona.
    {
        const bool on = lmWanted && ! nonRealtimeNow;
        if (on)
        {
            const double a = rawLoud.getShortTerm(), b = outLoud.getShortTerm();
            if (a > -70.0 && b > -70.0) lmTarget = dbToGain (clampv (a - b, -24.0, 24.0));
        }
        else
            lmTarget = 1.0;
        if (on || std::abs (lmGain - 1.0) > 1.0e-12)
        {
            for (size_t i = 0; i < un; ++i)
            {
                lmGain += (lmTarget - lmGain) * lmCoef;
                const double g = 1.0 + (lmGain - 1.0) * (1.0 - gBypass[i]);  // obejście: zawsze surowe wejście
                for (int c = 0; c < numCh; ++c) io[c][i] *= g;
            }
            if (! on && std::abs (lmGain - 1.0) < 1.0e-6) lmGain = 1.0;
        }
        meterState.loudnessMatchDb.store ((float) gainToDb (lmGain));
        meterState.loudnessMatchActive.store (on);
        meterState.rawShortTerm.store ((float) rawLoud.getShortTerm());
    }

    // odczyty i ZEGAR CLIP
    const double grDb = gainToDb (chunkMaxGr, 0.0);
    atomicMax (meterState.clipReductionDb, (float) grDb);
    atomicMax (meterState.aoReductionDb, (float) ao.lastMaxReductionDb());
    atomicMax (meterState.alchemyAttDb, (float) chunkMaxAlch);
    atomicMax (meterState.clipperInPeak, (float) chunkClipperIn);
    if (grDb > clockMaxDb + 1.0e-9)
    {
        clockMaxDb = grDb;
        meterState.clockMaxDb.store ((float) grDb);
        const int F = 1 << active.stages;
        const double upLat = 0.5 * OversamplingDesigns::instance().latency (active.stages, active.phase);
        const double pos = (double) blockOffset + (double) chunkMaxGrIndex / (double) F - upLat - (double) clipLookahead;
        meterState.clockTimeSeconds.store (t.hasTime ? std::max (0.0, t.timeSeconds + pos / fs) : -1.0);
    }
}

void Engine::runOversampled (double* const* os, int numCh, int nBase) noexcept
{
    const int F = 1 << active.stages;
    const int N = nBase * F;
    const bool linked = numCh == 2 && stereoNow == 0;

    chunkMaxGr = 1.0;
    chunkMaxGrIndex = 0;
    chunkMaxAlch = 0.0;
    chunkClipperIn = 0.0;

    if (clipFadePos < 0 && clipModeTarget != clipCur)
    {
        clipFrom = clipCur;
        clipCur = clipModeTarget;
        clipFadePos = 0;
    }

    const bool alchOn = rAlchAmt.getCurrent() > 0.0 || rAlchAmt.getTarget() > 0.0;
    if (! alchOn && alchActive)
    {
        alchemia.reset();
        for (auto& e : alchEnv) e = {};
    }
    alchActive = alchOn;

    const int clipDelay = clipLookahead * F; // = B − 1 próbek oversamplingu (całkowita liczba próbek bazowych)

    for (int j = 0; j < N; ++j)
    {
        const double ceil = rCeil.next(), invCeil = 1.0 / ceil;
        const double gAmt = rGoldAmt.next(), gMax = rGoldMax.next(), gChar = rGoldChar.next();
        const double aAmt = rAlchAmt.next(), aMode = rAlchMode.next(), fMix = rClipFilter.next();

        const bool clipFading = clipFadePos >= 0;
        double clipW = 1.0;
        if (clipFading)
        {
            clipW = (double) (clipFadePos + 1) / (double) clipFadeLen;
            if (++clipFadePos >= clipFadeLen) clipFadePos = -1;
        }

        double s[kMaxChannels] = { os[0][j], numCh > 1 ? os[1][j] : 0.0 };

        // ---- GOLD: nieliniowe wzmocnienie próbka po próbce (bez attack/release)
        double ein = 0.0, eout = 0.0;
        for (int c = 0; c < numCh; ++c) ein += s[c] * s[c];
        if (gAmt > 0.0)
        {
            if (linked)
            {
                const double g = goldGain (std::max (std::abs (s[0]), std::abs (s[1])) * invCeil, gMax, gAmt, gChar);
                s[0] *= g; s[1] *= g;
            }
            else
                for (int c = 0; c < numCh; ++c) s[c] *= goldGain (std::abs (s[c]) * invCeil, gMax, gAmt, gChar);
        }
        for (int c = 0; c < numCh; ++c) eout += s[c] * s[c];
        unityEin  = ein  + (unityEin  - ein)  * unityAlpha;
        unityEout = eout + (unityEout - eout) * unityAlpha;
        dispEin   = ein  + (dispEin   - ein)  * dispAlpha;
        dispEout  = eout + (dispEout  - eout) * dispAlpha;

        // ---- ALCHEMIA: dynamiczne tłumienie środka i góry przy zbliżaniu się do sufitu
        if (alchOn)
        {
            if (linked)
            {
                alchemia.updateEnvelope (alchEnv[0], std::max (std::abs (s[0]), std::abs (s[1])) * invCeil);
                const double a0 = aMode < 1.0 ? alchemia.attenuationDb (alchEnv[0], 0, aAmt) : 0.0;
                const double a1 = aMode > 0.0 ? alchemia.attenuationDb (alchEnv[0], 1, aAmt) : 0.0;
                const auto g = Alchemia::gainsFor (a0, a1);
                s[0] = alchemia.processChannel (0, s[0], g, aMode);
                s[1] = alchemia.processChannel (1, s[1], g, aMode);
                chunkMaxAlch = std::max (chunkMaxAlch, a0 + (a1 - a0) * aMode);
            }
            else
                for (int c = 0; c < numCh; ++c)
                {
                    alchemia.updateEnvelope (alchEnv[c], std::abs (s[c]) * invCeil);
                    const double a0 = aMode < 1.0 ? alchemia.attenuationDb (alchEnv[c], 0, aAmt) : 0.0;
                    const double a1 = aMode > 0.0 ? alchemia.attenuationDb (alchEnv[c], 1, aAmt) : 0.0;
                    const auto g = Alchemia::gainsFor (a0, a1);
                    s[c] = alchemia.processChannel (c, s[c], g, aMode);
                    chunkMaxAlch = std::max (chunkMaxAlch, a0 + (a1 - a0) * aMode);
                }
        }

        // ---- CLIPPER
        const double kneeMin = clipFading ? std::min (ClipCurve::kneeStart (clipCur), ClipCurve::kneeStart (clipFrom))
                                          : ClipCurve::kneeStart (clipCur);
        auto blended = [&] (double u)
        {
            const double sc = ClipCurve::shape (clipCur, u);
            if (! clipFading) return sc;
            const double sf = ClipCurve::shape (clipFrom, u);
            return sf + (sc - sf) * clipW;
        };

        // wymagane wzmocnienie clippera (krzywa CLASSIC / MODERN / HARD): g = kształt(u) / u
        double greq[kMaxChannels] = { 1.0, 1.0 };
        if (linked)
        {
            const double m = std::max (std::abs (s[0]), std::abs (s[1]));
            chunkClipperIn = std::max (chunkClipperIn, m);
            const double u = m * invCeil;
            if (u > kneeMin) greq[0] = blended (u) / u;
        }
        else
            for (int c = 0; c < numCh; ++c)
            {
                const double a = std::abs (s[c]);
                chunkClipperIn = std::max (chunkClipperIn, a);
                const double u = a * invCeil;
                if (u > kneeMin) greq[c] = blended (u) / u;
            }

        // FILTR CLIP / LPF: wzmocnienie wygładzone (≤ wymaganego), przenikanie z niewygładzonym;
        // sygnał opóźniony o B−1 próbek – latencja stała niezależnie od włączenia filtra
        const int groups = linked ? 1 : numCh;
        double g[kMaxChannels] = { 1.0, 1.0 };
        double gr = 1.0;
        for (int k = 0; k < groups; ++k)
        {
            const double gs = clipSmooth[k].step (greq[k]);
            const double gd = clipReqDelay[k].process (greq[k], clipDelay);
            g[k] = gd + fMix * (gs - gd);
            gr = std::max (gr, 1.0 / g[k]);
        }
        double y[kMaxChannels];
        for (int c = 0; c < numCh; ++c)
            y[c] = clipSigDelay[c].process (s[c], clipDelay) * g[linked ? 0 : c];

        for (int c = 0; c < numCh; ++c) os[c][j] = y[c];

        if (gr > chunkMaxGr) { chunkMaxGr = gr; chunkMaxGrIndex = j; }

        if ((j & (F - 1)) == F - 1)
        {
            if (unityEout > 1.0e-24)
                unityComp = clampv (std::sqrt (unityEin / unityEout), dbToGain (-6.5), 1.0);
            unityPerSample[(size_t) (j / F)] = unityComp;
        }
    }
}
} // namespace mateo::dsp
