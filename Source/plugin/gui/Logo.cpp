#include "Logo.h"

namespace mateo::gui
{
namespace
{
// Parametry dopasowane do wzoru logo (jednostki dowolne, potem skalowane).
constexpr float kT = 125.0f;             // grubość kreski
constexpr float kTop = 50.0f, kBot = 625.0f, kLeft = 35.0f;
constexpr float kCx = 772.0f, kCy = 337.0f, kR = 283.0f;
constexpr float kGapLeft = 60.0f;        // przerwa: koniec przekątnej M – belka
constexpr float kGapEnd = 45.0f;         // przerwa: koniec pętli – belka
const float kS2 = std::sqrt (2.0f);

struct Geo
{
    float r, rc, kc, up, lo, cutL, dO, dI, xCut, cEnd, thO, thI;
};

Geo geo()
{
    Geo g {};
    g.r = kR - kT;
    g.rc = kR - kT * 0.5f;
    g.kc = kCx + kCy - g.rc * kS2;        // oś belki: x + y = kc
    g.up = g.kc - kT * 0.5f * kS2;        // krawędź górno-lewa (przechodzi w zewnętrzny okrąg)
    g.lo = g.kc + kT * 0.5f * kS2;        // krawędź dolno-prawa (styczna do wewnętrznego okręgu)
    g.cutL = g.up - kGapLeft * kS2;       // cięcie przekątnej M, równoległe do belki
    g.dO = (kLeft + kT * 1.7f) - kTop;    // zewnętrzna przekątna M: x − y = dO
    g.dI = g.dO - kT * kS2;
    g.xCut = g.lo - kBot;                 // pionowe cięcie początku belki, dół równo z dołem M
    g.cEnd = g.lo + kGapEnd * kS2;        // cięcie końca pętli: x + y = cEnd
    auto inter = [&] (float rho) {
        const float k = (g.cEnd - kCx - kCy) / rho / kS2;
        const float a = std::asin (juce::jlimit (-1.0f, 1.0f, k));
        return juce::MathConstants<float>::pi - a - juce::MathConstants<float>::pi * 0.25f + juce::MathConstants<float>::twoPi;
    };
    g.thO = inter (kR);
    g.thI = inter (g.r);
    return g;
}

juce::Point<float> onCircle (float rho, float th) { return { kCx + rho * std::cos (th), kCy + rho * std::sin (th) }; }
} // namespace

juce::Rectangle<float> MoLogo::bounds()
{
    return juce::Rectangle<float>::leftTopRightBottom (kLeft, kTop, kCx + kR, kBot);
}

juce::Path MoLogo::leftPiece()
{
    const auto g = geo();
    juce::Path p;
    p.startNewSubPath (kLeft, kBot);
    p.lineTo (kLeft, kTop);
    p.lineTo (g.dO + kTop, kTop);
    p.lineTo ((g.dO + g.cutL) * 0.5f, (g.cutL - g.dO) * 0.5f);
    p.lineTo ((g.dI + g.cutL) * 0.5f, (g.cutL - g.dI) * 0.5f);
    p.lineTo (kLeft + kT, kLeft + kT - g.dI);
    p.lineTo (kLeft + kT, kBot);
    p.closeSubPath();
    return p;
}

juce::Path MoLogo::rightPiece()
{
    const auto g = geo();
    const float th0 = juce::MathConstants<float>::pi * 1.25f; // 225° (oś ekranu: y w dół)
    juce::Path p;
    p.startNewSubPath (g.xCut, g.up - g.xCut);
    const int steps = 160;
    for (int i = 0; i <= steps; ++i)
        p.lineTo (onCircle (kR, th0 + (g.thO - th0) * (float) i / (float) steps));
    for (int i = 0; i <= steps; ++i)
        p.lineTo (onCircle (g.r, g.thI + (th0 - g.thI) * (float) i / (float) steps));
    p.lineTo (g.xCut, g.lo - g.xCut);
    p.closeSubPath();
    return p;
}

void MoLogo::draw (juce::Graphics& g, juce::Rectangle<float> area, bool withGlow)
{
    const auto b = bounds();
    const float s = juce::jmin (area.getWidth() / b.getWidth(), area.getHeight() / b.getHeight());
    const auto t = juce::AffineTransform::translation (-b.getX(), -b.getY())
                       .scaled (s)
                       .translated (area.getCentreX() - b.getWidth() * s * 0.5f, area.getCentreY() - b.getHeight() * s * 0.5f);
    juce::Path shape;
    shape.addPath (leftPiece(), t);
    shape.addPath (rightPiece(), t);
    const auto sb = shape.getBounds();

    if (withGlow)
    {
        // ciepła bursztynowa poświata za konturem
        juce::DropShadow glow (juce::Colour (0xffe5a94c).withAlpha (0.32f), juce::roundToInt (sb.getHeight() * 0.28f), {});
        glow.drawForPath (g, shape);
    }
    // cień kontaktowy
    juce::DropShadow (juce::Colours::black.withAlpha (0.7f), juce::jmax (1, juce::roundToInt (sb.getHeight() * 0.06f)),
                      { 0, juce::jmax (1, juce::roundToInt (sb.getHeight() * 0.03f)) }).drawForPath (g, shape);

    // szczotkowany metal: ciepłe srebro / szampańskie złoto
    juce::ColourGradient metal (juce::Colour (0xfff5e9d3), sb.getX(), sb.getY(), juce::Colour (0xff7d766d), sb.getX() + sb.getWidth() * 0.35f, sb.getBottom(), false);
    metal.addColour (0.55, juce::Colour (0xffc9bfb0));
    g.setGradientFill (metal);
    g.fillPath (shape);

    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (shape);
        // rysy szczotkowania (poziome)
        juce::Random rng (7);
        for (float y = sb.getY(); y < sb.getBottom(); y += juce::jmax (0.6f, sb.getHeight() / 140.0f))
        {
            g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.035f + rng.nextFloat() * 0.03f));
            g.fillRect (sb.getX(), y, sb.getWidth(), juce::jmax (0.4f, sb.getHeight() / 260.0f));
        }
        // fazowanie: obrys przesunięty w dół-prawo tworzy pas przy krawędziach górnych/lewych (refleks),
        // przesunięty w górę-lewo – pas przy krawędziach dolnych/prawych (cień)
        const float bev = juce::jmax (0.6f, sb.getHeight() * 0.035f);
        g.setColour (juce::Colour (0xff3f3a33).withAlpha (0.85f));
        g.strokePath (shape, juce::PathStrokeType (bev * 2.0f), juce::AffineTransform::translation (-bev * 0.8f, -bev * 0.8f));
        g.setColour (juce::Colour (0xfffff8ea).withAlpha (0.9f));
        g.strokePath (shape, juce::PathStrokeType (bev * 1.4f), juce::AffineTransform::translation (bev * 0.7f, bev * 0.7f));
    }
    g.setColour (juce::Colour (0xff2b2722).withAlpha (0.8f));
    g.strokePath (shape, juce::PathStrokeType (juce::jmax (0.5f, sb.getHeight() * 0.008f)));
}
} // namespace mateo::gui
