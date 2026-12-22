#include "Controls.h"
#include "../../dsp/Curves.h"

namespace mateo::gui
{
using P = juce::Point<float>;
using R = juce::Rectangle<float>;

namespace
{
juce::RangedAudioParameter& paramFor (MateoClipperProAudioProcessor& p, const char* id)
{
    auto* prm = p.apvts.getParameter (id);
    jassert (prm != nullptr);
    return *prm;
}
float deg (float d) { return juce::degreesToRadians (d); }
constexpr float kPad = 10.0f; // margines diod (edytor powiększa ich prostokąty o tyle samo)
} // namespace

// =============================================================================================
Knob::Knob (MateoClipperProAudioProcessor& p, const char* id, KnobStyle s, float startDeg, float endDeg, Map pf, Map vf, int st)
    : proc (p), param (paramFor (p, id)),
      attachment (param, [this] (float v) { value = v; repaint(); }, nullptr),
      style (s), start (deg (startDeg)), end (deg (endDeg)), posFrom (std::move (pf)), valueFrom (std::move (vf)), steps (st)
{
    const auto range = param.getNormalisableRange();
    if (! posFrom)   posFrom   = [range] (double v) { return (double) range.convertTo0to1 ((float) v); };
    if (! valueFrom) valueFrom = [range] (double p01) { return (double) range.convertFrom0to1 ((float) juce::jlimit (0.0, 1.0, p01)); };
    attachment.sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
}

double Knob::shownPos() const
{
    if (isLinked && isLinked() && linkedValue) return juce::jlimit (0.0, 1.0, posFrom (linkedValue()));
    return juce::jlimit (0.0, 1.0, posFrom (value));
}

void Knob::paintLogical (juce::Graphics& g)
{
    const double pos = shownPos();
    if (style == KnobStyle::Fader)
    {
        // suwak pionowy jak na zdjęciu: wąska szczelina w panelu i ciemna nasadka-pastylka z wartością
        const auto r = local();
        const float capH = 17.0f, capW = juce::jmin (r.getWidth(), 48.0f);
        const R slot (r.getCentreX() - 3.0f, r.getY() + 2.0f, 6.0f, r.getHeight() - 4.0f);
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.fillRoundedRectangle (slot.translated (0.0f, 0.8f), 3.0f);
        g.setColour (juce::Colour (0xff030304));
        g.fillRoundedRectangle (slot, 3.0f);
        juce::ColourGradient in (juce::Colours::black, 0.0f, slot.getY(), juce::Colour (0xff1a1b1e), 0.0f, slot.getY() + 8.0f, false);
        g.setGradientFill (in);
        g.fillRoundedRectangle (slot.reduced (1.0f), 2.0f);
        const float y = r.getY() + (float) (1.0 - pos) * (r.getHeight() - capH);
        const R cap (r.getCentreX() - capW * 0.5f, y, capW, capH);
        drawButtonBody (g, cap, capH * 0.5f, dragging, isMouseOver());
        const double v = (isLinked && isLinked() && linkedValue) ? linkedValue() : value;
        g.setColour (juce::Colour (0xfff0ece4));
        g.setFont (Fonts::get().medium (11.0f));
        g.drawText (valueText ? valueText (v) : juce::String (v, 1), cap, juce::Justification::centred, false);
        return;
    }
    if (style == KnobStyle::FaderCap)
    {
        // suwak na mierniku ekranu: nasadka z wartością w dB
        const auto r = local();
        const float capH = 13.0f, capW = juce::jmin (r.getWidth(), 31.0f);
        const float y = r.getY() + (float) (1.0 - pos) * (r.getHeight() - capH);
        const double v = (isLinked && isLinked() && linkedValue) ? linkedValue() : value;
        juce::String t (std::abs (v), 2);
        if (v < -0.005) t = juce::String::fromUTF8 ("−") + t;
        else if (v > 0.005) t = "+" + t;
        drawFaderCap (g, R (r.getCentreX() - capW * 0.5f, y, capW, capH), t, isMouseOver() || dragging);
        return;
    }
    const auto c = local().getCentre();
    const float angle = start + (float) pos * (end - start);
    drawKnob (g, c, style, angle, start, angle, isMouseOver());

    // pierścień diod wskazujący nastawę: kolor od zielonego (mało) przez żółty do czerwonego (dużo)
    if (style != KnobStyle::ScreenGold && style != KnobStyle::ScreenBlue)
    {
        const float S = knobOuterRadius (style), rr = knobRingRadius (style);
        const bool big = style == KnobStyle::HeroGold || style == KnobStyle::HeroBlue || style == KnobStyle::Large;
        const int n = big ? 25 : 21;
        const float lr = (S * 1.06f + rr) * 0.5f, dr = big ? 1.55f : 1.25f;
        const float step = 1.0f / (float) (n - 1);
        const float pp = (float) pos;
        for (int i = 0; i < n; ++i)
        {
            const float t = (float) i * step;
            bool lit;
            float c01;
            if (ledBipolar)
            {
                c01 = std::abs (t - 0.5f) * 2.0f;
                lit = std::abs (t - 0.5f) < step * 0.5f
                   || (pp >= 0.5f ? (t >= 0.5f && t <= pp + step * 0.5f) : (t <= 0.5f && t >= pp - step * 0.5f));
            }
            else
            {
                c01 = t;
                lit = pp > 0.002f && t <= pp + step * 0.5f;
            }
            const juce::Colour lc = juce::Colour::fromHSV (0.33f * (1.0f - c01), 0.88f, 0.80f + 0.20f * c01, 1.0f);
            const auto p = c.getPointOnCircumference (lr, start + t * (end - start));
            if (lit)
            {
                juce::ColourGradient glow (lc.withAlpha (0.45f + 0.25f * c01), p.x, p.y, lc.withAlpha (0.0f), p.x + dr * 3.2f, p.y, true);
                g.setGradientFill (glow);
                g.fillEllipse (R (p.x - dr * 3.2f, p.y - dr * 3.2f, dr * 6.4f, dr * 6.4f));
                juce::ColourGradient core (lc.interpolatedWith (juce::Colours::white, 0.55f), p.x - dr * 0.3f, p.y - dr * 0.3f, lc, p.x + dr, p.y + dr, true);
                g.setGradientFill (core);
            }
            else
                g.setColour (lc.withSaturation (0.55f).withBrightness (0.17f));
            g.fillEllipse (R (p.x - dr, p.y - dr, dr * 2.0f, dr * 2.0f));
        }
    }
    if (caption.isNotEmpty())
        drawSpaced (g, caption, Fonts::get().regular (8.6f), 0.08f, R (0.0f, c.y + knobRingRadius (style) + 1.5f, local().getWidth(), 10.0f),
                    juce::Justification::centred, col::label);
}

bool Knob::hitTest (int x, int y)
{
    if (style == KnobStyle::FaderCap || style == KnobStyle::Fader) return true;
    const auto p = toLogical ({ (float) x, (float) y });
    return p.getDistanceFrom (local().getCentre()) <= knobOuterRadius (style) * 1.18f;
}

void Knob::setParamPlain (juce::RangedAudioParameter& p, double v, bool gesture)
{
    const float n = p.convertTo0to1 ((float) v);
    if (gesture) p.setValueNotifyingHost (n);
    else
    {
        p.beginChangeGesture();
        p.setValueNotifyingHost (n);
        p.endChangeGesture();
    }
}

void Knob::setFromPos (double pos, bool asGesturePart)
{
    pos = juce::jlimit (0.0, 1.0, pos);
    if (steps > 0) pos = std::round (pos * steps) / steps;
    const double shown = valueFrom (pos);
    if (isLinked && isLinked() && linkedTarget && linkedTargetFromShown)
    {
        setParamPlain (*linkedTarget, linkedTargetFromShown (shown), asGesturePart);
        repaint();
        return;
    }
    if (asGesturePart) attachment.setValueAsPartOfGesture ((float) shown);
    else attachment.setValueAsCompleteGesture ((float) shown);
}

void Knob::mouseDown (const juce::MouseEvent& e)
{
    proc.beginUndoableGesture();
    dragging = true;
    moved = false;
    dragStartPos = dragPos = shownPos();
    shiftMode = e.mods.isShiftDown() && shiftTarget != nullptr && isLinked && isLinked();
    if (shiftMode)
    {
        dragStartShift = shiftTarget->convertFrom0to1 (shiftTarget->getValue());
        shiftTarget->beginChangeGesture();
    }
    else if (isLinked && isLinked() && linkedTarget) linkedTarget->beginChangeGesture();
    else if (! e.mods.isAltDown()) attachment.beginGesture();
}

void Knob::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging || e.mods.isAltDown()) return;
    const float dy = (float) e.getDistanceFromDragStartY() / sy();
    const float dx = (float) e.getDistanceFromDragStartX() / sx();
    if (std::abs (dy) + std::abs (dx) > 2.0f) moved = true;
    const bool fine = e.mods.isCtrlDown() || e.mods.isCommandDown() || (e.mods.isShiftDown() && ! shiftMode);
    const double travel = style == KnobStyle::FaderCap ? (double) juce::jmax (20.0f, local().getHeight() - 13.0f)
                        : style == KnobStyle::Fader ? (double) juce::jmax (20.0f, local().getHeight() - 17.0f) : 220.0;
    const double sens = fine ? 1.0 / 900.0 : 1.0 / travel;
    const bool vertical = style == KnobStyle::FaderCap || style == KnobStyle::Fader;
    const double pos = dragStartPos + (double) (-dy + (vertical ? 0.0f : dx * 0.35f)) * sens;
    if (shiftMode)
    {
        // przesunięcie: zmiana o tyle dB, ile zmieniłaby się wartość gałki
        const double delta = valueFrom (juce::jlimit (0.0, 1.0, pos)) - valueFrom (dragStartPos);
        const auto r = shiftTarget->getNormalisableRange();
        const double v = juce::jlimit ((double) r.start, (double) r.end, dragStartShift + delta);
        shiftTarget->setValueNotifyingHost (shiftTarget->convertTo0to1 ((float) v));
        if (auto* parent = getParentComponent()) parent->repaint();
        return;
    }
    setFromPos (pos, true);
}

void Knob::mouseUp (const juce::MouseEvent& e)
{
    if (! dragging) return;
    dragging = false;
    if (e.mods.isAltDown() && ! moved)
    {
        mouseDoubleClick (e); // Alt + klik = wartość domyślna
    }
    else if (clickCycles && ! moved && steps > 0)
    {
        const double next = std::fmod (std::round (shownPos() * steps) + 1.0, steps + 1.0) / steps;
        setFromPos (next, true);
    }
    if (shiftMode) shiftTarget->endChangeGesture();
    else if (isLinked && isLinked() && linkedTarget) linkedTarget->endChangeGesture();
    else if (! e.mods.isAltDown()) attachment.endGesture();
    shiftMode = false;
    proc.endUndoableGesture();
}

void Knob::mouseDoubleClick (const juce::MouseEvent&)
{
    proc.beginUndoableGesture();
    if (isLinked && isLinked() && linkedTarget)
        setParamPlain (*linkedTarget, linkedTarget->convertFrom0to1 (linkedTarget->getDefaultValue()), false);
    else
        attachment.setValueAsCompleteGesture (param.convertFrom0to1 (param.getDefaultValue()));
    proc.endUndoableGesture();
    repaint();
}

void Knob::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    const float d = std::abs (w.deltaY) > 0.0f ? w.deltaY : w.deltaX;
    if (std::abs (d) <= 0.0f) return;
    proc.beginUndoableGesture();
    const double step = steps > 0 ? 1.0 / steps : 0.01;
    const double dir = d > 0.0f ? 1.0 : -1.0;
    setFromPos (shownPos() + dir * step * (w.isReversed ? -1.0 : 1.0), false);
    proc.endUndoableGesture();
}

// =============================================================================================
Lever::Lever (MateoClipperProAudioProcessor& p, const char* id, bool inv, float nr, float l)
    : proc (p), param (paramFor (p, id)),
      attachment (param, [this] (float v) { norm = param.convertTo0to1 (v); repaint(); }, nullptr),
      inverted (inv), nutR (nr), len (l)
{
    attachment.sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void Lever::paintLogical (juce::Graphics& g)
{
    const bool up = (norm >= 0.5f) != inverted;
    drawLever (g, local().getCentre(), nutR, up, len);
}

void Lever::mouseUp (const juce::MouseEvent& e)
{
    if (! local().contains (toLogical (e.position))) return;
    proc.beginUndoableGesture();
    attachment.setValueAsCompleteGesture (param.convertFrom0to1 (norm >= 0.5f ? 0.0f : 1.0f));
    proc.endUndoableGesture();
}

// =============================================================================================
LedToggle::LedToggle (MateoClipperProAudioProcessor& p, const char* id, juce::Colour c, juce::String label, bool click,
                      bool inv, float ledRadius, float fh)
    : proc (p), param (paramFor (p, id)),
      attachment (param, [this] (float v) { norm = param.convertTo0to1 (v); repaint(); }, nullptr),
      colour (c), text (std::move (label)), clickable (click), inverted (inv), ledR (ledRadius), fontH (fh)
{
    attachment.sendInitialUpdate();
    if (clickable) setMouseCursor (juce::MouseCursor::PointingHandCursor);
    else setInterceptsMouseClicks (false, false);
}

void LedToggle::paintLogical (juce::Graphics& g)
{
    const bool on = (norm >= 0.5f) != inverted;
    const auto r = local().reduced (kPad);  // margines na poświatę diody
    if (text.isEmpty())
    {
        drawLed (g, r.getCentre(), ledR, colour, on);
        return;
    }
    const P c (r.getX() + ledR * 2.5f, r.getCentreY());
    drawLed (g, c, ledR, colour, on);
    drawSpaced (g, text, Fonts::get().regular (fontH + 0.6f), 0.04f, r.withTrimmedLeft (ledR * 4.6f), juce::Justification::centredLeft, col::text);
}

void LedToggle::mouseUp (const juce::MouseEvent& e)
{
    if (! clickable || ! local().contains (toLogical (e.position))) return;
    proc.beginUndoableGesture();
    attachment.setValueAsCompleteGesture (param.convertFrom0to1 (norm >= 0.5f ? 0.0f : 1.0f));
    proc.endUndoableGesture();
}

// =============================================================================================
LedRadio::LedRadio (MateoClipperProAudioProcessor& p, const char* id, std::vector<Item> it, float fh, float lg)
    : proc (p), param (paramFor (p, id)),
      attachment (param, [this] (float v) { index = juce::roundToInt (v); repaint(); }, nullptr),
      items (std::move (it)), fontH (fh), gap (lg)
{
    attachment.sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void LedRadio::paintLogical (juce::Graphics& g)
{
    for (int i = 0; i < (int) items.size(); ++i)
    {
        const auto& it = items[(size_t) i];
        const P led = it.led.translated (kPad, kPad);
        drawLed (g, led, 4.0f, col::gold, i == index);
        drawSpaced (g, it.label, Fonts::get().regular (fontH + 0.4f), 0.03f,
                    R (led.x + gap, led.y - fontH * 0.7f, 120.0f, fontH * 1.4f), juce::Justification::centredLeft,
                    i == index ? col::text : col::text.withAlpha (0.85f));
    }
}

void LedRadio::mouseUp (const juce::MouseEvent& e)
{
    const auto pt = toLogical (e.position);
    int best = -1;
    float bestD = 1e9f;
    for (int i = 0; i < (int) items.size(); ++i)
    {
        const auto& it = items[(size_t) i];
        const P led = it.led.translated (kPad, kPad);
        const R hit (led.x - 8.0f, led.y - 9.0f, gap + 8.0f + 9.0f * (float) it.label.length(), 18.0f);
        if (hit.contains (pt))
        {
            const float d = pt.getDistanceFrom (led);
            if (d < bestD) { bestD = d; best = i; }
        }
    }
    if (best >= 0 && best != index)
    {
        proc.beginUndoableGesture();
        attachment.setValueAsCompleteGesture ((float) best);
        proc.endUndoableGesture();
    }
}

// =============================================================================================
Segmented::Segmented (MateoClipperProAudioProcessor& p, const char* id)
    : proc (p), param (paramFor (p, id)),
      attachment (param, [this] (float v) { index = juce::roundToInt (v); repaint(); }, nullptr)
{
    attachment.sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void Segmented::paintLogical (juce::Graphics& g)
{
    const auto r = local();
    drawInsetBox (g, r, 3.5f);
    g.setColour (col::hairline);
    g.drawRoundedRectangle (r.reduced (0.4f), 3.5f, 0.8f);
    const auto* choice = dynamic_cast<juce::AudioParameterChoice*> (&param);
    for (int i = 0; i < 2; ++i)
    {
        auto seg = r.withWidth (r.getWidth() * 0.5f).translated (r.getWidth() * 0.5f * (float) i, 0.0f).reduced (1.2f);
        if (i == index)
        {
            juce::ColourGradient gg (juce::Colour (0xff3a2e18), seg.getX(), seg.getY(), juce::Colour (0xff241d12), seg.getX(), seg.getBottom(), false);
            g.setGradientFill (gg);
            g.fillRoundedRectangle (seg, 2.5f);
        }
        const auto txt = choice ? choice->choices[i] : juce::String (i);
        drawSpaced (g, txt, Fonts::get().condSemi (11.0f), 0.06f, seg, juce::Justification::centred, i == index ? col::gold : col::text.withAlpha (0.88f));
    }
    g.setColour (col::hairline);
    g.drawLine (r.getCentreX(), r.getY() + 2.0f, r.getCentreX(), r.getBottom() - 2.0f, 0.8f);
}

void Segmented::mouseUp (const juce::MouseEvent& e)
{
    const auto pt = toLogical (e.position);
    if (! local().contains (pt)) return;
    const int i = pt.x < local().getCentreX() ? 0 : 1;
    if (i != index)
    {
        proc.beginUndoableGesture();
        attachment.setValueAsCompleteGesture ((float) i);
        proc.endUndoableGesture();
    }
}

// =============================================================================================
OsDropdown::OsDropdown (MateoClipperProAudioProcessor& p, const char* id)
    : proc (p), param (paramFor (p, id)),
      attachment (param, [this] (float v) { index = juce::roundToInt (v); repaint(); }, nullptr)
{
    attachment.sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

juce::String OsDropdown::itemText (int level, double fs)
{
    static const char* names[] = { "HIGH", "PRISTINE", "EXTRA PRISTINE" };
    const int factor = (fs < 80000.0 ? 4 : 2) << juce::jlimit (0, 2, level);
    return juce::String (names[juce::jlimit (0, 2, level)]) + juce::String::fromUTF8 (" · ") + juce::String (factor) + juce::String::fromUTF8 ("×");
}

void OsDropdown::paintLogical (juce::Graphics& g)
{
    const auto r = local();
    drawInsetBox (g, r, 3.5f);
    g.setColour (col::hairline);
    g.drawRoundedRectangle (r.reduced (0.4f), 3.5f, 0.8f);
    const double fs = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    drawSpaced (g, itemText (index, fs), Fonts::get().condSemi (10.5f), 0.06f, r.withTrimmedLeft (8.0f), juce::Justification::centredLeft, col::gold);
    // strzałka
    const float cx = r.getRight() - 11.0f, cy = r.getCentreY();
    juce::Path chev;
    chev.startNewSubPath (cx - 3.2f, cy - 1.6f);
    chev.lineTo (cx, cy + 1.6f);
    chev.lineTo (cx + 3.2f, cy - 1.6f);
    g.setColour (col::gold);
    g.strokePath (chev, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void OsDropdown::mouseDown (const juce::MouseEvent&)
{
    juce::PopupMenu m;
    const double fs = proc.getSampleRate() > 0 ? proc.getSampleRate() : 48000.0;
    for (int i = 0; i < 3; ++i) m.addItem (i + 1, itemText (i, fs), true, i == index);
    juce::Component::SafePointer<OsDropdown> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()),
                     [safe] (int r) {
                         if (safe == nullptr || r <= 0) return;
                         safe->proc.beginUndoableGesture();
                         safe->attachment.setValueAsCompleteGesture ((float) (r - 1));
                         safe->proc.endUndoableGesture();
                     });
}

// =============================================================================================
void ValueBox::paintLogical (juce::Graphics& g)
{
    const auto r = local();
    drawInsetBox (g, r, 3.5f);
    drawValueText (g, r.translated (0.0f, 0.3f), current, colour, fontH);
}

void DynamicText::paintLogical (juce::Graphics& g)
{
    const auto r = local();
    g.setFont (Fonts::get().regular (fontH));
    g.setColour (colour);
    float y = r.getY();
    for (auto& l : lines)
    {
        g.drawText (l, R (r.getX(), y, r.getWidth(), fontH * 1.3f), just, false);
        y += fontH * 1.28f;
    }
}

// =============================================================================================
void HeaderButton::paintLogical (juce::Graphics& g)
{
    const auto r = local().reduced (0.5f);
    const bool hover = isMouseOver();
    const bool enabled = ! isEnabled || isEnabled();
    const bool active = isActive && isActive();
    // korpus przycisku (jak na zdjęciach: zaokrąglony, miękki cień, połysk krawędzi)
    drawButtonBody (g, r.reduced (1.0f), 5.5f, pressed, hover,
                    kind == Kind::Presets ? col::gold.withAlpha (hover ? 0.95f : 0.75f) : juce::Colour());

    const juce::Colour ink = active ? col::gold : col::text.withAlpha (enabled ? 0.92f : 0.35f);
    const auto c = r.getCentre();
    juce::PathStrokeType stroke (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
    g.setColour (ink);
    switch (kind)
    {
        case Kind::Prev:
        case Kind::Next:
        {
            const float d = kind == Kind::Prev ? 1.0f : -1.0f;
            juce::Path p;
            p.startNewSubPath (c.x + 2.0f * d, c.y - 4.5f);
            p.lineTo (c.x - 2.5f * d, c.y);
            p.lineTo (c.x + 2.0f * d, c.y + 4.5f);
            g.strokePath (p, stroke);
            break;
        }
        case Kind::Save:
        {
            const R b (c.x - 5.5f, c.y - 5.5f, 11.0f, 11.0f);
            g.drawRoundedRectangle (b, 1.2f, 1.3f);
            g.fillRect (R (b.getX() + 2.6f, b.getY() + 0.6f, 5.4f, 3.4f));
            g.drawRect (R (b.getX() + 2.6f, b.getBottom() - 4.6f, 5.8f, 3.6f), 1.0f);
            break;
        }
        case Kind::Undo:
        case Kind::Redo:
        {
            const float d = kind == Kind::Undo ? 1.0f : -1.0f;
            juce::Path p;
            p.startNewSubPath (c.x - 4.0f * d, c.y - 2.0f);
            p.lineTo (c.x + 1.5f * d, c.y - 2.0f);
            p.cubicTo (c.x + 6.0f * d, c.y - 2.0f, c.x + 6.0f * d, c.y + 5.0f, c.x + 1.0f * d, c.y + 5.0f);
            p.lineTo (c.x - 2.0f * d, c.y + 5.0f);
            g.strokePath (p, stroke);
            juce::Path a;
            a.startNewSubPath (c.x - 1.2f * d, c.y - 5.0f);
            a.lineTo (c.x - 4.2f * d, c.y - 2.0f);
            a.lineTo (c.x - 1.2f * d, c.y + 1.0f);
            g.strokePath (a, stroke);
            break;
        }
        case Kind::Text:
            drawSpaced (g, text, Fonts::get().semibold (13.0f), 0.02f, r, juce::Justification::centred,
                        active ? col::gold : col::textDim.brighter (0.25f).withAlpha (enabled ? 1.0f : 0.4f));
            break;
        case Kind::Loudness:
        {
            drawLed (g, { r.getX() + 15.0f, c.y }, 3.6f, col::gold, active);
            drawSpaced (g, text, Fonts::get().medium (12.0f), 0.03f, r.withTrimmedLeft (25.0f), juce::Justification::centredLeft, col::text);
            break;
        }
        case Kind::Presets:
        {
            drawSpaced (g, text, Fonts::get().semibold (13.0f), 0.04f, r.withTrimmedRight (14.0f), juce::Justification::centred, col::gold);
            juce::Path chev;
            chev.startNewSubPath (r.getRight() - 19.0f, c.y - 1.8f);
            chev.lineTo (r.getRight() - 15.5f, c.y + 1.8f);
            chev.lineTo (r.getRight() - 12.0f, c.y - 1.8f);
            g.setColour (col::gold);
            g.strokePath (chev, stroke);
            break;
        }
    }
}

void HeaderButton::mouseUp (const juce::MouseEvent& e)
{
    pressed = false;
    repaint();
    if (local().contains (toLogical (e.position)) && onClick && (! isEnabled || isEnabled())) onClick();
}

// =============================================================================================
void DomeButton::paintLogical (juce::Graphics& g)
{
    const auto r = local();
    const auto c = r.getCentre();
    const float outerR = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f;
    auto& hw = HwImages::get();
    const auto& img = dark ? hw.domeDark : hw.domeMetal;
    const float e = outerR * 1.25f / 1.08f, pr = pressed ? 0.7f : 0.0f;
    drawHwImage (g, img, img.getBounds(), R (c.x - e, c.y - e + pr, e * 2.0f, e * 2.0f));
    if (pressed)
    {
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.fillEllipse (R (c.x - outerR * 0.85f, c.y - outerR * 0.85f + pr, outerR * 1.7f, outerR * 1.7f));
    }
}

void DomeButton::mouseUp (const juce::MouseEvent& e)
{
    pressed = false;
    repaint();
    if (local().contains (toLogical (e.position)) && onClick) onClick();
}
} // namespace mateo::gui

// =============================================================================================
namespace mateo::gui
{
namespace
{
const juce::Colour kIcon (0xffd9d3c7);
}

CurveButton::CurveButton (MateoClipperProAudioProcessor& p, Kind k) : proc (p), kind (k)
{
    auto& s = p.apvts;
    switch (kind)
    {
        case Kind::BoxTone: modeParam = s.getParameter (ids::boxMode);       auxParam = s.getParameter (ids::boxOn);      break;
        case Kind::Clipper: modeParam = s.getParameter (ids::clipMode);      auxParam = s.getParameter (ids::clipFilter); break;
        case Kind::Gold:    modeParam = s.getParameter (ids::goldCharacter); auxParam = s.getParameter (ids::gold);       break;
    }
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    startTimerHz (30);
}

int CurveButton::mode() const { return juce::roundToInt (modeParam->convertFrom0to1 (modeParam->getValue())); }

bool CurveButton::lit() const
{
    const float aux = auxParam->convertFrom0to1 (auxParam->getValue());
    switch (kind)
    {
        case Kind::BoxTone: return aux >= 0.5f;   // BOX TONE włączony
        case Kind::Clipper: return mode() != 0;   // clipper pracuje
        case Kind::Gold:    return aux > 0.05f;   // GOLD > 0 %
    }
    return false;
}

void CurveButton::timerCallback()
{
    // odświeżanie przy zmianach z automatyki / innych kontrolek oraz wygaszanie błysku
    const int s = mode() * 4 + (lit() ? 1 : 0) + (auxParam->getValue() >= 0.5f ? 2 : 0);
    bool need = s != stamp;
    stamp = s;
    if (flash > 0.0f) { flash = juce::jmax (0.0f, flash - 0.12f); need = true; }
    if (need) repaint();
}

void CurveButton::mouseDown (const juce::MouseEvent&) { pressed = true; repaint(); }

void CurveButton::mouseUp (const juce::MouseEvent& e)
{
    pressed = false;
    const auto pt = toLogical (e.position);
    if (! buttonRect().contains (pt)) { repaint(); return; }
    proc.beginUndoableGesture();
    if (kind == Kind::Clipper && lpfRect().expanded (2.0f).contains (pt))
    {
        // narożnik LPF = FILTR CLIP
        auxParam->beginChangeGesture();
        auxParam->setValueNotifyingHost (auxParam->getValue() >= 0.5f ? 0.0f : 1.0f);
        auxParam->endChangeGesture();
    }
    else if (kind == Kind::BoxTone)
    {
        // WYŁ. → FLAT → CLASSIC → MODERN → WYŁ.
        const bool onNow = auxParam->getValue() >= 0.5f;
        auto setP = [] (juce::RangedAudioParameter* p, float v01) { p->beginChangeGesture(); p->setValueNotifyingHost (v01); p->endChangeGesture(); };
        if (! onNow) { setP (modeParam, modeParam->convertTo0to1 (0.0f)); setP (auxParam, 1.0f); }
        else if (mode() < 2) setP (modeParam, modeParam->convertTo0to1 ((float) (mode() + 1)));
        else setP (auxParam, 0.0f);
    }
    else
    {
        const int n = modeParam->getNumSteps();
        const int next = (mode() + 1) % juce::jmax (1, n);
        modeParam->beginChangeGesture();
        modeParam->setValueNotifyingHost (modeParam->convertTo0to1 ((float) next));
        modeParam->endChangeGesture();
    }
    proc.endUndoableGesture();
    flash = 1.0f;
    repaint();
}

void CurveButton::paintLogical (juce::Graphics& g)
{
    const auto b = buttonRect();
    const bool on = lit();
    const float rad = juce::jmin (7.0f, b.getHeight() * 0.16f);
    const float pr = pressed ? 0.8f : 0.0f;
    const auto body = b.translated (0.0f, pr);

    // cień i ciemna obwódka (przycisk osadzony w panelu)
    juce::Path outer;
    outer.addRoundedRectangle (b.expanded (1.6f), rad + 1.6f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.85f), pressed ? 3 : 7, { 0, pressed ? 1 : 3 }).drawForPath (g, outer);
    g.setColour (juce::Colour (0xff060607));
    g.fillPath (outer);

    // korpus: szary (wyłączony) albo ciepły złoty (włączony / naciśnięty)
    const float glow = juce::jlimit (0.0f, 1.0f, (on ? 1.0f : 0.0f) + 0.6f * flash + (pressed ? 0.35f : 0.0f));
    juce::Path face;
    face.addRoundedRectangle (body, rad);
    {
        const juce::Colour top = juce::Colour (0xff3d3e42).interpolatedWith (juce::Colour (0xff45403a), glow * 0.5f);
        const juce::Colour bot = juce::Colour (0xff26272b);
        juce::ColourGradient cg (pressed ? top.darker (0.15f) : top, body.getX(), body.getY(), bot, body.getX(), body.getBottom(), false);
        g.setGradientFill (cg);
        g.fillPath (face);
    }
    if (glow > 0.001f)
    {
        // złota poświata od góry, jak na zdjęciu GOLD
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (face);
        juce::ColourGradient lg (juce::Colour (0xffd8a654).withAlpha (0.55f * glow), body.getCentreX(), body.getY() - body.getHeight() * 0.02f,
                                 juce::Colour (0x00d8a654), body.getCentreX(), body.getY() + body.getHeight() * 0.95f, true);
        lg.addColour (0.40, juce::Colour (0xffb8863c).withAlpha (0.16f * glow));
        g.setGradientFill (lg);
        g.fillRect (body.withHeight (body.getHeight() * 1.2f).translated (0.0f, -body.getHeight() * 0.1f));
    }
    // połysk górnej krawędzi i ciemniejszy dół
    g.setColour (juce::Colours::white.withAlpha (pressed ? 0.05f : 0.16f));
    g.drawLine (body.getX() + rad, body.getY() + 0.8f, body.getRight() - rad, body.getY() + 0.8f, 0.9f);
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (face);
        juce::ColourGradient sh (juce::Colours::transparentBlack, 0.0f, body.getBottom() - 6.0f, juce::Colours::black.withAlpha (0.35f), 0.0f, body.getBottom(), false);
        g.setGradientFill (sh);
        g.fillRect (body);
    }
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.strokePath (face, juce::PathStrokeType (0.8f));

    // ikona charakterystyki (rysunek jak na zdjęciach)
    auto P = [&] (float x01, float y01) { return juce::Point<float> (body.getX() + x01 * body.getWidth(), body.getY() + y01 * body.getHeight()); };
    juce::Path icon;
    const int m = mode();
    if (kind == Kind::BoxTone)
    {
        if (m == 0)
        {
            // FLAT: pozioma kreska
            icon.startNewSubPath (P (0.24f, 0.50f));
            icon.lineTo (P (0.76f, 0.50f));
        }
        else
        {
            // CLASSIC: płasko i łagodny spadek góry; MODERN: płasko z drobnym falowaniem, podbicie i stromy spadek (jak na zdjęciu)
            const float y0 = m == 1 ? 0.36f : 0.27f;
            icon.startNewSubPath (P (0.24f, y0));
            const int N = 24;
            for (int i = 1; i <= N; ++i)
            {
                const float t = (float) i / N;
                const float x = 0.24f + t * (m == 1 ? 0.34f : 0.36f);
                const float wob = m == 2 ? 0.010f * std::sin (t * 17.0f) * (0.4f + 0.6f * t) : 0.0f;
                icon.lineTo (P (x, y0 + wob));
            }
            if (m == 1)
                icon.cubicTo (P (0.68f, 0.36f), P (0.73f, 0.44f), P (0.76f, 0.62f));
            else
            {
                icon.cubicTo (P (0.63f, 0.25f), P (0.66f, 0.24f), P (0.69f, 0.27f));
                icon.cubicTo (P (0.73f, 0.31f), P (0.75f, 0.50f), P (0.755f, 0.79f));
            }
        }
    }
    else if (kind == Kind::Clipper)
    {
        icon.startNewSubPath (P (0.24f, 0.78f));
        if (m == 0) icon.lineTo (P (0.76f, 0.24f));
        else if (m == 1)
        {
            // CLASSIC: prosto w górę, kolano, poziomo
            icon.lineTo (P (0.50f, 0.42f));
            icon.cubicTo (P (0.58f, 0.30f), P (0.64f, 0.26f), P (0.76f, 0.26f));
        }
        else if (m == 2)
        {
            // MODERN: łagodny łuk od dołu do poziomu (jak na zdjęciu)
            icon.cubicTo (P (0.36f, 0.58f), P (0.50f, 0.30f), P (0.76f, 0.26f));
        }
        else
        {
            // HARD: ostre załamanie
            icon.lineTo (P (0.58f, 0.26f));
            icon.lineTo (P (0.76f, 0.26f));
        }
    }
    else
    {
        // GOLD: dwie równoległe linie zakończone „stalówką”; MODERN ostro, CLASSIC zaokrąglona
        if (m == 1)
        {
            icon.startNewSubPath (P (0.30f, 0.78f));
            icon.lineTo (P (0.58f, 0.30f));
            icon.quadraticTo (P (0.62f, 0.24f), P (0.72f, 0.23f));
            icon.startNewSubPath (P (0.42f, 0.78f));
            icon.lineTo (P (0.72f, 0.23f));
        }
        else
        {
            icon.startNewSubPath (P (0.30f, 0.78f));
            icon.lineTo (P (0.55f, 0.34f));
            icon.quadraticTo (P (0.64f, 0.14f), P (0.72f, 0.27f));
            icon.startNewSubPath (P (0.42f, 0.78f));
            icon.lineTo (P (0.72f, 0.27f));
        }
    }
    const juce::Colour ink = (kind == Kind::BoxTone && auxParam->getValue() < 0.5f) ? juce::Colour (0xff8a8780) : juce::Colour (0xffd8d2c6);
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.strokePath (icon, juce::PathStrokeType (1.9f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), juce::AffineTransform::translation (0.0f, 0.7f));
    g.setColour (ink);
    g.strokePath (icon, juce::PathStrokeType (1.35f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (kind == Kind::Clipper)
    {
        // narożnik LPF (wpuszczony kwadrat w lewym górnym rogu)
        const auto lr = lpfRect().translated (-1.5f, -1.5f + pr);
        g.setColour (juce::Colour (0xff1f1f21).withAlpha (0.9f));
        g.fillRoundedRectangle (lr, 3.0f);
        const bool lpf = auxParam->getValue() >= 0.5f;
        drawSpaced (g, "LPF", Fonts::get().medium (7.6f), 0.02f, lr, juce::Justification::centred,
                    lpf ? juce::Colour (0xffe6d3a6) : juce::Colour (0xff8a8a8d));
    }

    // nazwa trybu pod przyciskiem
    juce::String name;
    switch (kind)
    {
        case Kind::BoxTone: name = auxParam->getValue() < 0.5f ? juce::String::fromUTF8 ("Wył.")
                                                               : juce::StringArray { "Flat", "Classic", "Modern" }[juce::jlimit (0, 2, m)]; break;
        case Kind::Clipper: name = juce::StringArray { juce::String::fromUTF8 ("Wył."), "Classic", "Modern", "Hard" }[juce::jlimit (0, 3, m)]; break;
        case Kind::Gold:    name = juce::StringArray { "Classic", "Modern" }[juce::jlimit (0, 1, m)]; break;
    }
    drawSpaced (g, name, Fonts::get().semibold (13.5f), 0.0f, local().withTop (local().getBottom() - kLabelH + 2.0f),
                juce::Justification::centred, juce::Colour (0xfff2efe9));
}

// ---------------------------------------------------------------------------------------------
SmallRoundButton::SmallRoundButton (MateoClipperProAudioProcessor& p, const char* id, juce::String gl, juce::Colour lc)
    : proc (p), param (*p.apvts.getParameter (id)),
      attachment (param, [this] (float v) { on = v >= 0.5f; repaint(); }, nullptr), glyph (std::move (gl)), litColour (lc)
{
    attachment.sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void SmallRoundButton::paintLogical (juce::Graphics& g)
{
    const auto c = local().getCentre();
    const float r = juce::jmin (local().getWidth(), local().getHeight()) * 0.5f - 4.0f;
    if (on)
    {
        juce::ColourGradient glow (litColour.withAlpha (0.35f), c.x, c.y, litColour.withAlpha (0.0f), c.x + r + 4.0f, c.y, true);
        g.setGradientFill (glow);
        g.fillEllipse (juce::Rectangle<float> (c.x - r - 4.0f, c.y - r - 4.0f, (r + 4.0f) * 2.0f, (r + 4.0f) * 2.0f));
    }
    g.setColour (juce::Colours::black.withAlpha (0.75f));
    g.fillEllipse (juce::Rectangle<float> (c.x - r - 1.0f, c.y - r + 0.5f, r * 2 + 2.0f, r * 2 + 2.0f));
    const float pr = pressed ? 0.6f : 0.0f;
    juce::ColourGradient body (juce::Colour (pressed ? 0xff26272a : 0xff3a3b3f), c.x - r * 0.4f, c.y - r * 0.8f + pr,
                               juce::Colour (0xff141416), c.x + r * 0.3f, c.y + r + pr, true);
    g.setGradientFill (body);
    g.fillEllipse (juce::Rectangle<float> (c.x - r, c.y - r + pr, r * 2, r * 2));
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawEllipse (juce::Rectangle<float> (c.x - r + 0.6f, c.y - r + 0.6f + pr, r * 2 - 1.2f, r * 2 - 1.2f), 0.6f);
    g.setColour (juce::Colours::black);
    g.drawEllipse (juce::Rectangle<float> (c.x - r, c.y - r + pr, r * 2, r * 2), 0.7f);
    const auto tr = juce::Rectangle<float> (c.x - r, c.y - r + pr, r * 2, r * 2);
    if (glyph == "link")
    {
        // ikona ogniw łańcucha (POWIĄŻ)
        const juce::Colour ic = on ? litColour.interpolatedWith (juce::Colours::white, 0.3f) : juce::Colour (0xffe8e4dc);
        juce::Graphics::ScopedSaveState ss (g);
        g.addTransform (juce::AffineTransform::rotation (-0.785f, c.x, c.y + pr));
        const float lw = r * 0.62f, lh = r * 0.36f;
        for (float dx : { -lw * 0.42f, lw * 0.42f })
        {
            const juce::Rectangle<float> link (c.x + dx - lw * 0.5f, c.y + pr - lh * 0.5f, lw, lh);
            if (on) { g.setColour (litColour.withAlpha (0.4f)); g.drawRoundedRectangle (link, lh * 0.5f, 2.6f); }
            g.setColour (ic);
            g.drawRoundedRectangle (link, lh * 0.5f, 1.4f);
        }
        return;
    }
    if (on)
    {
        g.setColour (litColour.withAlpha (0.45f));
        g.setFont (Fonts::get().semibold (r * 1.15f));
        g.drawText (glyph, tr.translated (0.0f, 0.4f).expanded (0.5f), juce::Justification::centred, false);
    }
    g.setColour (on ? litColour.interpolatedWith (juce::Colours::white, 0.35f) : juce::Colour (0xffe8e4dc));
    g.setFont (Fonts::get().semibold (r * 1.1f));
    g.drawText (glyph, tr, juce::Justification::centred, false);
}

void SmallRoundButton::mouseUp (const juce::MouseEvent& e)
{
    pressed = false;
    repaint();
    if (! local().contains (toLogical (e.position))) return;
    proc.beginUndoableGesture();
    attachment.setValueAsCompleteGesture (on ? 0.0f : 1.0f);
    proc.endUndoableGesture();
}

// ---------------------------------------------------------------------------------------------
ParamRoundButton::ParamRoundButton (MateoClipperProAudioProcessor& p, const char* id)
    : proc (p), param (*p.apvts.getParameter (id)),
      attachment (param, [this] (float v) { on = v >= 0.5f; repaint(); }, nullptr)
{
    attachment.sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void ParamRoundButton::paintLogical (juce::Graphics& g)
{
    const auto c = local().getCentre();
    const float outerR = juce::jmin (local().getWidth(), local().getHeight()) * 0.5f;
    auto& hw = HwImages::get();
    const float e = outerR * 1.25f / 1.08f, pr = pressed ? 0.7f : 0.0f;
    drawHwImage (g, hw.domeDark, hw.domeDark.getBounds(), juce::Rectangle<float> (c.x - e, c.y - e + pr, e * 2.0f, e * 2.0f));
    if (pressed || on)
    {
        g.setColour (juce::Colours::black.withAlpha (pressed ? 0.22f : 0.12f));
        g.fillEllipse (juce::Rectangle<float> (c.x - outerR * 0.85f, c.y - outerR * 0.85f + pr, outerR * 1.7f, outerR * 1.7f));
    }
}

void ParamRoundButton::mouseUp (const juce::MouseEvent& e)
{
    pressed = false;
    repaint();
    if (! local().contains (toLogical (e.position))) return;
    attachment.setValueAsCompleteGesture (on ? 0.0f : 1.0f);  // obejście nie trafia do historii cofania
}
} // namespace mateo::gui
