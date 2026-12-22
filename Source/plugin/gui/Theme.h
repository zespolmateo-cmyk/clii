// Mateo Clipper Pro – motyw panelu 3U: paleta HEX, czcionki, wspólne elementy rysowane wektorowo.
// Wszystkie wymiary w jednostkach logicznych makiety (panel 1360 × 640), skalowane przez edytor.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace mateo::gui
{
namespace col
{
// Paleta z projektu
const juce::Colour panelTop    { 0xff1d1f23 };  // panel główny #16171A – #1D1F23
const juce::Colour panelBottom { 0xff16171a };
const juce::Colour inset       { 0xff0b0c0e };  // panele wpuszczane / ekrany
const juce::Colour hairline    { 0xff2a2d33 };  // linie podziału
const juce::Colour gold        { 0xffe5a94c };  // akcent złoty (Warm Amber)
const juce::Colour goldDeep    { 0xffd49b38 };
const juce::Colour blue        { 0xff5ba4cf };  // akcent niebieski (Cool Cyan)
const juce::Colour red         { 0xffd94436 };  // strefa przesteru
const juce::Colour vuFace      { 0xfff2e5c6 };  // tarcza VU
const juce::Colour vuVignette  { 0xffc8b388 };
const juce::Colour text        { 0xffeae8e3 };  // tekst główny
const juce::Colour textDim     { 0xff8a8e96 };  // tekst poboczny
// pochodne
const juce::Colour label       { 0xffc9c6bf };
const juce::Colour amberDigit  { 0xfff7b545 };
const juce::Colour outer       { 0xff060607 };
} // namespace col

// Czcionki osadzone (OFL): Barlow, Barlow Condensed, Cinzel.
class Fonts
{
public:
    static Fonts& get();
    juce::Font regular (float h) const    { return make (tfRegular, h); }
    juce::Font medium (float h) const     { return make (tfMedium, h); }
    juce::Font semibold (float h) const   { return make (tfSemiBold, h); }
    juce::Font cond (float h) const       { return make (tfCondMedium, h); }
    juce::Font condSemi (float h) const   { return make (tfCondSemiBold, h); }
    juce::Font condBold (float h) const   { return make (tfCondBold, h); }
    juce::Typeface::Ptr defaultTypeface() const { return tfRegular; }

private:
    Fonts();
    static juce::Font make (juce::Typeface::Ptr t, float h) { return juce::Font (juce::FontOptions (t).withHeight (h)); }
    juce::Typeface::Ptr tfRegular, tfMedium, tfSemiBold, tfCondMedium, tfCondSemiBold, tfCondBold;
};

// Tekst z rozstrzeleniem liter (kerning w jednostkach wysokości czcionki).
void drawSpaced (juce::Graphics&, const juce::String&, juce::Font, float kerning, juce::Rectangle<float> area,
                 juce::Justification, juce::Colour);

// Elementy sprzętowe
void drawScrew (juce::Graphics&, juce::Point<float> c, float r, float slotAngle, bool phillips = false, bool black = false);
void drawLed (juce::Graphics&, juce::Point<float> c, float r, juce::Colour colour, bool on);
void drawLever (juce::Graphics&, juce::Point<float> c, float nutR, bool up, float leverLen);
void drawInsetBox (juce::Graphics&, juce::Rectangle<float> r, float radius);
void drawValueText (juce::Graphics&, juce::Rectangle<float> r, const juce::String&, juce::Colour, float height);

// Gałki (rysowane względem środka i promienia)
enum class KnobStyle { Medium, Small, Large, Selector, HeroGold, HeroBlue, FaderCap, ScreenGold, ScreenBlue, Fader };
void drawKnob (juce::Graphics&, juce::Point<float> c, KnobStyle, float angle, float arcStart, float arcEnd, bool hover);
float knobOuterRadius (KnobStyle);   // promień kołnierza (karbowanej części)
float knobRingRadius (KnobStyle);    // promień pierścienia podziałki

// Podziałka pierścieniowa jak na zdjęciach: cienki łuk + kreski na zewnątrz.
void drawRingScale (juce::Graphics&, juce::Point<float> c, float ringR, float startDeg, float endDeg, int ticks, float tickLen,
                    juce::Colour colour, float lineW = 1.25f, bool glow = false);

// Nasadka suwaka na mierniku (półprzezroczysta, z wartością).
void drawFaderCap (juce::Graphics&, juce::Rectangle<float> r, const juce::String& text, bool hover);

// Korpus przycisku (zaokrąglony prostokąt, miękki cień, połysk krawędzi).
void drawButtonBody (juce::Graphics&, juce::Rectangle<float> r, float radius, bool pressed, bool hover, juce::Colour rim = {});

// Fotorealistyczne elementy wyrenderowane offline (tools/render_assets) i osadzone jako PNG.
// Obrazy są przeskalowywane pod faktyczną liczbę pikseli (pamięć podręczna), więc pozostają ostre przy każdym rozmiarze okna.
void drawHwImage (juce::Graphics&, const juce::Image& src, juce::Rectangle<int> srcArea, juce::Rectangle<float> dest);
struct HwImages
{
    static HwImages& get();
    juce::Image toggleUp, toggleDown, skirt, capBlack, capGold, knobShadow, domeMetal, domeDark;
    static constexpr int skirtFrames = 32;
    static constexpr int lobes = 8;
    static constexpr float capRatio = 0.60f;     // nasadka / kołnierz
    static constexpr float knobExtent = 1.0573f; // połowa boku obrazu gałki w promieniach kołnierza (203 / 2 / 96)
private:
    HwImages();
};

// Podziałka wokół gałki: kreski i liczby.
struct ScaleMark { float angle; juce::String text; bool major; };
void drawKnobScale (juce::Graphics&, juce::Point<float> c, float tickR, float tickLen, const std::vector<ScaleMark>&,
                    float labelR, float fontH);

// Tekstura szczotkowanego aluminium (pionowe rysy) – generowana raz dla danego rozmiaru.
juce::Image makeBrushedTexture (int w, int h, juce::Colour top, juce::Colour bottom, int seed, bool vertical);
} // namespace mateo::gui
