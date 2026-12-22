// Mateo Clipper Pro – kontrolki panelu 3U (gałki, dźwignie, diody, listy, przyciski nagłówka).
// Każda kontrolka rysuje się w jednostkach logicznych makiety; edytor tylko ją skaluje.
#pragma once

#include "../PluginProcessor.h"
#include "Theme.h"

namespace mateo::gui
{
class LogicalComponent : public juce::Component
{
public:
    void setLogicalBounds (juce::Rectangle<float> r, float scale)
    {
        lr = r;
        setBounds (juce::Rectangle<int>::leftTopRightBottom (juce::roundToInt (r.getX() * scale), juce::roundToInt (r.getY() * scale),
                                                             juce::roundToInt (r.getRight() * scale), juce::roundToInt (r.getBottom() * scale)));
    }
    juce::Rectangle<float> logicalBounds() const { return lr; }
    float sx() const { return lr.getWidth() > 0 ? (float) getWidth() / lr.getWidth() : 1.0f; }
    float sy() const { return lr.getHeight() > 0 ? (float) getHeight() / lr.getHeight() : 1.0f; }
    juce::Point<float> toLogical (juce::Point<float> p) const { return { p.x / sx(), p.y / sy() }; }
    juce::Rectangle<float> local() const { return { 0.0f, 0.0f, lr.getWidth(), lr.getHeight() }; }

    void paint (juce::Graphics& g) final
    {
        g.addTransform (juce::AffineTransform::scale (sx(), sy()));
        paintLogical (g);
    }
    virtual void paintLogical (juce::Graphics&) = 0;

private:
    juce::Rectangle<float> lr;
};

// ---------------------------------------------------------------------------------------------
class Knob : public LogicalComponent, public juce::SettableTooltipClient
{
public:
    using Map = std::function<double (double)>;
    Knob (MateoClipperProAudioProcessor&, const char* paramId, KnobStyle, float startDeg, float endDeg,
          Map posFromValue = {}, Map valueFromPos = {}, int steps = 0);

    // Tryb powiązany (POŁĄCZ TRIM / POWIĄŻ): gałka pokazuje wartość wyliczoną, a ruch zmienia inny parametr.
    std::function<bool()> isLinked;
    std::function<double()> linkedValue;                 // wartość pokazywana w trybie powiązanym
    juce::RangedAudioParameter* linkedTarget = nullptr;  // parametr zmieniany ruchem w trybie powiązanym
    Map linkedTargetFromShown;                           // wartość pokazana -> wartość parametru docelowego
    juce::RangedAudioParameter* shiftTarget = nullptr;   // Shift + ruch (w trybie powiązanym) zmienia ten parametr
    bool clickCycles = false;                            // przełącznik obrotowy: klik = następna pozycja
    juce::String caption;                                // podpis pod pokrętłem (pokrętła na ekranie)
    std::function<juce::String (double)> valueText;      // tekst na nasadce suwaka (Fader)
    bool ledBipolar = false;                             // pierścień diod świeci od środka (trimy ±12 dB)

    void paintLogical (juce::Graphics&) override;
    bool hitTest (int x, int y) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void refreshLinked() { repaint(); }

private:
    double shownPos() const;
    void setFromPos (double pos, bool asGesturePart);
    void setParamPlain (juce::RangedAudioParameter& p, double v, bool gesture);

    MateoClipperProAudioProcessor& proc;
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment attachment;
    KnobStyle style;
    float start, end;
    Map posFrom, valueFrom;
    int steps;
    double value = 0.0, dragPos = 0.0, dragStartPos = 0.0, dragStartShift = 0.0;
    bool dragging = false, moved = false, shiftMode = false;
};

// ---------------------------------------------------------------------------------------------
class Lever : public LogicalComponent, public juce::SettableTooltipClient
{
public:
    Lever (MateoClipperProAudioProcessor&, const char* paramId, bool inverted, float nutR, float leverLen);
    void paintLogical (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    MateoClipperProAudioProcessor& proc;
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment attachment;
    bool inverted;
    float nutR, len;
    float norm = 0.0f;
};

// Dioda (opcjonalnie z podpisem); klikalna przełącza parametr bool.
class LedToggle : public LogicalComponent, public juce::SettableTooltipClient
{
public:
    LedToggle (MateoClipperProAudioProcessor&, const char* paramId, juce::Colour, juce::String label, bool clickable,
               bool inverted = false, float ledR = 4.0f, float fontH = 11.0f);
    void paintLogical (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    MateoClipperProAudioProcessor& proc;
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment attachment;
    juce::Colour colour;
    juce::String text;
    bool clickable, inverted;
    float ledR, fontH;
    float norm = 0.0f;
};

// Lista diod dla parametru wyboru (BOX TONE pionowo, STEREO poziomo).
class LedRadio : public LogicalComponent
{
public:
    struct Item { juce::String label; juce::Point<float> led; };
    LedRadio (MateoClipperProAudioProcessor&, const char* paramId, std::vector<Item>, float fontH, float labelGap);
    void paintLogical (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    MateoClipperProAudioProcessor& proc;
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment attachment;
    std::vector<Item> items;
    float fontH, gap;
    int index = 0;
};

// Przełącznik segmentowy (FAZA: LINIOWA | MINIMALNA).
class Segmented : public LogicalComponent
{
public:
    Segmented (MateoClipperProAudioProcessor&, const char* paramId);
    void paintLogical (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    MateoClipperProAudioProcessor& proc;
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment attachment;
    int index = 0;
};

// Lista rozwijana w stylu panelu (ODSŁUCH / EKSPORT oversamplingu) – tekst zależny od częstotliwości.
class OsDropdown : public LogicalComponent
{
public:
    OsDropdown (MateoClipperProAudioProcessor&, const char* paramId);
    void paintLogical (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    static juce::String itemText (int level, double fs);

private:
    MateoClipperProAudioProcessor& proc;
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment attachment;
    int index = 0;
};

// Prostokąt wartości (czarne okienko ze złotym/niebieskim tekstem).
class ValueBox : public LogicalComponent
{
public:
    ValueBox (std::function<juce::String()> textFn, juce::Colour c, float fontHeight)
        : colour (c), fn (std::move (textFn)), fontH (fontHeight) { setInterceptsMouseClicks (false, false); }
    void update() { auto t = fn(); if (t != current) { current = t; repaint(); } }
    void paintLogical (juce::Graphics&) override;
    juce::Colour colour;

private:
    std::function<juce::String()> fn;
    juce::String current;
    float fontH;
};

// Tekst dynamiczny (podpisy zależne od stanu), opcjonalnie klikalny.
class DynamicText : public LogicalComponent, public juce::SettableTooltipClient
{
public:
    DynamicText (std::function<juce::StringArray()> textFn, float fontHeight, juce::Colour c, juce::Justification j)
        : fn (std::move (textFn)), fontH (fontHeight), colour (c), just (j) {}
    std::function<void()> onDoubleClick;
    void update() { auto t = fn(); if (t != lines) { lines = t; repaint(); } }
    void paintLogical (juce::Graphics&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override { if (onDoubleClick) onDoubleClick(); }

private:
    std::function<juce::StringArray()> fn;
    juce::StringArray lines;
    float fontH;
    juce::Colour colour;
    juce::Justification just;
};

// Przyciski nagłówka
class HeaderButton : public LogicalComponent, public juce::SettableTooltipClient
{
public:
    enum class Kind { Prev, Next, Save, Undo, Redo, Text, Loudness, Presets };
    HeaderButton (Kind k, juce::String label = {}) : kind (k), text (std::move (label)) {}
    std::function<void()> onClick;
    std::function<bool()> isActive;   // podświetlenie (A/B, dioda)
    std::function<bool()> isEnabled;  // przyciemnienie, gdy brak akcji (np. nic do cofnięcia)
    void paintLogical (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { pressed = true; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void setText (const juce::String& t) { if (t != text) { text = t; repaint(); } }

private:
    Kind kind;
    juce::String text;
    bool pressed = false;
};

// Kwadratowy przycisk z ikoną krzywej (BOX TONE / CLIPPER / GOLD) – podświetlany, z nazwą trybu pod spodem.
class CurveButton : public LogicalComponent, public juce::SettableTooltipClient, private juce::Timer
{
public:
    enum class Kind { BoxTone, Clipper, Gold };
    CurveButton (MateoClipperProAudioProcessor&, Kind);
    void paintLogical (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    static constexpr float kLabelH = 18.0f;

private:
    void timerCallback() override;
    juce::Rectangle<float> buttonRect() const { return local().withTrimmedBottom (kLabelH).reduced (1.5f); }
    juce::Rectangle<float> lpfRect() const { auto b = buttonRect(); return { b.getX() + 1.5f, b.getY() + 1.5f, 18.0f, 12.0f }; }
    bool lit() const;
    int mode() const;
    MateoClipperProAudioProcessor& proc;
    Kind kind;
    juce::RangedAudioParameter* modeParam = nullptr;
    juce::RangedAudioParameter* auxParam = nullptr;  // CLIPPER: filtr clip (LPF); BOX TONE: włączenie; GOLD: ilość
    bool pressed = false;
    float flash = 0.0f;  // błysk po naciśnięciu
    int stamp = -1;
};

// Mały okrągły przycisk z symbolem (M / Δ / M), świeci, gdy włączony.
class SmallRoundButton : public LogicalComponent, public juce::SettableTooltipClient
{
public:
    SmallRoundButton (MateoClipperProAudioProcessor&, const char* paramId, juce::String glyph, juce::Colour litColour);
    void paintLogical (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { pressed = true; repaint(); }
    void mouseUp (const juce::MouseEvent&) override;

private:
    MateoClipperProAudioProcessor& proc;
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment attachment;
    juce::String glyph;
    juce::Colour litColour;
    bool on = false, pressed = false;
};

// Okrągły czarny przycisk przełączający parametr (OBEJŚCIE).
class ParamRoundButton : public LogicalComponent, public juce::SettableTooltipClient
{
public:
    ParamRoundButton (MateoClipperProAudioProcessor&, const char* paramId);
    void paintLogical (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { pressed = true; repaint(); }
    void mouseUp (const juce::MouseEvent&) override;

private:
    MateoClipperProAudioProcessor& proc;
    juce::RangedAudioParameter& param;
    juce::ParameterAttachment attachment;
    bool on = false, pressed = false;
};

// Okrągły metalowy przycisk RESET (Zegar Clip).
class DomeButton : public LogicalComponent, public juce::SettableTooltipClient
{
public:
    std::function<void()> onClick;
    bool dark = false;  // czarny przycisk (zamiast metalowej kopułki)
    void paintLogical (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { pressed = true; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override;

private:
    bool pressed = false;
};
} // namespace mateo::gui
