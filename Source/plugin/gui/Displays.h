// Mateo Clipper Pro – wskaźniki: VU za szybą (REDUKCJA SZCZYTÓW, POZIOM WYJŚCIOWY), ekran analizy
// z krzywą transferu i miernikami, ZEGAR CLIP. Wszystkie wartości pochodzą z silnika DSP.
#pragma once

#include "Controls.h"

namespace mateo::gui
{
class VuMeter : public LogicalComponent
{
public:
    enum class Type { Reduction, Output };
    explicit VuMeter (Type t) : type (t) { setInterceptsMouseClicks (false, false); }
    // pozycja wskazówki 0…1 (0 = lewy koniec skali)
    void setNeedle (float pos01) { if (std::abs (pos01 - needle) > 0.0004f) { needle = pos01; repaint(); } }
    void paintLogical (juce::Graphics&) override;
    void resized() override { cache = {}; }

    static float reductionToPos (float db) { return juce::jlimit (0.0f, 1.0f, db / 12.0f); }
    static juce::Path facePathFor (float w, float h);
    static float vuToPos (float vu) { return juce::jlimit (0.0f, 1.0f, std::pow (10.0f, (vu - 3.0f) / 20.0f)); }

private:
    void renderFace (juce::Graphics&);
    juce::Path facePath() const;
    juce::Point<float> pivot() const { return { local().getCentreX(), 146.0f }; }
    float angleFor (float pos) const { return juce::degreesToRadians (-46.0f + 92.0f * pos); }
    Type type;
    float needle = 0.0f;
    juce::Image cache;
};

// Śruba zera VU (klik zmienia poziom odniesienia 0 VU).
class ZeroScrew : public LogicalComponent, public juce::SettableTooltipClient
{
public:
    static void drawAt (juce::Graphics&, juce::Point<float> c, float r);
    std::function<void()> onClick;
    void paintLogical (juce::Graphics& g) override;
    void mouseUp (const juce::MouseEvent& e) override { if (onClick && local().contains (toLogical (e.position))) onClick(); }
};

struct ScreenData
{
    float inPeakDb[2] { -120.0f, -120.0f }, outPeakDb[2] { -120.0f, -120.0f };
    float inLufs = -200.0f, outLufs = -200.0f, inPeakHoldDb = -120.0f, truePeakDb = -120.0f, clipDb = 0.0f;
    float pointInDb = -120.0f;   // bieżący poziom wejścia (punkt na krzywej)
    double ceilingDb = 0.0;
    int clipMode = 1, goldChar = 0, goldRange = 0;
    double goldPercent = 0.0;
    bool zoomIn = false, zoomOut = false;
    bool wave = false;                       // przycisk FALA
    std::vector<float> waveInDb, waveOutDb;  // przebieg (najstarszy → najnowszy), szczyt co 5 ms

    // Etap 3 – tryby skali (indeks 0…9, 9 = krzywa transferu)
    int scaleMode = 9;
    std::vector<float> waveGrDb;                      // PRZYCIĘCIE w oknach 5 ms
    float inHoldDb[2] { -120.0f, -120.0f }, outHoldDb[2] { -120.0f, -120.0f };  // szczyty z podtrzymaniem 1,5 s
    float inVuDb = -120.0f, outVuDb = -120.0f, vuRefDb = -18.0f;               // poziom VU w dBFS i odniesienie 0 VU
    float inRmsDb = -120.0f, outRmsDb = -120.0f;                                // RMS (K-System)
    float inM = -200.0f, inS = -200.0f, inI = -200.0f, outM = -200.0f, outS = -200.0f, outI = -200.0f;
    std::vector<float> lufsHistIn, lufsHistOut;        // LUFS 3 s, co 100 ms (60 s)
    float tpHoldDb = -120.0f, outSampleMaxDb = -120.0f; // od resetu
    std::vector<float> specInDb, specOutDb;            // widmo w punktach logarytmicznych 20 Hz…20 kHz
};

class ScaleModeButton : public LogicalComponent
{
public:
    explicit ScaleModeButton (MateoClipperProAudioProcessor& p) : proc (p) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paintLogical (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    static juce::StringArray modeNames();

private:
    MateoClipperProAudioProcessor& proc;
};

class AnalysisScreen : public LogicalComponent
{
public:
    explicit AnalysisScreen (MateoClipperProAudioProcessor& p);
    void setData (const ScreenData& d) { data = d; repaint(); }
    void paintLogical (juce::Graphics&) override;
    void layoutChildren (float scale);
    void mouseDoubleClick (const juce::MouseEvent&) override;
    std::function<void (bool leftSide)> onToggleZoom;

private:
    void drawBars (juce::Graphics&, float x0, const float* db, bool zoom, bool labelsLeft);
    void drawCurve (juce::Graphics&);
    void drawWave (juce::Graphics&);
    void drawMode (juce::Graphics&, int mode);
    void drawHBar (juce::Graphics&, juce::Rectangle<float> r, float db, float lo, float hi, float holdDb, bool kZones, float redFrom);
    void mouseUp (const juce::MouseEvent&) override;
public:
    std::function<void (int mode)> onResetRequest;   // LUFS: reset zintegrowanej, Peak: reset podtrzymań
private:
    MateoClipperProAudioProcessor& proc;
    ScaleModeButton scaleButton;
    ScreenData data;
};

class ClipClockDisplay : public LogicalComponent
{
public:
    ClipClockDisplay() { setInterceptsMouseClicks (false, false); }
    void set (const juce::String& maxText, const juce::String& timeText)
    {
        if (maxText != maxT || timeText != timeT) { maxT = maxText; timeT = timeText; repaint(); }
    }
    void paintLogical (juce::Graphics&) override;

private:
    juce::String maxT { "0.00 dB" }, timeT { "--:--" };
};
} // namespace mateo::gui
