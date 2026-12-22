#include "Theme.h"
#include "BinaryData.h"
#include <map>
#include <tuple>

namespace mateo::gui
{
using P = juce::Point<float>;
using R = juce::Rectangle<float>;

Fonts& Fonts::get()
{
    static Fonts f;
    return f;
}

Fonts::Fonts()
{
    auto load = [] (const char* data, int size) { return juce::Typeface::createSystemTypefaceFor (data, (size_t) size); };
    tfRegular      = load (BinaryData::BarlowRegular_ttf, BinaryData::BarlowRegular_ttfSize);
    tfMedium       = load (BinaryData::BarlowMedium_ttf, BinaryData::BarlowMedium_ttfSize);
    tfSemiBold     = load (BinaryData::BarlowSemiBold_ttf, BinaryData::BarlowSemiBold_ttfSize);
    tfCondMedium   = load (BinaryData::BarlowCondensedMedium_ttf, BinaryData::BarlowCondensedMedium_ttfSize);
    tfCondSemiBold = load (BinaryData::BarlowCondensedSemiBold_ttf, BinaryData::BarlowCondensedSemiBold_ttfSize);
    tfCondBold     = load (BinaryData::BarlowCondensedBold_ttf, BinaryData::BarlowCondensedBold_ttfSize);
}

void drawSpaced (juce::Graphics& g, const juce::String& s, juce::Font f, float kerning, R area, juce::Justification j, juce::Colour c)
{
    g.setColour (c);
    g.setFont (f.withExtraKerningFactor (kerning));
    g.drawText (s, area, j, false);
}

// ---------------------------------------------------------------------------------------------
HwImages& HwImages::get()
{
    static HwImages h;
    return h;
}

HwImages::HwImages()
{
    auto load = [] (const void* d, int n) { return juce::ImageCache::getFromMemory (d, n); };
    toggleUp   = load (BinaryData::toggle_up_png, BinaryData::toggle_up_pngSize);
    toggleDown = load (BinaryData::toggle_down_png, BinaryData::toggle_down_pngSize);
    skirt      = load (BinaryData::knob_skirt_png, BinaryData::knob_skirt_pngSize);
    capBlack   = load (BinaryData::knob_cap_black_png, BinaryData::knob_cap_black_pngSize);
    capGold    = load (BinaryData::knob_cap_gold_png, BinaryData::knob_cap_gold_pngSize);
    knobShadow = load (BinaryData::knob_shadow_png, BinaryData::knob_shadow_pngSize);
    domeMetal  = load (BinaryData::dome_metal_png, BinaryData::dome_metal_pngSize);
    domeDark   = load (BinaryData::dome_dark_png, BinaryData::dome_dark_pngSize);
}

namespace
{
// Zmniejszanie z uśrednianiem 2×2 (premultiplied ARGB) aż do co najwyżej 2× rozmiaru docelowego, potem interpolacja wysokiej jakości.
juce::Image downscale (const juce::Image& src, int w, int h)
{
    juce::Image cur = src.convertedToFormat (juce::Image::ARGB);
    while (cur.getWidth() >= w * 2 && cur.getHeight() >= h * 2)
    {
        const int nw = cur.getWidth() / 2, nh = cur.getHeight() / 2;
        juce::Image half (juce::Image::ARGB, nw, nh, false);
        juce::Image::BitmapData s (cur, juce::Image::BitmapData::readOnly);
        juce::Image::BitmapData d (half, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < nh; ++y)
            for (int x = 0; x < nw; ++x)
            {
                int acc[4] = { 0, 0, 0, 0 };
                for (int yy = 0; yy < 2; ++yy)
                    for (int xx = 0; xx < 2; ++xx)
                    {
                        const auto* px = s.getPixelPointer (x * 2 + xx, y * 2 + yy);
                        for (int k = 0; k < 4; ++k) acc[k] += px[k];
                    }
                auto* o = d.getPixelPointer (x, y);
                for (int k = 0; k < 4; ++k) o[k] = (juce::uint8) ((acc[k] + 2) / 4);
            }
        cur = half;
    }
    if (cur.getWidth() == w && cur.getHeight() == h) return cur;
    return cur.rescaled (w, h, juce::Graphics::highResamplingQuality);
}
} // namespace

void drawHwImage (juce::Graphics& g, const juce::Image& src, juce::Rectangle<int> srcArea, R dest)
{
    if (! src.isValid() || dest.isEmpty()) return;
    const float k = g.getInternalContext().getPhysicalPixelScaleFactor();
    const int w = juce::jlimit (1, 4096, juce::roundToInt (dest.getWidth() * k));
    const int h = juce::jlimit (1, 4096, juce::roundToInt (dest.getHeight() * k));
    // pamięć podręczna: (obraz, wycinek, rozmiar) -> przeskalowany obraz; tylko wątek wiadomości
    struct Key
    {
        const void* img; int sx, sy, w, h;
        bool operator< (const Key& o) const { return std::tie (img, sx, sy, w, h) < std::tie (o.img, o.sx, o.sy, o.w, o.h); }
    };
    static std::map<Key, juce::Image> cache;
    const Key key { src.getPixelData().get(), srcArea.getX(), srcArea.getY(), w, h };
    auto it = cache.find (key);
    if (it == cache.end())
    {
        if (cache.size() > 600) cache.clear();
        it = cache.emplace (key, downscale (src.getClippedImage (srcArea), w, h)).first;
    }
    juce::Graphics::ScopedSaveState ss (g);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.setOpacity (1.0f); // drawImage przejmuje krycie bieżącego koloru – obraz zawsze w pełni kryjący
    g.drawImage (it->second, dest, juce::RectanglePlacement::stretchToFit);
}

void drawScrew (juce::Graphics& g, P c, float r, float slotAngle, bool phillips, bool black)
{
    // gniazdo w panelu
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.fillEllipse (R (c.x - r - 1.3f, c.y - r - 0.5f, (r + 1.3f) * 2.0f, (r + 1.8f) * 2.0f));
    const juce::Colour hi = black ? juce::Colour (0xff55585e) : juce::Colour (0xffa4a7ad);
    const juce::Colour lo = black ? juce::Colour (0xff0d0e10) : juce::Colour (0xff2c2f34);
    juce::ColourGradient body (hi, c.x - r * 0.45f, c.y - r * 0.65f, lo, c.x + r * 0.6f, c.y + r, true);
    body.addColour (0.55, hi.interpolatedWith (lo, 0.55f));
    g.setGradientFill (body);
    g.fillEllipse (R (c.x - r, c.y - r, r * 2, r * 2));
    // krawędź łba
    g.setColour (juce::Colours::white.withAlpha (black ? 0.10f : 0.22f));
    g.drawEllipse (R (c.x - r + 0.5f, c.y - r + 0.4f, r * 2 - 1.0f, r * 2 - 1.0f), 0.6f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawEllipse (R (c.x - r, c.y - r, r * 2, r * 2), 0.7f);
    auto slot = [&] (float ang, float len, float wdt) {
        const P d (std::cos (ang) * len, std::sin (ang) * len);
        g.setColour (juce::Colour (0xff060708));
        g.drawLine ({ c - d, c + d }, wdt);
        g.setColour (juce::Colours::white.withAlpha (black ? 0.10f : 0.20f));
        const P o (std::cos (ang + 1.5708f) * wdt * 0.55f, std::sin (ang + 1.5708f) * wdt * 0.55f);
        g.drawLine ({ c - d + o, c + d + o }, wdt * 0.28f);
    };
    if (phillips)
    {
        slot (slotAngle, r * 0.62f, r * 0.24f);
        slot (slotAngle + 1.5708f, r * 0.62f, r * 0.24f);
    }
    else
        slot (slotAngle, r * 0.78f, r * 0.26f);
}

void drawLed (juce::Graphics& g, P c, float r, juce::Colour colour, bool on)
{
    // oprawka wpuszczona w panel
    const float br = r * 1.38f;
    juce::ColourGradient rim (juce::Colours::black, c.x, c.y - br, juce::Colour (0xff3a3c41), c.x, c.y + br, false);
    g.setGradientFill (rim);
    g.fillEllipse (R (c.x - br, c.y - br, br * 2, br * 2));
    if (on)
    {
        // poświata na panelu
        juce::ColourGradient glow (colour.withAlpha (0.42f), c.x, c.y, colour.withAlpha (0.0f), c.x + r * 3.4f, c.y, true);
        glow.addColour (0.35, colour.withAlpha (0.16f));
        g.setGradientFill (glow);
        g.fillEllipse (R (c.x - r * 3.4f, c.y - r * 3.4f, r * 6.8f, r * 6.8f));
        // soczewka: jasny środek, nasycony brzeg
        juce::ColourGradient core (colour.interpolatedWith (juce::Colours::white, 0.55f), c.x - r * 0.1f, c.y - r * 0.15f,
                                   colour.darker (0.15f), c.x + r, c.y + r * 0.9f, true);
        core.addColour (0.45, colour.brighter (0.25f));
        g.setGradientFill (core);
        g.fillEllipse (R (c.x - r, c.y - r, r * 2, r * 2));
    }
    else
    {
        juce::ColourGradient core (colour.withSaturation (0.45f).withBrightness (0.30f), c.x - r * 0.2f, c.y - r * 0.35f,
                                   juce::Colour (0xff09090a), c.x + r * 0.7f, c.y + r * 0.8f, true);
        g.setGradientFill (core);
        g.fillEllipse (R (c.x - r, c.y - r, r * 2, r * 2));
    }
    // odblask oprawki u dołu i punkt światła na soczewce
    juce::Path lip;
    lip.addCentredArc (c.x, c.y, r * 1.12f, r * 1.12f, 0.0f, 1.9f, 4.4f, true);
    g.setColour (juce::Colours::white.withAlpha (on ? 0.35f : 0.16f));
    g.strokePath (lip, juce::PathStrokeType (r * 0.16f));
    g.setColour (juce::Colours::white.withAlpha (on ? 0.55f : 0.12f));
    g.fillEllipse (R (c.x - r * 0.48f, c.y - r * 0.58f, r * 0.42f, r * 0.30f));
}

void drawLever (juce::Graphics& g, P c, float nutR, bool up, float)
{
    auto& hw = HwImages::get();
    const auto& img = up ? hw.toggleUp : hw.toggleDown;
    const float hw2 = nutR * 1.25f, hh2 = nutR * 1.25f * (float) img.getHeight() / (float) juce::jmax (1, img.getWidth());
    drawHwImage (g, img, img.getBounds(), R (c.x - hw2, c.y - hh2, hw2 * 2.0f, hh2 * 2.0f));
}

void drawInsetBox (juce::Graphics& g, R r, float radius)
{
    g.setColour (juce::Colour (0xff2a2d33).withAlpha (0.55f));
    g.fillRoundedRectangle (r.translated (0.0f, 0.8f), radius);
    g.setColour (col::inset);
    g.fillRoundedRectangle (r, radius);
    juce::ColourGradient shade (juce::Colours::black.withAlpha (0.55f), r.getX(), r.getY(), juce::Colours::transparentBlack, r.getX(), r.getY() + 5.0f, false);
    g.setGradientFill (shade);
    g.fillRoundedRectangle (r, radius);
}

void drawValueText (juce::Graphics& g, R r, const juce::String& s, juce::Colour c, float h)
{
    g.setColour (c);
    g.setFont (Fonts::get().semibold (h));
    g.drawText (s, r, juce::Justification::centred, false);
}

float knobOuterRadius (KnobStyle s)
{
    switch (s)
    {
        case KnobStyle::Medium:   return 21.0f;
        case KnobStyle::Small:    return 17.5f;
        case KnobStyle::Selector: return 17.0f;
        case KnobStyle::Large:    return 25.5f;
        case KnobStyle::HeroGold:
        case KnobStyle::HeroBlue: return 28.5f;
        case KnobStyle::FaderCap: return 10.0f;
        case KnobStyle::ScreenGold:
        case KnobStyle::ScreenBlue: return 12.5f;
        case KnobStyle::Fader:      return 10.0f;
    }
    return 21.0f;
}

float knobRingRadius (KnobStyle s)
{
    switch (s)
    {
        case KnobStyle::Medium:   return 27.0f;
        case KnobStyle::Small:    return 22.5f;
        case KnobStyle::Selector: return 22.0f;
        case KnobStyle::Large:    return 32.0f;
        case KnobStyle::HeroGold:
        case KnobStyle::HeroBlue: return 36.0f;
        case KnobStyle::FaderCap: return 10.0f;
        case KnobStyle::ScreenGold:
        case KnobStyle::ScreenBlue: return 18.5f;
        case KnobStyle::Fader:      return 10.0f;
    }
    return 27.0f;
}

void drawRingScale (juce::Graphics& g, P c, float ringR, float startDeg, float endDeg, int ticks, float tickLen, juce::Colour colour,
                    float lineW, bool glow)
{
    const float a0 = juce::degreesToRadians (startDeg), a1 = juce::degreesToRadians (endDeg);
    juce::Path ring;
    ring.addCentredArc (c.x, c.y, ringR, ringR, 0.0f, a0, a1, true);
    juce::Path tk;
    for (int i = 0; i < ticks; ++i)
    {
        const float a = ticks > 1 ? a0 + (a1 - a0) * (float) i / (float) (ticks - 1) : a0;
        tk.startNewSubPath (c.getPointOnCircumference (ringR, a));
        tk.lineTo (c.getPointOnCircumference (ringR + tickLen, a));
    }
    if (glow)
    {
        for (auto [wdt, al] : { std::pair { 9.0f, 0.06f }, std::pair { 6.0f, 0.10f }, std::pair { 3.6f, 0.18f } })
        {
            g.setColour (colour.withAlpha (al));
            g.strokePath (ring, juce::PathStrokeType (wdt, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.strokePath (ring, juce::PathStrokeType (lineW + 0.6f), juce::AffineTransform::translation (0.0f, 0.7f));
    g.strokePath (tk, juce::PathStrokeType (lineW + 0.4f), juce::AffineTransform::translation (0.0f, 0.7f));
    g.setColour (colour);
    g.strokePath (ring, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
    g.strokePath (tk, juce::PathStrokeType (lineW, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
}

void drawFaderCap (juce::Graphics& g, R r, const juce::String& text, bool hover)
{
    // cień
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (r.translated (0.0f, 1.4f).expanded (0.6f), 3.5f);
    // półprzezroczysty szary korpus z połyskiem
    juce::ColourGradient body (juce::Colour (0xe0707379), r.getX(), r.getY(), juce::Colour (0xe0303236), r.getX(), r.getBottom(), false);
    body.addColour (0.48, juce::Colour (0xe0505358));
    body.addColour (0.52, juce::Colour (0xe0414448));
    g.setGradientFill (body);
    g.fillRoundedRectangle (r, 3.5f);
    g.setColour (juce::Colours::white.withAlpha (hover ? 0.42f : 0.30f));
    g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 0.7f);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawRoundedRectangle (r, 3.5f, 0.6f);
    g.setColour (juce::Colour (0xfff2efe8));
    g.setFont (Fonts::get().medium (r.getHeight() * 0.74f));
    g.drawText (text, r, juce::Justification::centred, false);
}

void drawButtonBody (juce::Graphics& g, R r, float radius, bool pressed, bool hover, juce::Colour rim)
{
    juce::Path p;
    p.addRoundedRectangle (r, radius);
    juce::DropShadow (juce::Colours::black.withAlpha (pressed ? 0.45f : 0.8f), pressed ? 3 : 6, { 0, pressed ? 1 : 2 }).drawForPath (g, p);
    juce::ColourGradient body (juce::Colour (pressed ? 0xff1a1b1e : (hover ? 0xff2e3034 : 0xff2a2b2f)), r.getX(), r.getY(),
                               juce::Colour (pressed ? 0xff202125 : 0xff19191c), r.getX(), r.getBottom(), false);
    g.setGradientFill (body);
    g.fillPath (p);
    // połysk górnej krawędzi i ciemny dół
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (pressed ? 0.02f : 0.07f), r.getX(), r.getY(),
                                juce::Colours::transparentWhite, r.getX(), r.getY() + juce::jmin (10.0f, r.getHeight() * 0.5f), false);
    g.setGradientFill (sheen);
    g.fillPath (p);
    g.setColour (juce::Colours::white.withAlpha (pressed ? 0.04f : 0.13f));
    g.drawLine (r.getX() + radius, r.getY() + 0.9f, r.getRight() - radius, r.getY() + 0.9f, 0.8f);
    g.setColour (rim.isTransparent() ? juce::Colour (0xff050506) : rim);
    g.strokePath (p, juce::PathStrokeType (rim.isTransparent() ? 1.0f : 1.1f));
}

void drawKnob (juce::Graphics& g, P c, KnobStyle style, float angle, float arcStart, float arcEnd, bool hover)
{
    auto& hw = HwImages::get();
    const float S = knobOuterRadius (style);
    const float ext = S * HwImages::knobExtent;
    const R box (c.x - ext, c.y - ext, ext * 2.0f, ext * 2.0f);
    const int fs = hw.capBlack.getWidth();

    const bool onScreen = style == KnobStyle::ScreenGold || style == KnobStyle::ScreenBlue;
    if (onScreen)
    {
        // tor pierścienia na ekranie (ciemny łuk pod świecącą wartością)
        const float rr = knobRingRadius (style);
        juce::Path track;
        track.addCentredArc (c.x, c.y, rr, rr, 0.0f, juce::degreesToRadians (-135.0f), juce::degreesToRadians (135.0f), true);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.strokePath (track, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour ((style == KnobStyle::ScreenGold ? col::gold : col::blue).withAlpha (0.22f));
        g.strokePath (track, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    // świecący łuk wartości na pierścieniu (GOLD złoty, ALCHEMIA niebieski)
    if ((style == KnobStyle::HeroGold || style == KnobStyle::HeroBlue || onScreen) && arcEnd > arcStart + 0.002f)
    {
        const bool goldish = style == KnobStyle::HeroGold || style == KnobStyle::ScreenGold;
        const juce::Colour lc = goldish ? juce::Colour (0xfff3bf62) : juce::Colour (0xff6fc3f2);
        const float rr = knobRingRadius (style);
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, rr, rr, 0.0f, arcStart, arcEnd, true);
        for (auto [wdt, al] : { std::pair { 11.0f, 0.07f }, std::pair { 7.5f, 0.13f }, std::pair { 5.0f, 0.30f } })
        {
            g.setColour (lc.withAlpha (al));
            g.strokePath (arc, juce::PathStrokeType (wdt, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        g.setColour (lc);
        g.strokePath (arc, juce::PathStrokeType (2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colours::white.withAlpha (0.45f));
        g.strokePath (arc, juce::PathStrokeType (0.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    drawHwImage (g, hw.knobShadow, hw.knobShadow.getBounds(), box);
    const float period = juce::MathConstants<float>::twoPi / (float) HwImages::lobes;
    float ph = std::fmod (angle, period);
    if (ph < 0.0f) ph += period;
    const int frame = juce::roundToInt (ph / period * (float) HwImages::skirtFrames) % HwImages::skirtFrames;
    drawHwImage (g, hw.skirt, { 0, frame * fs, fs, fs }, box);
    const auto& cap = style == KnobStyle::HeroGold ? hw.capGold : hw.capBlack;
    drawHwImage (g, cap, cap.getBounds(), box);
    if (hover)
    {
        const float cr = S * HwImages::capRatio;
        g.setColour (juce::Colours::white.withAlpha (0.04f));
        g.fillEllipse (R (c.x - cr, c.y - cr, cr * 2, cr * 2));
    }

    // wskaźnik: jasna belka na kołnierzu
    const float r0 = S * (HwImages::capRatio + 0.07f), r1 = S * 0.93f, wdt = juce::jmax (1.6f, S * 0.085f);
    const juce::Colour pc = (style == KnobStyle::HeroBlue || style == KnobStyle::ScreenBlue) ? juce::Colour (0xffcfeeff)
                          : (style == KnobStyle::HeroGold ? juce::Colour (0xfff6dfae) : juce::Colour (0xfff3efe6));
    juce::Path ptr;
    ptr.startNewSubPath (c.getPointOnCircumference (r0, angle));
    ptr.lineTo (c.getPointOnCircumference (r1, angle));
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.strokePath (ptr, juce::PathStrokeType (wdt + 1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded),
                  juce::AffineTransform::translation (0.3f, 0.6f));
    if (style == KnobStyle::HeroBlue || style == KnobStyle::ScreenBlue)
    {
        g.setColour (col::blue.withAlpha (0.35f));
        g.strokePath (ptr, juce::PathStrokeType (wdt + 2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour (pc);
    g.strokePath (ptr, juce::PathStrokeType (wdt, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void drawKnobScale (juce::Graphics& g, P c, float tickR, float tickLen, const std::vector<ScaleMark>& marks, float labelR, float fontH)
{
    auto font = Fonts::get().cond (fontH);
    for (const auto& m : marks)
    {
        const float len = m.major ? tickLen : tickLen * 0.6f;
        const P p1 = c.getPointOnCircumference (tickR, m.angle), p2 = c.getPointOnCircumference (tickR + len, m.angle);
        g.setColour (col::label.withAlpha (m.major ? 0.85f : 0.55f));
        g.drawLine ({ p1, p2 }, 1.2f);
        if (m.text.isNotEmpty())
        {
            const P t = c.getPointOnCircumference (labelR, m.angle);
            g.setColour (col::label);
            g.setFont (font);
            const float w = juce::GlyphArrangement::getStringWidth (font, m.text) + 4.0f;
            g.drawText (m.text, R (t.x - w * 0.5f, t.y - fontH * 0.55f, w, fontH * 1.1f), juce::Justification::centred, false);
        }
    }
}

juce::Image makeBrushedTexture (int w, int h, juce::Colour top, juce::Colour bottom, int seed, bool vertical)
{
    juce::Image img (juce::Image::RGB, juce::jmax (1, w), juce::jmax (1, h), false);
    juce::Random rng (seed);
    const int n = vertical ? w : h;
    std::vector<float> streak ((size_t) n);
    float s1 = 0.0f, s2 = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        s1 = s1 * 0.55f + (rng.nextFloat() - 0.5f) * 0.9f;   // drobne rysy
        s2 = s2 * 0.97f + (rng.nextFloat() - 0.5f) * 0.12f;  // szersze pasma
        streak[(size_t) i] = s1 * 3.2f + s2 * 5.0f;
    }
    juce::Image::BitmapData bd (img, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < h; ++y)
    {
        const float t = (float) y / (float) juce::jmax (1, h - 1);
        const auto base = top.interpolatedWith (bottom, t);
        for (int x = 0; x < w; ++x)
        {
            const float v = streak[(size_t) (vertical ? x : y)] + (rng.nextFloat() - 0.5f) * 2.2f;
            auto ch = [v] (juce::uint8 c) { return (juce::uint8) juce::jlimit (0, 255, (int) std::lround ((float) c + v)); };
            bd.setPixelColour (x, y, juce::Colour (ch (base.getRed()), ch (base.getGreen()), ch (base.getBlue())));
        }
    }
    return img;
}
} // namespace mateo::gui
