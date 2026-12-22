// Mateo Clipper Pro – okno wtyczki: panel rackowy 3U wg makiety (Etap 2).
// Układ w jednostkach logicznych makiety 1360 × 640, skalowany do rozmiaru okna (bazowo 1904 × 896).
#pragma once

#include "PluginProcessor.h"
#include "gui/Displays.h"
#include "../dsp/FFT.h"
#include <complex>

class PanelLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PanelLookAndFeel();
    float scale = 1.4f;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    void drawTooltip (juce::Graphics&, const juce::String& text, int w, int h) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& text, juce::Point<int> screenPos, juce::Rectangle<int> parentArea) override;
};

class MateoClipperProAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit MateoClipperProAudioProcessorEditor (MateoClipperProAudioProcessor&);
    ~MateoClipperProAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // Odświeża odczyty natychmiast (używane też przez narzędzie zrzutów ekranu).
    void updateReadouts();

    static constexpr float kW = 1360.0f, kH = 640.0f;
    static constexpr int kDefaultW = 1904, kDefaultH = 896;

private:
    void timerCallback() override { updateReadouts(); }
    void paintStatic (juce::Graphics&);
    void showNotice (const juce::String& text);

    template <typename T, typename... Args>
    T* add (juce::Rectangle<float> r, Args&&... args)
    {
        auto c = std::make_unique<T> (std::forward<Args> (args)...);
        auto* p = c.get();
        addAndMakeVisible (*p);
        comps.push_back (std::move (c));
        rects.push_back (r);
        return p;
    }

    MateoClipperProAudioProcessor& proc;
    PanelLookAndFeel lnf;
    std::unique_ptr<juce::TooltipWindow> tooltips;
    std::vector<std::unique_ptr<mateo::gui::LogicalComponent>> comps;
    std::vector<juce::Rectangle<float>> rects;
    juce::Image background;
    float scale = 1.4f;

    mateo::gui::VuMeter* vuGr = nullptr;
    mateo::gui::VuMeter* vuOut = nullptr;
    mateo::gui::AnalysisScreen* screen = nullptr;
    mateo::gui::ClipClockDisplay* clock = nullptr;
    mateo::gui::ZeroScrew* vuZero = nullptr;
    std::vector<mateo::gui::ValueBox*> boxes;
    std::vector<mateo::gui::DynamicText*> texts;
    std::vector<mateo::gui::Knob*> knobs;
    std::vector<mateo::gui::HeaderButton*> headerButtons;

    // stan wyświetlania (opadanie, przytrzymanie)
    float grHold = 0.0f, grNeedle = 0.0f, vuNeedle = 0.0f, clipHold = 0.0f, alchHold = 0.0f;
    float inDisp[2] { -120.0f, -120.0f }, outDisp[2] { -120.0f, -120.0f }, inPeakHold = -120.0f, pointDb = -120.0f;
    int inHoldFrames = 0;
    juce::String notice;
    double noticeUntilMs = 0.0;
    int headerStamp = -1;
    // FALA: historia szczytów z bufora silnika (wątek GUI)
    static constexpr int kWaveHistory = 600;  // 600 × 5 ms = 3 s
    std::vector<float> waveInHist = std::vector<float> (kWaveHistory, -120.0f), waveOutHist = std::vector<float> (kWaveHistory, -120.0f);
    int waveHead = 0;
    unsigned waveRead = 0;
    bool waveShown = false;
    size_t screenGoldIdx = 0, screenAlchIdx = 0;
    // Etap 3: tryby skali
    std::vector<float> waveGrHist = std::vector<float> (kWaveHistory, 0.0f);
    float inHoldCh[2] { -120.0f, -120.0f }, outHoldCh[2] { -120.0f, -120.0f }, outSampleMax = -120.0f;
    int inHoldFr[2] {}, outHoldFr[2] {};
    static constexpr int kLufsHistory = 600;  // 60 s co 100 ms
    std::vector<float> lufsInHist = std::vector<float> (kLufsHistory, -200.0f), lufsOutHist = std::vector<float> (kLufsHistory, -200.0f);
    int lufsHead = 0, lufsTick = 0;
    mateo::dsp::FFT fft;
    std::vector<std::complex<double>> fftBuf;
    std::vector<double> window;
    std::vector<float> specInDisp, specOutDisp;
    void updateSpectrum();
    void showPresetMenu (juce::Component* target);
    void showSaveDialog();
    bool presetModified = false;
    int presetCheckTick = 5;  // pierwsze odświeżenie od razu
    mateo::gui::HeaderButton* loudButton = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MateoClipperProAudioProcessorEditor)
};
