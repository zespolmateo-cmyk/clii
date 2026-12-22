#include "Displays.h"
#include "../../dsp/Curves.h"

namespace mateo::gui
{
using P = juce::Point<float>;
using R = juce::Rectangle<float>;

namespace
{
juce::String dbText (double v, int dec, bool plus = false)
{
    if (v <= -99.0) return juce::String::fromUTF8 ("−∞");
    juce::String s (std::abs (v), dec);
    const bool nz = std::abs (s.getDoubleValue()) > 0.0;
    if (v < 0.0 && nz) return juce::String::fromUTF8 ("−") + s;
    return (plus && v > 0.0 && nz ? "+" : "") + s;
}

void drawGlowText (juce::Graphics& g, const juce::String& s, juce::Font f, float x, float baseline, juce::Colour c)
{
    juce::GlyphArrangement ga;
    ga.addLineOfText (f, s, x, baseline);
    juce::Path p;
    ga.createPath (p);
    juce::DropShadow (c.withAlpha (0.55f), 7, {}).drawForPath (g, p);
    g.setColour (c);
    g.fillPath (p);
}
} // namespace

// =============================================================================================
juce::Path VuMeter::facePath() const { return facePathFor (local().getWidth(), local().getHeight()); }

juce::Path VuMeter::facePathFor (float w, float h)
{
    const float rf = 103.4f, cx = w * 0.5f, cy = rf, cr = 6.0f;
    const float half = juce::jmin (w * 0.5f, rf - 0.01f);
    const float a = std::asin (half / rf);
    const float yS = cy - std::sqrt (rf * rf - half * half);
    juce::Path p;
    p.startNewSubPath (cx - half, h - cr);
    p.lineTo (cx - half, yS);
    p.addCentredArc (cx, cy, rf, rf, 0.0f, -a, a, false);
    p.lineTo (cx + half, h - cr);
    p.quadraticTo (cx + half, h, cx + half - cr, h);
    p.lineTo (cx - half + cr, h);
    p.quadraticTo (cx - half, h, cx - half, h - cr);
    p.closeSubPath();
    return p;
}

void VuMeter::renderFace (juce::Graphics& g)
{
    const auto r = local();
    const auto face = facePath();
    const float w = r.getWidth(), h = r.getHeight();
    const juce::Colour ink (0xff1f1b17), redInk (0xffc23a2e);

    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (face);
        // kremowa tarcza z ciepłą winietą i podświetleniem od dołu
        // podświetlenie od tyłu: ciepła lampa pod tarczą (jasny środek, ciepła winieta)
        juce::ColourGradient bg (juce::Colour (0xfffff8e2), w * 0.5f, h * 0.80f, col::vuVignette, w * 0.5f, -h * 0.35f, true);
        bg.addColour (0.45, juce::Colour (0xfff9ecc9));
        bg.addColour (0.80, col::vuFace);
        g.setGradientFill (bg);
        g.fillRect (r);
        juce::ColourGradient lamp (juce::Colour (0xffffd98a).withAlpha (0.30f), w * 0.5f, h * 1.02f, juce::Colour (0x00ffd98a), w * 0.5f, h * 0.18f, true);
        g.setGradientFill (lamp);
        g.fillRect (r);
        juce::ColourGradient side (col::vuVignette.withAlpha (0.55f), 0.0f, 0.0f, juce::Colours::transparentWhite, w * 0.22f, 0.0f, false);
        g.setGradientFill (side);
        g.fillRect (r);
        juce::ColourGradient side2 (col::vuVignette.withAlpha (0.55f), w, 0.0f, juce::Colours::transparentWhite, w * 0.78f, 0.0f, false);
        g.setGradientFill (side2);
        g.fillRect (r);

        // skala
        const auto pv = pivot();
        const float rs = 97.8f;
        juce::Path arc;
        arc.addCentredArc (pv.x, pv.y, rs, rs, 0.0f, angleFor (0.0f), angleFor (1.0f), true);
        g.setColour (ink);
        g.strokePath (arc, juce::PathStrokeType (1.25f));
        struct Mark { float pos; juce::String text; bool major; bool red; };
        std::vector<Mark> marks;
        float redFrom = 0.0f;
        if (type == Type::Reduction)
        {
            for (int v = 0; v <= 12; ++v)
                marks.push_back ({ (float) v / 12.0f, v % 2 == 0 ? juce::String (v) : juce::String(), v % 2 == 0, v >= 8 });
            redFrom = 8.0f / 12.0f;
        }
        else
        {
            const std::pair<float, const char*> main[] = { { -20.f, "20" }, { -10.f, "10" }, { -7.f, "7" }, { -5.f, "5" }, { -3.f, "3" },
                                                            { -2.f, "2" }, { -1.f, "1" }, { 0.f, "0" }, { 1.f, "1" }, { 2.f, "2" }, { 3.f, "3" } };
            for (auto& m : main) marks.push_back ({ vuToPos (m.first), m.second, true, m.first > 0.0f });
            for (float v : { -15.0f, -6.0f, -4.0f, -0.5f, 0.5f, 1.5f, 2.5f }) marks.push_back ({ vuToPos (v), {}, false, v > 0.0f });
            redFrom = vuToPos (0.0f);
        }
        // czerwone pole
        juce::Path band;
        band.addCentredArc (pv.x, pv.y, rs - 2.6f, rs - 2.6f, 0.0f, angleFor (redFrom), angleFor (1.0f), true);
        g.setColour (redInk);
        g.strokePath (band, juce::PathStrokeType (4.6f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));

        for (auto& m : marks)
        {
            const float a = angleFor (m.pos);
            const float len = m.major ? 7.5f : 4.5f;
            g.setColour (m.red ? redInk : ink);
            g.drawLine ({ pv.getPointOnCircumference (rs - 0.5f, a), pv.getPointOnCircumference (rs + len, a) }, m.major ? 1.35f : 1.0f);
            if (m.text.isNotEmpty())
            {
                const auto tp = pv.getPointOnCircumference (rs + 17.0f, a);
                juce::Graphics::ScopedSaveState s2 (g);
                g.addTransform (juce::AffineTransform::rotation (a, tp.x, tp.y));
                g.setFont (Fonts::get().regular (13.0f));
                g.drawText (m.text, R (tp.x - 12.0f, tp.y - 7.0f, 24.0f, 14.0f), juce::Justification::centred, false);
            }
        }
        if (type == Type::Output)
        {
            g.setFont (Fonts::get().medium (13.0f));
            const auto mp = pv.getPointOnCircumference (rs + 14.0f, angleFor (-0.035f));
            g.setColour (ink);
            g.drawText (juce::String::fromUTF8 ("−"), R (mp.x - 10, mp.y + 2, 12, 12), juce::Justification::centred, false);
            const auto pp = pv.getPointOnCircumference (rs + 14.0f, angleFor (1.035f));
            g.setColour (redInk);
            g.drawText ("+", R (pp.x - 2, pp.y + 2, 12, 12), juce::Justification::centred, false);
        }

        // napisy
        const juce::String title = type == Type::Reduction ? juce::String::fromUTF8 ("REDUKCJA SZCZYTÓW") : juce::String::fromUTF8 ("POZIOM WYJŚCIOWY");
        drawSpaced (g, title, Fonts::get().regular (13.6f), 0.0f, R (0.0f, 63.0f, w, 16.0f), juce::Justification::centred, ink);
        drawSpaced (g, type == Type::Reduction ? "dB" : "VU", Fonts::get().regular (12.0f), 0.0f, R (0.0f, 80.0f, w, 14.0f),
                    juce::Justification::centred, ink);

        // cień wewnętrzny (głębia za szybą)
        for (int i = 0; i < 6; ++i)
        {
            g.setColour (juce::Colours::black.withAlpha (0.13f - 0.02f * (float) i));
            g.strokePath (face, juce::PathStrokeType (2.0f + 2.6f * (float) i));
        }
        juce::ColourGradient topShade (juce::Colours::black.withAlpha (0.28f), 0.0f, 0.0f, juce::Colours::transparentBlack, 0.0f, h * 0.35f, false);
        g.setGradientFill (topShade);
        g.fillRect (r);
    }
    g.setColour (juce::Colour (0xff050506));
    g.strokePath (face, juce::PathStrokeType (2.2f));
}

void VuMeter::paintLogical (juce::Graphics& g)
{
    const int pw = juce::jmax (1, getWidth()), ph = juce::jmax (1, getHeight());
    if (! cache.isValid() || cache.getWidth() != pw || cache.getHeight() != ph)
    {
        cache = juce::Image (juce::Image::ARGB, pw, ph, true);
        juce::Graphics cg (cache);
        cg.addTransform (juce::AffineTransform::scale (sx(), sy()));
        renderFace (cg);
    }
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.addTransform (juce::AffineTransform::scale (1.0f / sx(), 1.0f / sy()));
        g.drawImageAt (cache, 0, 0);
    }
    const auto face = facePath();
    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (face);
    const auto pv = pivot();
    const float a = angleFor (needle);
    const auto tip = pv.getPointOnCircumference (97.8f + 9.0f, a);
    g.setColour (juce::Colours::black.withAlpha (0.22f));
    g.drawLine ({ pv.translated (2.0f, 1.2f), tip.translated (2.0f, 1.2f) }, 1.6f);
    g.setColour (juce::Colour (0xff16130f));
    g.drawLine ({ pv, tip }, 1.35f);
    {
        // grot wskazówki
        const auto base = pv.getPointOnCircumference (97.8f - 6.0f, a);
        const P n (std::cos (a) * 2.6f, std::sin (a) * 2.6f);
        juce::Path head;
        head.startNewSubPath (pv.getPointOnCircumference (97.8f + 2.0f, a));
        head.lineTo (base + n);
        head.lineTo (base - n);
        head.closeSubPath();
        g.fillPath (head);
    }
    {
        // brązowa osłona osi wskazówki u dołu tarczy
        const float cr = 15.0f, cx = local().getCentreX(), by = local().getBottom();
        juce::ColourGradient cg (juce::Colour (0xff7a5534), cx - 4.0f, by - cr, juce::Colour (0xff2a1a0e), cx + 6.0f, by + 4.0f, true);
        g.setGradientFill (cg);
        g.fillEllipse (R (cx - cr, by - cr * 0.62f, cr * 2.0f, cr * 2.0f));
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.drawEllipse (R (cx - cr, by - cr * 0.62f, cr * 2.0f, cr * 2.0f), 0.8f);
    }
    // odblask szyby
    juce::Path glass;
    const auto r = local();
    glass.startNewSubPath (0.0f, 0.0f);
    glass.lineTo (r.getWidth() * 0.62f, 0.0f);
    glass.lineTo (r.getWidth() * 0.25f, r.getHeight());
    glass.lineTo (0.0f, r.getHeight());
    glass.closeSubPath();
    juce::ColourGradient gl (juce::Colours::white.withAlpha (0.13f), 0.0f, 0.0f, juce::Colours::white.withAlpha (0.0f), r.getWidth() * 0.45f, r.getHeight() * 0.6f, false);
    g.setGradientFill (gl);
    g.fillPath (glass);
}

void ZeroScrew::paintLogical (juce::Graphics& g)
{
    drawAt (g, local().getCentre(), juce::jmin (local().getWidth(), local().getHeight()) * 0.5f - 0.5f);
}

void ZeroScrew::drawAt (juce::Graphics& g, P c, float r)
{
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.fillEllipse (R (c.x - r - 0.8f, c.y - r + 0.2f, (r + 0.8f) * 2, (r + 1.2f) * 2));
    juce::ColourGradient body (juce::Colour (0xff45484e), c.x - r * 0.3f, c.y - r * 0.7f, juce::Colour (0xff101113), c.x + r * 0.4f, c.y + r, true);
    g.setGradientFill (body);
    g.fillEllipse (R (c.x - r, c.y - r, r * 2, r * 2));
    g.setColour (juce::Colours::black);
    g.drawEllipse (R (c.x - r, c.y - r, r * 2, r * 2), 0.8f);
    g.setColour (juce::Colour (0xff050506));
    g.drawLine (c.x - r * 0.6f, c.y, c.x + r * 0.6f, c.y, r * 0.24f);
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.drawLine (c.x - r * 0.55f, c.y + r * 0.17f, c.x + r * 0.55f, c.y + r * 0.17f, r * 0.07f);
}

// =============================================================================================
juce::StringArray ScaleModeButton::modeNames()
{
    return { juce::String::fromUTF8 ("Klasyczna (szczyty dBFS)"), juce::String::fromUTF8 ("Animowana"), juce::String::fromUTF8 ("Logarytmiczna"),
             juce::String::fromUTF8 ("Liniowa"), juce::String::fromUTF8 ("VU / Analogowa"), juce::String::fromUTF8 ("LUFS / EBU R128"),
             juce::String::fromUTF8 ("K-System (K-14)"), juce::String::fromUTF8 ("Widmowa (FFT)"), juce::String::fromUTF8 ("Szczytowa (Peak)"),
             juce::String::fromUTF8 ("Krzywa transferu") };
}

void ScaleModeButton::paintLogical (juce::Graphics& g)
{
    const auto r = local().reduced (0.5f);
    g.setColour (juce::Colour (0xff17130b));
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (col::gold.withAlpha (isMouseOver() ? 1.0f : 0.8f));
    g.drawRoundedRectangle (r, 3.0f, 0.9f);
    const int mode = juce::jlimit (0, 9, (int) proc.apvts.state.getProperty (ids::state::scaleMode, ids::kDefaultScaleMode));
    const auto name = modeNames()[mode];
    drawSpaced (g, juce::String::fromUTF8 ("TRYB SKALI:  ") + name, Fonts::get().condSemi (11.0f), 0.05f,
                r.withTrimmedLeft (8.0f).withTrimmedRight (16.0f), juce::Justification::centred, col::gold);
    const float cx = r.getRight() - 12.0f, cy = r.getCentreY();
    juce::Path chev;
    chev.startNewSubPath (cx - 3.0f, cy - 1.5f);
    chev.lineTo (cx, cy + 1.5f);
    chev.lineTo (cx + 3.0f, cy - 1.5f);
    g.setColour (col::gold);
    g.strokePath (chev, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void ScaleModeButton::mouseDown (const juce::MouseEvent&)
{
    juce::PopupMenu m;
    const auto names = modeNames();
    const int cur = juce::jlimit (0, 9, (int) proc.apvts.state.getProperty (ids::state::scaleMode, ids::kDefaultScaleMode));
    m.addSectionHeader (juce::String::fromUTF8 ("TRYB SKALI EKRANU"));
    for (int i = 0; i < names.size(); ++i)
    {
        m.addItem (i + 1, juce::String (i + 1) + ". " + names[i], true, i == cur);
    }
    juce::Component::SafePointer<ScaleModeButton> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int res) {
        if (safe == nullptr || res <= 0) return;
        safe->proc.apvts.state.setProperty (ids::state::scaleMode, res - 1, nullptr);
        safe->proc.apvts.state.setProperty (ids::state::screenWave, false, nullptr);  // wybór trybu skali wyłącza FALĘ
        safe->repaint();
    });
}

// =============================================================================================
AnalysisScreen::AnalysisScreen (MateoClipperProAudioProcessor& p) : proc (p), scaleButton (p)
{
    addAndMakeVisible (scaleButton);
}

void AnalysisScreen::layoutChildren (float scale)
{
    const auto o = logicalBounds().getPosition();
    // przycisk jest dzieckiem ekranu: współrzędne lokalne = logiczne − pozycja ekranu
    scaleButton.setLogicalBounds (R (200.0f, 11.0f, 154.0f, 18.0f), scale);
    juce::ignoreUnused (o);
}

void AnalysisScreen::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto p = toLogical (e.position);
    if (onToggleZoom == nullptr) return;
    if (p.x < 100.0f) onToggleZoom (true);
    else if (p.x > 495.0f) onToggleZoom (false);
}

void AnalysisScreen::drawBars (juce::Graphics& g, float x0, const float* db, bool zoom, bool labelsLeft)
{
    const float top = 40.0f, bottom = 151.0f, lo = zoom ? -12.0f : -36.0f, hi = 6.0f;
    auto yOf = [&] (float v) { return juce::jmap (juce::jlimit (lo, hi, v), lo, hi, bottom, top); };
    for (int c = 0; c < 2; ++c)
    {
        const R bar (x0 + 12.5f * (float) c, top, 9.8f, bottom - top);
        g.setColour (juce::Colour (0xff15161a));
        g.fillRoundedRectangle (bar.expanded (0.6f), 2.0f);
        const float y = yOf (db[c]);
        if (db[c] > lo)
        {
            juce::ColourGradient fill (juce::Colour (0xffb07a30), 0.0f, bottom, juce::Colour (0xfff0bd6a), 0.0f, top + 12.0f, false);
            g.setGradientFill (fill);
            g.fillRect (R::leftTopRightBottom (bar.getX(), juce::jmax (y, yOf (0.0f)), bar.getRight(), bottom));
            if (db[c] > 0.0f)
            {
                g.setColour (col::red);
                g.fillRect (R::leftTopRightBottom (bar.getX(), y, bar.getRight(), yOf (0.0f)));
            }
        }
        // segmenty jak w diodowym mierniku (zdjęcia): ciemne przerwy co 3 jednostki
        g.setColour (juce::Colour (0xff15161a));
        for (float yy = bottom - 2.0f; yy > top; yy -= 3.0f)
            g.fillRect (R (bar.getX(), yy, bar.getWidth(), 1.0f));
    }
    // linia sufitu na miernikach
    const float yc = yOf ((float) data.ceilingDb);
    g.setColour (data.clipMode != 0 ? col::blue : col::textDim);
    g.fillRect (R (x0 - 2.0f, yc - 1.2f, 26.5f, 2.4f));
    // podziałka
    g.setFont (Fonts::get().regular (8.6f));
    g.setColour (col::textDim.brighter (0.25f));
    std::vector<float> ticks;
    if (zoom) ticks = { 6, 3, 0, -3, -6, -9, -12 };
    else      ticks = { 6, 0, -6, -12, -18, -24, -30, -36 };
    for (float t : ticks)
    {
        const float y = yOf (t);
        const auto s = dbText (t, 0, true);
        if (labelsLeft) g.drawText (s, R (x0 - 28.0f, y - 6.0f, 24.0f, 12.0f), juce::Justification::centredRight, false);
        else            g.drawText (s, R (x0 + 26.0f, y - 6.0f, 24.0f, 12.0f), juce::Justification::centredLeft, false);
    }
}

void AnalysisScreen::drawCurve (juce::Graphics& g)
{
    const float gx0 = 111.0f, gx1 = 479.0f, gy0 = 42.0f, gy1 = 160.0f;
    auto xOf = [&] (double db) { return gx0 + (float) ((juce::jlimit (-30.0, 6.0, db) + 30.0) / 36.0) * (gx1 - gx0); };
    auto yOf = [&] (double db) { return gy1 - (float) ((juce::jlimit (-30.0, 6.0, db) + 30.0) / 36.0) * (gy1 - gy0); };
    // siatka
    g.setColour (juce::Colour (0xff1b1d22));
    for (int v = -30; v <= 6; v += 6)
    {
        g.drawLine (xOf (v), gy0, xOf (v), gy1, 0.8f);
        g.drawLine (gx0, yOf (v), gx1, yOf (v), 0.8f);
    }
    g.setColour (juce::Colour (0xff2a2d33));
    g.drawRect (R::leftTopRightBottom (gx0, gy0, gx1, gy1), 0.8f);
    g.setFont (Fonts::get().regular (8.6f));
    g.setColour (col::textDim.brighter (0.25f));
    for (int v = -30; v <= 6; v += 6)
    {
        g.drawText (dbText (v, 0, true), R (gx0 - 30.0f, yOf (v) - 6.0f, 26.0f, 12.0f), juce::Justification::centredRight, false);
        g.drawText (dbText (v, 0, true), R (xOf (v) - 14.0f, gy1 + 4.0f, 28.0f, 12.0f), juce::Justification::centred, false);
    }

    const bool clipOn = data.clipMode != 0;
    const double ceil = data.ceilingDb;
    // sufit
    g.setColour (clipOn ? col::blue : col::textDim);
    g.drawLine (gx0, yOf (ceil), gx1, yOf (ceil), 1.3f);
    drawSpaced (g, clipOn ? juce::String::fromUTF8 ("SUFIT ") + dbText (ceil, 1) + " dBFS" : juce::String::fromUTF8 ("SUFIT (CLIPPER WYŁ.)"),
                Fonts::get().cond (10.0f), 0.08f, R (xOf (-11.0) - 70.0f, yOf (ceil) - 15.0f, 140.0f, 12.0f), juce::Justification::centred,
                clipOn ? col::blue : col::textDim);
    // linia 1:1 (przerywana) powyżej sufitu
    {
        juce::Path id;
        id.startNewSubPath (xOf (ceil), yOf (ceil));
        id.lineTo (xOf (6.0), yOf (6.0));
        juce::Path dashed;
        const float dashes[] = { 3.0f, 3.0f };
        juce::PathStrokeType (0.9f).createDashedStroke (dashed, id, dashes, 2);
        g.setColour (col::textDim.withAlpha (0.7f));
        g.fillPath (dashed);
    }
    // krzywa transferu (GOLD → CLIPPER)
    auto curveDb = [&] (double inDb) {
        const double y = dsp::staticTransfer (data.clipMode, ceil, data.goldPercent, data.goldRange, data.goldChar, std::pow (10.0, inDb / 20.0));
        return y > 0.0 ? 20.0 * std::log10 (y) : -200.0;
    };
    juce::Path curve;
    for (double d = -30.0; d <= 6.0001; d += 0.2)
    {
        const P pt (xOf (d), yOf (curveDb (d)));
        if (d <= -30.0) curve.startNewSubPath (pt); else curve.lineTo (pt);
    }
    g.setColour (col::gold.withAlpha (0.10f));
    g.strokePath (curve, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (col::gold);
    g.strokePath (curve, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    // punkt bieżącego sygnału
    if (data.pointInDb > -30.0f)
    {
        const P pt (xOf (data.pointInDb), yOf (curveDb (data.pointInDb)));
        g.setColour (col::gold.withAlpha (0.35f));
        g.fillEllipse (R (pt.x - 6.0f, pt.y - 6.0f, 12.0f, 12.0f));
        g.setColour (juce::Colour (0xfff6e3b8));
        g.fillEllipse (R (pt.x - 3.6f, pt.y - 3.6f, 7.2f, 7.2f));
        g.setColour (col::goldDeep);
        g.drawEllipse (R (pt.x - 3.6f, pt.y - 3.6f, 7.2f, 7.2f), 0.9f);
    }
    // podpisy
    static const char* modes[] = { "WYŁ.", "CLASSIC", "MODERN", "HARD" };
    drawSpaced (g, juce::String::fromUTF8 ("WYJŚCIE dBFS"), Fonts::get().cond (10.0f), 0.1f, R (gx0 + 8.0f, gy0 + 1.0f, 120.0f, 13.0f),
                juce::Justification::centredLeft, col::label.withAlpha (0.8f));
    drawSpaced (g, juce::String::fromUTF8 (modes[juce::jlimit (0, 3, data.clipMode)]) + juce::String::fromUTF8 (" · GOLD ")
                    + juce::String (juce::roundToInt (data.goldPercent)) + " %",
                Fonts::get().cond (10.0f), 0.1f, R (gx0 + 8.0f, gy0 + 24.0f, 160.0f, 13.0f), juce::Justification::centredLeft, col::gold);
    drawSpaced (g, juce::String::fromUTF8 ("WEJŚCIE dBFS"), Fonts::get().cond (10.0f), 0.1f, R (gx1 - 128.0f, gy1 - 15.0f, 122.0f, 13.0f),
                juce::Justification::centredRight, col::label.withAlpha (0.8f));
}

void AnalysisScreen::paintLogical (juce::Graphics& g)
{
    const auto r = local();
    // ramka i ekran
    g.setColour (juce::Colour (0xff15161a));
    g.fillRoundedRectangle (r, 9.0f);
    g.setColour (col::hairline);
    g.drawRoundedRectangle (r.reduced (0.5f), 9.0f, 0.9f);
    const auto scr = r.reduced (5.0f);
    g.setColour (col::inset);
    g.fillRoundedRectangle (scr, 6.0f);
    juce::ColourGradient shade (juce::Colours::black.withAlpha (0.6f), 0.0f, scr.getY(), juce::Colours::transparentBlack, 0.0f, scr.getY() + 10.0f, false);
    g.setGradientFill (shade);
    g.fillRoundedRectangle (scr, 6.0f);

    // górny pasek
    drawSpaced (g, juce::String::fromUTF8 ("PRZYCIĘCIE"), Fonts::get().regular (9.6f), 0.1f, R (12.0f, 14.0f, 60.0f, 14.0f), juce::Justification::centredLeft, col::textDim);
    drawSpaced (g, dbText (data.clipDb, 1) + " dB", Fonts::get().semibold (12.5f), 0.0f, R (66.0f, 13.5f, 60.0f, 15.0f), juce::Justification::centredLeft, col::gold);
    drawSpaced (g, "TRUE PEAK", Fonts::get().regular (9.6f), 0.1f, R (420.0f, 14.0f, 84.0f, 14.0f), juce::Justification::centredRight, col::textDim);
    drawSpaced (g, dbText (data.truePeakDb, 1) + " dBTP", Fonts::get().semibold (12.5f), 0.0f, R (510.0f, 13.5f, 60.0f, 15.0f), juce::Justification::centredLeft, col::blue);

    // mierniki wejścia (lewo) i wyjścia (prawo)
    drawBars (g, 36.0f, data.inPeakDb, data.zoomIn, true);
    drawBars (g, 514.0f, data.outPeakDb, data.zoomOut, false);
    drawSpaced (g, (data.inLufs <= -199.0f ? juce::String::fromUTF8 ("−∞") : dbText (data.inLufs, 1)) + " LUFS", Fonts::get().semibold (11.0f), 0.0f,
                R (6.0f, 156.0f, 80.0f, 13.0f), juce::Justification::centred, col::gold);
    drawSpaced (g, juce::String::fromUTF8 ("WEJ. ") + dbText (data.inPeakHoldDb, 1, true) + " dBFS", Fonts::get().regular (9.5f), 0.0f,
                R (6.0f, 168.0f, 80.0f, 12.0f), juce::Justification::centred, col::label);
    drawSpaced (g, (data.outLufs <= -199.0f ? juce::String::fromUTF8 ("−∞") : dbText (data.outLufs, 1)) + " LUFS", Fonts::get().semibold (11.0f), 0.0f,
                R (483.0f, 156.0f, 80.0f, 13.0f), juce::Justification::centred, col::gold);
    drawSpaced (g, dbText (data.truePeakDb, 1) + " dBTP", Fonts::get().regular (9.5f), 0.0f, R (483.0f, 168.0f, 80.0f, 12.0f),
                juce::Justification::centred, col::blue);

    if (data.wave) drawWave (g);
    else if (data.scaleMode == 9) drawCurve (g);
    else drawMode (g, data.scaleMode);
}

void AnalysisScreen::drawWave (juce::Graphics& g)
{
    const float gx0 = 111.0f, gx1 = 479.0f, gy0 = 38.0f, gy1 = 162.0f;
    const float lo = -36.0f, hi = 6.0f;
    auto yOf = [&] (float db) { return juce::jmap (juce::jlimit (lo, hi, db), lo, hi, gy1, gy0); };
    // siatka i podziałka (jak na zdjęciu: 6, CLIP, −6 … −36)
    g.setFont (Fonts::get().regular (8.6f));
    for (int v = 6; v >= -36; v -= 6)
    {
        g.setColour (juce::Colour (0xff1b1d22));
        g.drawLine (gx0, yOf ((float) v), gx1, yOf ((float) v), 0.8f);
        g.setColour (col::textDim.brighter (0.25f));
        g.drawText (dbText (v, 0, false), R (gx0 - 30.0f, yOf ((float) v) - 6.0f, 26.0f, 12.0f), juce::Justification::centredRight, false);
    }
    g.setColour (juce::Colour (0xff2a2d33));
    g.drawRect (R::leftTopRightBottom (gx0, gy0, gx1, gy1), 0.8f);

    const int n = (int) data.waveInDb.size();
    if (n > 1)
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (R::leftTopRightBottom (gx0, gy0, gx1, gy1).toNearestInt());
        auto xOf = [&] (int i) { return gx0 + (gx1 - gx0) * (float) i / (float) (n - 1); };
        // wyjście: wypełnienie
        juce::Path fill;
        fill.startNewSubPath (gx0, gy1);
        for (int i = 0; i < n; ++i) fill.lineTo (xOf (i), yOf (data.waveOutDb[(size_t) i]));
        fill.lineTo (gx1, gy1);
        fill.closeSubPath();
        juce::ColourGradient fg (col::gold.withAlpha (0.28f), 0.0f, gy0, col::gold.withAlpha (0.05f), 0.0f, gy1, false);
        g.setGradientFill (fg);
        g.fillPath (fill);
        // wejście clippera: linia
        juce::Path line;
        for (int i = 0; i < n; ++i)
        {
            const P p (xOf (i), yOf (data.waveInDb[(size_t) i]));
            if (i == 0) line.startNewSubPath (p); else line.lineTo (p);
        }
        g.setColour (juce::Colour (0xffe9c88f).withAlpha (0.35f));
        g.strokePath (line, juce::PathStrokeType (2.6f));
        g.setColour (juce::Colour (0xffeccf9a));
        g.strokePath (line, juce::PathStrokeType (1.1f));
    }
    // sufit
    const bool clipOn = data.clipMode != 0;
    const float yc = yOf ((float) data.ceilingDb);
    g.setColour (clipOn ? col::blue : col::textDim);
    g.drawLine (gx0, yc, gx1, yc, 1.3f);
    drawSpaced (g, "CLIP", Fonts::get().regular (8.6f), 0.05f, R (gx1 + 3.0f, yc - 6.0f, 26.0f, 12.0f), juce::Justification::centredLeft,
                clipOn ? col::blue : col::textDim);
    drawSpaced (g, juce::String::fromUTF8 ("FALA · WEJŚCIE CLIPPERA (linia) / WYJŚCIE (pole) · 3 s"), Fonts::get().cond (9.5f), 0.06f,
                R (gx0 + 6.0f, gy0 + 3.0f, 300.0f, 11.0f), juce::Justification::centredLeft, col::label.withAlpha (0.8f));
}

// =============================================================================================
void ClipClockDisplay::paintLogical (juce::Graphics& g)
{
    // dwa pola obok siebie jak na zdjęciu: MAKS. CLIP (biały) i MIN:SEK (niebieski)
    const auto r = local();
    const float w = (r.getWidth() - 8.0f) * 0.5f;
    const juce::Colour tc (0xff8e9197);
    auto field = [&] (float x, const juce::String& title, const juce::String& value, juce::Colour vc) {
        drawSpaced (g, title, Fonts::get().semibold (10.5f), 0.04f, R (x, 0.0f, w, 14.0f), juce::Justification::centred, tc);
        const R box (x, 18.0f, w, r.getHeight() - 19.0f);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (box.translated (0.0f, 1.0f), 6.0f);
        g.setColour (juce::Colour (0xff0e0f11));
        g.fillRoundedRectangle (box, 6.0f);
        juce::ColourGradient sh (juce::Colours::black.withAlpha (0.6f), 0.0f, box.getY(), juce::Colours::transparentBlack, 0.0f, box.getY() + 8.0f, false);
        g.setGradientFill (sh);
        g.fillRoundedRectangle (box, 6.0f);
        g.setColour (juce::Colour (0xff26282d));
        g.drawRoundedRectangle (box.reduced (0.5f), 6.0f, 0.8f);
        g.setColour (vc);
        g.setFont (Fonts::get().semibold (16.0f));
        g.drawText (value, box, juce::Justification::centred, false);
    };
    field (0.0f, "MAKS. CLIP", maxT, juce::Colour (0xffeeeae2));
    field (w + 8.0f, "MIN:SEK", timeT, juce::Colour (0xff6fa8e6));
}
} // namespace mateo::gui

// =============================================================================================
// Etap 3: tryby skali ekranu. Obszar środkowy: x 111…479, y 38…162 (współrzędne ekranu).
// Pokrętła GOLD/ALCHEMIA leżą przy lewej i prawej krawędzi, więc paski i odczyty zajmują środek (x ≈ 180…410).
namespace mateo::gui
{
namespace
{
constexpr float AX0 = 111.0f, AX1 = 479.0f, AY0 = 38.0f, AY1 = 162.0f;
constexpr float CX0 = 182.0f, CX1 = 408.0f;   // środek wolny od pokręteł

juce::String lufsText (float v) { return v <= -69.0f ? juce::String::fromUTF8 ("−∞") : dbText (v, 1); }

void grid (juce::Graphics& g, float y)
{
    g.setColour (juce::Colour (0xff1b1d22));
    g.drawLine (AX0, y, AX1, y, 0.8f);
}

void title (juce::Graphics& g, const juce::String& t)
{
    drawSpaced (g, t, Fonts::get().cond (9.5f), 0.08f, R (AX0 + 6.0f, AY0 + 2.0f, 360.0f, 11.0f), juce::Justification::centredLeft,
                col::label.withAlpha (0.85f));
}

void frameArea (juce::Graphics& g)
{
    g.setColour (juce::Colour (0xff2a2d33));
    g.drawRect (R::leftTopRightBottom (AX0, AY0, AX1, AY1), 0.8f);
}

// przebieg z historii (najstarszy → najnowszy) jako ścieżka
juce::Path historyPath (const std::vector<float>& v, std::function<float (float)> yOf, bool closed, float baseY)
{
    juce::Path p;
    const int n = (int) v.size();
    if (n < 2) return p;
    auto xOf = [&] (int i) { return AX0 + (AX1 - AX0) * (float) i / (float) (n - 1); };
    if (closed) p.startNewSubPath (AX0, baseY);
    for (int i = 0; i < n; ++i)
    {
        const P pt (xOf (i), yOf (v[(size_t) i]));
        if (! closed && i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
    }
    if (closed) { p.lineTo (AX1, baseY); p.closeSubPath(); }
    return p;
}
} // namespace

void AnalysisScreen::mouseUp (const juce::MouseEvent& e)
{
    if (data.wave || onResetRequest == nullptr) return;
    const auto p = toLogical (e.position);
    if (! R::leftTopRightBottom (CX0, AY0, CX1, AY1).contains (p)) return;
    if (data.scaleMode == 5 || data.scaleMode == 8 || data.scaleMode == 0) onResetRequest (data.scaleMode);
}

void AnalysisScreen::drawHBar (juce::Graphics& g, R r, float db, float lo, float hi, float holdDb, bool kZones, float redFrom)
{
    auto xOf = [&] (float v) { return juce::jmap (juce::jlimit (lo, hi, v), lo, hi, r.getX(), r.getRight()); };
    g.setColour (juce::Colour (0xff15161a));
    g.fillRoundedRectangle (r.expanded (0.6f), 1.5f);
    if (db > lo)
    {
        const float x = xOf (db);
        if (kZones)
        {
            // K-System: zielony < 0, żółty 0…+4, czerwony > +4 (wartości w skali K)
            const float x0 = xOf (0.0f), x4 = xOf (4.0f);
            g.setColour (juce::Colour (0xff4caf50));
            g.fillRect (R::leftTopRightBottom (r.getX(), r.getY(), juce::jmin (x, x0), r.getBottom()));
            if (x > x0) { g.setColour (juce::Colour (0xffe0c14a)); g.fillRect (R::leftTopRightBottom (x0, r.getY(), juce::jmin (x, x4), r.getBottom())); }
            if (x > x4) { g.setColour (col::red); g.fillRect (R::leftTopRightBottom (x4, r.getY(), x, r.getBottom())); }
        }
        else
        {
            const float xr = xOf (redFrom);
            juce::ColourGradient fill (juce::Colour (0xffb07a30), r.getX(), 0.0f, juce::Colour (0xfff0bd6a), xr, 0.0f, false);
            g.setGradientFill (fill);
            g.fillRect (R::leftTopRightBottom (r.getX(), r.getY(), juce::jmin (x, xr), r.getBottom()));
            if (x > xr) { g.setColour (col::red); g.fillRect (R::leftTopRightBottom (xr, r.getY(), x, r.getBottom())); }
        }
        // segmenty
        g.setColour (juce::Colour (0xff15161a));
        for (float xx = r.getX() + 2.0f; xx < x; xx += 3.0f) g.fillRect (R (xx, r.getY(), 1.0f, r.getHeight()));
    }
    if (holdDb > lo)
    {
        g.setColour (juce::Colour (0xfff2efe8));
        g.fillRect (R (xOf (holdDb) - 0.7f, r.getY() - 1.0f, 1.4f, r.getHeight() + 2.0f));
    }
}

void AnalysisScreen::drawMode (juce::Graphics& g, int mode)
{
    const auto& F = Fonts::get();
    const auto lab = col::textDim.brighter (0.25f);
    auto scaleTicks = [&] (R bar, float lo, float hi, std::initializer_list<int> ticks, juce::String suffix, float offsetLabel) {
        g.setFont (F.regular (8.2f));
        for (int t : ticks)
        {
            const float x = juce::jmap ((float) t, lo, hi, bar.getX(), bar.getRight());
            g.setColour (juce::Colour (0xff3a3d44));
            g.drawLine (x, bar.getBottom() + 1.0f, x, bar.getBottom() + 3.5f, 0.8f);
            g.setColour (lab);
            g.drawText (dbText (t, 0, offsetLabel > 0.0f && t > 0) + suffix, R (x - 14.0f, bar.getBottom() + 3.5f, 28.0f, 10.0f), juce::Justification::centred, false);
        }
    };
    auto rowLabel = [&] (const juce::String& t, const juce::String& v, float y, juce::Colour vc) {
        drawSpaced (g, t, F.cond (9.5f), 0.06f, R (CX0 - 4.0f, y - 6.0f, 40.0f, 12.0f), juce::Justification::centredLeft, col::label);
        drawSpaced (g, v, F.semibold (10.5f), 0.0f, R (CX1 - 52.0f, y - 6.5f, 52.0f, 13.0f), juce::Justification::centredRight, vc);
    };
    const float bx0 = CX0 + 34.0f, bx1 = CX1 - 56.0f;

    switch (mode)
    {
        case 0: // Klasyczna (szczyty dBFS)
        {
            frameArea (g);
            title (g, juce::String::fromUTF8 ("KLASYCZNA · SZCZYTY dBFS (próbkowe, podtrzymanie 1,5 s) · klik = reset"));
            const float lo = -36.0f, hi = 6.0f;
            const float ys[] = { 58.0f, 70.0f, 100.0f, 112.0f };
            const float vals[] = { data.inPeakDb[0], data.inPeakDb[1], data.outPeakDb[0], data.outPeakDb[1] };
            const float holds[] = { data.inHoldDb[0], data.inHoldDb[1], data.outHoldDb[0], data.outHoldDb[1] };
            const char* names[] = { "WEJ. L", "WEJ. P", "WYJ. L", "WYJ. P" };
            for (int i = 0; i < 4; ++i)
            {
                drawHBar (g, R (bx0, ys[i] - 4.0f, bx1 - bx0, 8.0f), vals[i], lo, hi, holds[i], false, 0.0f);
                rowLabel (juce::String::fromUTF8 (names[i]), dbText (holds[i], 1, true), ys[i], col::gold);
            }
            scaleTicks (R (bx0, 112.0f - 4.0f, bx1 - bx0, 8.0f), lo, hi, { -36, -24, -12, -6, 0, 6 }, "", 1.0f);
            const float gr = data.clipDb;
            drawSpaced (g, juce::String::fromUTF8 ("PRZYCIĘCIE"), F.cond (9.5f), 0.06f, R (CX0 - 4.0f, 136.0f, 60.0f, 12.0f), juce::Justification::centredLeft, col::label);
            const R grBar (bx0, 138.0f, bx1 - bx0, 8.0f);
            g.setColour (juce::Colour (0xff15161a));
            g.fillRoundedRectangle (grBar.expanded (0.6f), 1.5f);
            g.setColour (col::red);
            g.fillRect (grBar.withWidth (grBar.getWidth() * juce::jlimit (0.0f, 1.0f, gr / 12.0f)));
            drawSpaced (g, dbText (gr, 1) + " dB", F.semibold (10.5f), 0.0f, R (CX1 - 52.0f, 135.5f, 52.0f, 13.0f), juce::Justification::centredRight, col::red.brighter (0.3f));
            break;
        }
        case 1: // Animowana: historia PRZYCIĘCIA
        {
            const float lo = 0.0f, hi = 12.0f;
            auto yOf = [&] (float db) { return juce::jmap (juce::jlimit (lo, hi, db), lo, hi, AY0 + 14.0f, AY1); };
            g.setFont (F.regular (8.6f));
            for (int v = 0; v <= 12; v += 3)
            {
                grid (g, yOf ((float) v));
                g.setColour (lab);
                g.drawText (juce::String (v), R (AX0 - 30.0f, yOf ((float) v) - 6.0f, 26.0f, 12.0f), juce::Justification::centredRight, false);
            }
            frameArea (g);
            if (data.waveGrDb.size() > 1)
            {
                juce::Graphics::ScopedSaveState ss (g);
                g.reduceClipRegion (R::leftTopRightBottom (AX0, AY0, AX1, AY1).toNearestInt());
                auto path = historyPath (data.waveGrDb, yOf, true, yOf (0.0f));
                juce::ColourGradient fg (col::red.withAlpha (0.25f), 0.0f, AY0, col::red.withAlpha (0.75f), 0.0f, AY1, false);
                g.setGradientFill (fg);
                g.fillPath (path);
                g.setColour (juce::Colour (0xffff7a6a));
                g.strokePath (historyPath (data.waveGrDb, yOf, false, 0.0f), juce::PathStrokeType (1.1f));
            }
            title (g, juce::String::fromUTF8 ("ANIMOWANA · PRZYCIĘCIE CLIPPERA W CZASIE (dB, 3 s)"));
            break;
        }
        case 2: // Logarytmiczna
        case 3: // Liniowa
        {
            const bool lin = mode == 3;
            juce::Graphics::ScopedSaveState ss (g);
            const float mid = (AY0 + 14.0f + AY1) * 0.5f;
            std::function<float (float)> yOf;
            if (lin)
                yOf = [&] (float db) { const float a = db <= -119.0f ? 0.0f : std::pow (10.0f, db / 20.0f); return mid - juce::jlimit (0.0f, 1.25f, a) / 1.25f * (AY1 - mid); };
            else
                yOf = [&] (float db) { return juce::jmap (juce::jlimit (-60.0f, 6.0f, db), -60.0f, 6.0f, AY1, AY0 + 14.0f); };
            g.setFont (F.regular (8.6f));
            if (lin)
            {
                for (float a : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f })
                {
                    const float y = mid - a / 1.25f * (AY1 - mid), y2 = mid + a / 1.25f * (AY1 - mid);
                    grid (g, y); grid (g, y2);
                    g.setColour (lab);
                    g.drawText (juce::String (a, 2), R (AX0 - 32.0f, y - 6.0f, 28.0f, 12.0f), juce::Justification::centredRight, false);
                }
            }
            else
            {
                for (int v = 6; v >= -60; v -= 12)
                {
                    grid (g, yOf ((float) v));
                    g.setColour (lab);
                    g.drawText (dbText (v, 0, v > 0), R (AX0 - 30.0f, yOf ((float) v) - 6.0f, 26.0f, 12.0f), juce::Justification::centredRight, false);
                }
            }
            frameArea (g);
            g.reduceClipRegion (R::leftTopRightBottom (AX0, AY0, AX1, AY1).toNearestInt());
            if (data.waveOutDb.size() > 1)
            {
                if (lin)
                {
                    // obwiednia ± (lustrzana) – wyjście wypełnione, wejście linią
                    auto yNeg = [&] (float db) { return 2.0f * mid - yOf (db); };
                    juce::Path env = historyPath (data.waveOutDb, yOf, false, 0.0f);
                    const int n = (int) data.waveOutDb.size();
                    for (int i = n - 1; i >= 0; --i)
                        env.lineTo (AX0 + (AX1 - AX0) * (float) i / (float) (n - 1), yNeg (data.waveOutDb[(size_t) i]));
                    env.closeSubPath();
                    g.setColour (col::gold.withAlpha (0.30f));
                    g.fillPath (env);
                    g.setColour (juce::Colour (0xffeccf9a));
                    g.strokePath (historyPath (data.waveInDb, yOf, false, 0.0f), juce::PathStrokeType (1.0f));
                    g.strokePath (historyPath (data.waveInDb, yNeg, false, 0.0f), juce::PathStrokeType (1.0f));
                }
                else
                {
                    g.setColour (col::gold.withAlpha (0.25f));
                    g.fillPath (historyPath (data.waveOutDb, yOf, true, AY1));
                    g.setColour (juce::Colour (0xffeccf9a));
                    g.strokePath (historyPath (data.waveInDb, yOf, false, 0.0f), juce::PathStrokeType (1.1f));
                }
            }
            // sufit
            const float yc = lin ? yOf ((float) data.ceilingDb) : yOf ((float) data.ceilingDb);
            g.setColour (data.clipMode != 0 ? col::blue : col::textDim);
            g.drawLine (AX0, yc, AX1, yc, 1.1f);
            if (lin) g.drawLine (AX0, 2.0f * mid - yc, AX1, 2.0f * mid - yc, 1.1f);
            title (g, lin ? juce::String::fromUTF8 ("LINIOWA · AMPLITUDA 0…1 (1 = 0 dBFS) · WEJŚCIE (linia) / WYJŚCIE (pole) · 3 s")
                          : juce::String::fromUTF8 ("LOGARYTMICZNA · −60…+6 dBFS · WEJŚCIE (linia) / WYJŚCIE (pole) · 3 s"));
            break;
        }
        case 4: // VU / Analogowa
        {
            frameArea (g);
            title (g, juce::String::fromUTF8 ("VU / ANALOGOWA · balistyka 300 ms · 0 VU = ") + dbText (data.vuRefDb, 0) + " dBFS");
            const float lo = -20.0f, hi = 3.0f;
            const float ys[] = { 66.0f, 108.0f };
            const float vals[] = { data.inVuDb - data.vuRefDb, data.outVuDb - data.vuRefDb };
            const char* names[] = { "WEJŚCIE", "WYJŚCIE" };
            for (int i = 0; i < 2; ++i)
            {
                const R bar (bx0, ys[i] - 6.0f, bx1 - bx0, 12.0f);
                drawHBar (g, bar, vals[i], lo, hi, -120.0f, false, 0.0f);
                rowLabel (juce::String::fromUTF8 (names[i]), (vals[i] < -60.0f ? juce::String::fromUTF8 ("−∞") : dbText (vals[i], 1, true)) + " VU", ys[i],
                          vals[i] > 0.0f ? col::red.brighter (0.3f) : col::gold);
                scaleTicks (bar, lo, hi, { -20, -10, -7, -5, -3, 0, 3 }, "", 1.0f);
            }
            break;
        }
        case 5: // LUFS / EBU R128
        {
            const float lo = -40.0f, hi = -4.0f;
            auto yOf = [&] (float v) { return juce::jmap (juce::jlimit (lo, hi, v), lo, hi, AY1, 98.0f); };
            g.setFont (F.regular (8.6f));
            for (int v = -4; v >= -40; v -= 12)
            {
                grid (g, yOf ((float) v));
                g.setColour (lab);
                g.drawText (juce::String (v), R (AX0 - 30.0f, yOf ((float) v) - 6.0f, 26.0f, 12.0f), juce::Justification::centredRight, false);
            }
            frameArea (g);
            {
                juce::Graphics::ScopedSaveState ss (g);
                g.reduceClipRegion (R::leftTopRightBottom (AX0, 96.0f, AX1, AY1).toNearestInt());
                const float yt = yOf (-14.0f);
                g.setColour (col::blue.withAlpha (0.6f));
                g.drawLine (AX0, yt, AX1, yt, 0.9f);
                auto fy = [&] (float v) { return yOf (v <= -69.0f ? lo - 5.0f : v); };
                g.setColour (col::label.withAlpha (0.7f));
                g.strokePath (historyPath (data.lufsHistIn, fy, false, 0.0f), juce::PathStrokeType (1.0f));
                g.setColour (col::gold);
                g.strokePath (historyPath (data.lufsHistOut, fy, false, 0.0f), juce::PathStrokeType (1.5f));
            }
            title (g, juce::String::fromUTF8 ("LUFS / EBU R128 · M 400 ms · S 3 s · I zintegrowana · historia S 60 s · klik = reset I"));
            // tabela odczytów
            const float cx[] = { 255.0f, 305.0f, 355.0f };
            const char* hd[] = { "M", "S", "I" };
            for (int i = 0; i < 3; ++i)
                drawSpaced (g, hd[i], F.semibold (9.5f), 0.0f, R (cx[i] - 22.0f, 52.0f, 44.0f, 11.0f), juce::Justification::centred, col::label);
            const float inV[] = { data.inM, data.inS, data.inI }, outV[] = { data.outM, data.outS, data.outI };
            drawSpaced (g, juce::String::fromUTF8 ("WEJŚCIE"), F.cond (9.5f), 0.06f, R (CX0, 63.0f, 50.0f, 12.0f), juce::Justification::centredLeft, col::label);
            drawSpaced (g, juce::String::fromUTF8 ("WYJŚCIE"), F.cond (9.5f), 0.06f, R (CX0, 78.0f, 50.0f, 12.0f), juce::Justification::centredLeft, col::label);
            for (int i = 0; i < 3; ++i)
            {
                drawSpaced (g, lufsText (inV[i]), F.semibold (11.0f), 0.0f, R (cx[i] - 24.0f, 62.5f, 48.0f, 13.0f), juce::Justification::centred, col::label.brighter (0.3f));
                drawSpaced (g, lufsText (outV[i]), F.semibold (12.0f), 0.0f, R (cx[i] - 24.0f, 77.0f, 48.0f, 14.0f), juce::Justification::centred, col::gold);
            }
            drawSpaced (g, "LUFS", F.regular (9.0f), 0.04f, R (380.0f, 78.0f, 30.0f, 12.0f), juce::Justification::centredLeft, col::label);
            break;
        }
        case 6: // K-System (K-14)
        {
            frameArea (g);
            title (g, juce::String::fromUTF8 ("K-SYSTEM (K-14) · RMS · 0 = −14 dBFS RMS · zielony < 0, żółty do +4, czerwony powyżej"));
            const float lo = -20.0f, hi = 14.0f;
            const float ys[] = { 66.0f, 108.0f };
            const float vals[] = { data.inRmsDb + 14.0f, data.outRmsDb + 14.0f };
            const char* names[] = { "WEJŚCIE", "WYJŚCIE" };
            for (int i = 0; i < 2; ++i)
            {
                const R bar (bx0, ys[i] - 6.0f, bx1 - bx0, 12.0f);
                drawHBar (g, bar, vals[i], lo, hi, -120.0f, true, 0.0f);
                rowLabel (juce::String::fromUTF8 (names[i]), vals[i] < -60.0f ? juce::String::fromUTF8 ("−∞") : dbText (vals[i], 1, true), ys[i],
                          vals[i] > 4.0f ? col::red.brighter (0.3f) : (vals[i] > 0.0f ? juce::Colour (0xffe0c14a) : juce::Colour (0xff7ccf80)));
                scaleTicks (bar, lo, hi, { -20, -12, -6, 0, 4, 8, 14 }, "", 1.0f);
            }
            break;
        }
        case 7: // Widmowa (FFT)
        {
            const float lo = -90.0f, hi = 0.0f;
            auto yOf = [&] (float db) { return juce::jmap (juce::jlimit (lo, hi, db), lo, hi, AY1, AY0 + 14.0f); };
            auto xOfF = [&] (float f) { return juce::jmap (std::log10 (f), std::log10 (20.0f), std::log10 (20000.0f), AX0, AX1); };
            g.setFont (F.regular (8.2f));
            for (int v = 0; v >= -90; v -= 18)
            {
                grid (g, yOf ((float) v));
                g.setColour (lab);
                g.drawText (juce::String (v), R (AX0 - 30.0f, yOf ((float) v) - 6.0f, 26.0f, 12.0f), juce::Justification::centredRight, false);
            }
            for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
            {
                const float x = xOfF (f);
                g.setColour (juce::Colour (0xff1b1d22));
                g.drawLine (x, AY0 + 14.0f, x, AY1, 0.8f);
                g.setColour (lab);
                g.drawText (f >= 1000.0f ? juce::String (f / 1000.0f, 0) + "k" : juce::String ((int) f), R (x - 14.0f, AY1 + 1.0f, 28.0f, 10.0f), juce::Justification::centred, false);
            }
            frameArea (g);
            const int n = (int) data.specOutDb.size();
            if (n > 1)
            {
                juce::Graphics::ScopedSaveState ss (g);
                g.reduceClipRegion (R::leftTopRightBottom (AX0, AY0, AX1, AY1).toNearestInt());
                auto pathOf = [&] (const std::vector<float>& v, bool closed) {
                    juce::Path p;
                    if (closed) p.startNewSubPath (AX0, AY1);
                    for (int i = 0; i < n; ++i)
                    {
                        const P pt (AX0 + (AX1 - AX0) * (float) i / (float) (n - 1), yOf (v[(size_t) i]));
                        if (! closed && i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
                    }
                    if (closed) { p.lineTo (AX1, AY1); p.closeSubPath(); }
                    return p;
                };
                juce::ColourGradient fg (col::gold.withAlpha (0.35f), 0.0f, AY0, col::gold.withAlpha (0.05f), 0.0f, AY1, false);
                g.setGradientFill (fg);
                g.fillPath (pathOf (data.specOutDb, true));
                g.setColour (col::gold);
                g.strokePath (pathOf (data.specOutDb, false), juce::PathStrokeType (1.2f));
                g.setColour (col::label.withAlpha (0.55f));
                g.strokePath (pathOf (data.specInDb, false), juce::PathStrokeType (0.9f));
            }
            title (g, juce::String::fromUTF8 ("WIDMOWA (FFT 4096, okno Hanna) · WYJŚCIE (złote) / WEJŚCIE (szare) · dB względem pełnej skali"));
            break;
        }
        case 8: // Szczytowa (Peak)
        {
            frameArea (g);
            title (g, juce::String::fromUTF8 ("SZCZYTOWA · TRUE PEAK (8× / 4× / 2×) i szczyt próbkowy wyjścia · od resetu · klik = reset"));
            auto big = [&] (const juce::String& head, const juce::String& v, float x, juce::Colour c) {
                drawSpaced (g, head, F.cond (9.5f), 0.06f, R (x - 45.0f, 52.0f, 90.0f, 12.0f), juce::Justification::centred, col::label);
                drawSpaced (g, v, F.semibold (17.0f), 0.0f, R (x - 45.0f, 64.0f, 90.0f, 20.0f), juce::Justification::centred, c);
            };
            const float plr = (data.tpHoldDb > -100.0f && data.outI > -69.0f) ? data.tpHoldDb - data.outI : -200.0f;
            big ("TRUE PEAK MAKS.", dbText (data.tpHoldDb, 2, true) + " dBTP", 230.0f, data.tpHoldDb > 0.0f ? col::red.brighter (0.3f) : col::blue);
            big (juce::String::fromUTF8 ("SZCZYT PRÓBKOWY"), dbText (data.outSampleMaxDb, 2, true) + " dBFS", 312.0f, col::gold);
            big ("PLR", plr < -100.0f ? juce::String::fromUTF8 ("—") : dbText (plr, 1) + " dB", 388.0f, col::label.brighter (0.3f));
            const R bar (bx0, 112.0f, bx1 - bx0, 10.0f);
            drawSpaced (g, "TP", F.cond (9.5f), 0.06f, R (CX0 - 4.0f, 111.0f, 30.0f, 12.0f), juce::Justification::centredLeft, col::label);
            drawHBar (g, bar, data.truePeakDb, -24.0f, 3.0f, data.tpHoldDb, false, 0.0f);
            scaleTicks (bar, -24.0f, 3.0f, { -24, -18, -12, -6, -3, 0, 3 }, "", 1.0f);
            break;
        }
        default: break;
    }
}
} // namespace mateo::gui
