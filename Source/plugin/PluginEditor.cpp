#include "PluginEditor.h"
#include "gui/Logo.h"

using namespace mateo;
using namespace mateo::gui;
using R = juce::Rectangle<float>;
using P = juce::Point<float>;

// =============================================================================================
PanelLookAndFeel::PanelLookAndFeel()
{
    setDefaultSansSerifTypeface (Fonts::get().defaultTypeface());
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff141518));
    setColour (juce::PopupMenu::textColourId, col::text);
    setColour (juce::PopupMenu::headerTextColourId, col::gold);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, col::gold.withAlpha (0.22f));
    setColour (juce::PopupMenu::highlightedTextColourId, col::text);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff141518));
    setColour (juce::TooltipWindow::textColourId, col::text);
}

juce::Font PanelLookAndFeel::getPopupMenuFont() { return Fonts::get().regular (11.0f * scale); }

void PanelLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (juce::Colour (0xff141518));
    g.setColour (col::hairline);
    g.drawRect (0, 0, w, h, 1);
}

void PanelLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h)
{
    g.setColour (juce::Colour (0xf0141518));
    g.fillRoundedRectangle (0.0f, 0.0f, (float) w, (float) h, 4.0f);
    g.setColour (col::gold.withAlpha (0.6f));
    g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1.0f, (float) h - 1.0f, 4.0f, 1.0f);
    g.setColour (col::text);
    g.setFont (Fonts::get().regular (10.0f * scale));
    g.drawFittedText (text, 8, 4, w - 16, h - 8, juce::Justification::centredLeft, 4);
}

juce::Rectangle<int> PanelLookAndFeel::getTooltipBounds (const juce::String& text, juce::Point<int> pos, juce::Rectangle<int> parent)
{
    const auto f = Fonts::get().regular (10.0f * scale);
    const int w = juce::jmin (420, (int) juce::GlyphArrangement::getStringWidth (f, text) + 20);
    const int lines = 1 + (int) (juce::GlyphArrangement::getStringWidth (f, text) / 400.0f);
    const int h = (int) (f.getHeight() * (float) lines + 10.0f);
    return juce::Rectangle<int> (pos.x + 12, pos.y + 16, w, h).constrainedWithin (parent);
}

// =============================================================================================
namespace
{
juce::String pl (const char* s) { return juce::String::fromUTF8 (s); }

juce::String dbStr (double v, int dec, bool plus)
{
    if (v <= -59.95) return pl ("−∞");
    juce::String s (std::abs (v), dec);
    const bool nz = std::abs (s.getDoubleValue()) > 0.0;
    if (v < 0.0 && nz) return pl ("−") + s;
    return (plus && v > 0.0 && nz ? "+" : "") + s;
}

R around (P c, float r) { return { c.x - r, c.y - r, r * 2.0f, r * 2.0f }; }
// pokrętła na ekranie: po lewej i po prawej stronie wykresu
P screenKnobPos (bool alchemy, bool wave)
{
    // GOLD przy lewej krawędzi wykresu, ALCHEMIA przy prawej (w każdym trybie ekranu)
    juce::ignoreUnused (wave);
    return alchemy ? P (1007.0f, 228.0f) : P (707.0f, 228.0f);
}
R knobRect (P c, KnobStyle s) { return around (c, knobRingRadius (s) + 9.0f); }
R leverRect (P c, float nutR, float) { return { c.x - nutR * 1.3f, c.y - nutR * 1.75f, nutR * 2.6f, nutR * 3.5f }; }

// gałki MIKS: skala dB (−∞, −24, −12, −6, 0) rozmieszczona jak na makiecie
const double kMixV[] = { -60.0, -24.0, -12.0, -6.0, 0.0 };
const double kMixP[] = { 0.0, 67.0 / 270.0, 0.5, 203.0 / 270.0, 1.0 };
double mixPosFromValue (double v)
{
    v = juce::jlimit (-60.0, 0.0, v);
    for (int i = 0; i < 4; ++i)
        if (v <= kMixV[i + 1]) return kMixP[i] + (v - kMixV[i]) / (kMixV[i + 1] - kMixV[i]) * (kMixP[i + 1] - kMixP[i]);
    return 1.0;
}
double mixValueFromPos (double p)
{
    p = juce::jlimit (0.0, 1.0, p);
    for (int i = 0; i < 4; ++i)
        if (p <= kMixP[i + 1]) return kMixV[i] + (p - kMixP[i]) / (kMixP[i + 1] - kMixP[i]) * (kMixV[i + 1] - kMixV[i]);
    return 0.0;
}
} // namespace

// =============================================================================================
MateoClipperProAudioProcessorEditor::MateoClipperProAudioProcessorEditor (MateoClipperProAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    auto& apvts = proc.apvts;
    auto prm = [&apvts] (const char* id) { return apvts.getParameter (id); };
    auto val = [&apvts] (const char* id) { return (double) apvts.getRawParameterValue (id)->load(); };

    // ---------------- nagłówek
    auto* bPrev = add<HeaderButton> (R (471, 66, 29, 29), HeaderButton::Kind::Prev);
    auto* bNext = add<HeaderButton> (R (503, 66, 29, 29), HeaderButton::Kind::Next);
    bPrev->onClick = [this] { proc.presets.step (-1); };
    bNext->onClick = [this] { proc.presets.step (+1); };
    bPrev->setTooltip (pl ("Poprzedni preset"));
    bNext->setTooltip (pl ("Następny preset"));
    auto* nameField = add<DynamicText> (R (544, 72, 168, 19), [this] {
        if (juce::Time::getMillisecondCounterHiRes() < noticeUntilMs) return juce::StringArray (notice);
        // gwiazdka = ustawienia zmienione względem wczytanego presetu
        return juce::StringArray (proc.apvts.state.getProperty (ids::state::presetName).toString() + (presetModified ? " *" : ""));
    }, 14.0f, col::text, juce::Justification::centredLeft);
    nameField->setTooltip (pl ("Bieżący preset (* = zmieniony). Kliknij PRESETY, aby wybrać lub zapisać."));
    texts.push_back (nameField);
    auto* bSave = add<HeaderButton> (R (717, 66, 29, 29), HeaderButton::Kind::Save);
    bSave->onClick = [this] { showSaveDialog(); };
    bSave->setTooltip (pl ("Zapisz bieżące ustawienia jako preset użytkownika"));
    auto* bUndo = add<HeaderButton> (R (760, 66, 30, 29), HeaderButton::Kind::Undo);
    auto* bRedo = add<HeaderButton> (R (793, 66, 30, 29), HeaderButton::Kind::Redo);
    bUndo->onClick = [this] { proc.undo(); };
    bRedo->onClick = [this] { proc.redo(); };
    bUndo->isEnabled = [this] { return proc.canUndo(); };
    bRedo->isEnabled = [this] { return proc.canRedo(); };
    bUndo->setTooltip (pl ("Cofnij zmianę"));
    bRedo->setTooltip (pl ("Ponów zmianę"));
    auto* bA = add<HeaderButton> (R (836, 66, 29, 29), HeaderButton::Kind::Text, "A");
    auto* bB = add<HeaderButton> (R (868, 66, 29, 29), HeaderButton::Kind::Text, "B");
    auto* bAB = add<HeaderButton> (R (900, 66, 38, 29), HeaderButton::Kind::Text, pl ("A→B"));
    bA->onClick = [this] { proc.selectAB (0); };
    bB->onClick = [this] { proc.selectAB (1); };
    bAB->onClick = [this] { proc.copyAToB(); };
    bA->isActive = [this] { return proc.isABSynced() || proc.getABActive() == 0; };
    bB->isActive = [this] { return ! proc.isABSynced() && proc.getABActive() == 1; };
    bA->setTooltip (pl ("Ustawienie A. Na starcie A i B są zsynchronizowane (zmiany idą na oba)."));
    bB->setTooltip (pl ("Ustawienie B. Pierwsze kliknięcie rozdziela A i B – od tej chwili edytujesz je niezależnie."));
    bAB->setTooltip (pl ("Kopiuj A do B"));
    auto* bLoud = add<HeaderButton> (R (950, 65, 150, 31), HeaderButton::Kind::Loudness, pl ("WYRÓWNAJ GŁOŚNOŚĆ"));
    bLoud->onClick = [this] { proc.setLoudnessMatch (! proc.getLoudnessMatch()); };
    bLoud->isActive = [this] { return proc.getLoudnessMatch(); };
    bLoud->setTooltip (pl ("Tylko odsłuch: wyjście grane z głośnością (LUFS 3 s) surowego wejścia, żeby porównywać brzmienie, a nie głośność. "
                           "Mierniki pokazują wyjście bez korekty. Przy eksporcie (render offline) zawsze wyłączone."));
    loudButton = bLoud;
    auto* bPresets = add<HeaderButton> (R (1108, 64, 84, 33), HeaderButton::Kind::Presets, "PRESETY");
    bPresets->onClick = [this, bPresets] { showPresetMenu (bPresets); };
    bPresets->setTooltip (pl ("Przeglądarka presetów: fabryczne i użytkownika, zapis, folder"));
    for (auto* b : { bPrev, bNext, bSave, bUndo, bRedo, bA, bB, bAB, bLoud, bPresets }) headerButtons.push_back (b);

    // ---------------- wskaźniki
    vuGr = add<VuMeter> (R (92, 133, 197, 117), VuMeter::Type::Reduction);
    vuOut = add<VuMeter> (R (333, 133, 197, 117), VuMeter::Type::Output);
    vuZero = add<ZeroScrew> (R (422, 267, 18, 18));
    vuZero->onClick = [this] {
        static const double refs[] = { -20.0, -18.0, -14.0, -12.0 };
        const double cur = (double) proc.apvts.state.getProperty (ids::state::vuReference, ids::kDefaultVuReference);
        int idx = 0;
        for (int i = 0; i < 4; ++i) if (std::abs (refs[i] - cur) < 0.01) idx = i;
        proc.apvts.state.setProperty (ids::state::vuReference, refs[(idx + 1) % 4], nullptr);
        vuZero->setTooltip (pl ("Śruba zera: 0 VU = ") + dbStr (refs[(idx + 1) % 4], 0, false) + pl (" dBFS (RMS sinusa). Kliknij, aby zmienić."));
    };
    vuZero->setTooltip (pl ("Śruba zera: 0 VU = ") + dbStr ((double) proc.apvts.state.getProperty (ids::state::vuReference, ids::kDefaultVuReference), 0, false)
                        + pl (" dBFS (RMS sinusa). Kliknij, aby zmienić."));
    screen = add<AnalysisScreen> (R (562, 119, 569, 186), proc);
    // suwaki na miernikach ekranu (jak na zdjęciach): WEJŚCIE TRIM na lewym, WYJŚCIE TRIM na prawym; ±12 dB na wysokości miernika
    {
        auto linkedT = [val] { return val (ids::trimLink) >= 0.5; };
        auto* fIn = add<Knob> (R (594, 153, 31, 124), proc, ids::inTrim, KnobStyle::FaderCap, 0.0f, 0.0f);
        fIn->isLinked = linkedT;
        fIn->shiftTarget = prm (ids::trimOffset);
        fIn->setTooltip (pl ("WEJŚCIE TRIM (suwak): ±12 dB, dwuklik = 0"));
        auto* fOut = add<Knob> (R (1072, 153, 31, 124), proc, ids::outTrim, KnobStyle::FaderCap, 0.0f, 0.0f);
        fOut->isLinked = linkedT;
        fOut->linkedValue = [val] { return juce::jlimit (-12.0, 12.0, -val (ids::inTrim) + val (ids::trimOffset)); };
        fOut->linkedTarget = prm (ids::trimOffset);
        fOut->linkedTargetFromShown = [val] (double shown) { return juce::jlimit (-12.0, 12.0, shown + val (ids::inTrim)); };
        fOut->shiftTarget = prm (ids::trimOffset);
        fOut->setTooltip (pl ("WYJŚCIE TRIM (suwak): ±12 dB, dwuklik = 0"));
        knobs.push_back (fIn);
        knobs.push_back (fOut);
    }
    // pokrętła GOLD i ALCHEMIA na ekranie głównym (jak na zdjęciu); te same parametry co duże gałki
    screenGoldIdx = rects.size();
    auto* sg = add<Knob> (around (screenKnobPos (false, false), 30.0f), proc, ids::gold, KnobStyle::ScreenGold, -135.0f, 135.0f);
    sg->caption = "GOLD";
    sg->setTooltip (pl ("GOLD (to samo co duża gałka)"));
    screenAlchIdx = rects.size();
    auto* sa = add<Knob> (around (screenKnobPos (true, false), 30.0f), proc, ids::alchemy, KnobStyle::ScreenBlue, -135.0f, 135.0f);
    sa->caption = "ALCHEMIA";
    sa->setTooltip (pl ("ALCHEMIA (to samo co duża gałka)"));
    knobs.push_back (sg);
    knobs.push_back (sa);
    screen->onResetRequest = [this] (int mode) {
        if (mode == 5 || mode == 8) proc.getEngine().requestLoudnessReset();  // zintegrowana LUFS i maks. true peak
        if (mode == 8 || mode == 0)
        {
            outSampleMax = -120.0f;
            for (int c = 0; c < 2; ++c) inHoldCh[c] = outHoldCh[c] = -120.0f;
        }
    };
    screen->onToggleZoom = [this] (bool left) {
        const auto* key = left ? ids::state::meterZoomIn : ids::state::meterZoomOut;
        proc.apvts.state.setProperty (key, ! (bool) proc.apvts.state.getProperty (key, false), nullptr);
    };
    // ---------------- PRAWA KOLUMNA (jak na zdjęciu): Bypass, BOX TONE, CLIPPER, GOLD, Zegar Clip
    {
        auto* byp = add<HeaderButton> (R (1168, 124, 94, 26), HeaderButton::Kind::Text, "Bypass");
        byp->isActive = [val] { return val (ids::bypass) >= 0.5; };
        byp->onClick = [prm] {
            auto* b = prm (ids::bypass);
            b->beginChangeGesture();
            b->setValueNotifyingHost (b->getValue() >= 0.5f ? 0.0f : 1.0f);
            b->endChangeGesture();
        };
        byp->setTooltip (pl ("Bypass (obejście hosta): bez trzasków, wyjście bit w bit równe wejściu"));
        headerButtons.push_back (byp);
    }
    add<CurveButton> (R (1167, 180, 96, 68), proc, CurveButton::Kind::BoxTone)
        ->setTooltip (pl ("BOX TONE: kliknij = WYŁ. → FLAT → CLASSIC → MODERN. Świeci, gdy włączony."));
    add<CurveButton> (R (1167, 276, 96, 68), proc, CurveButton::Kind::Clipper)
        ->setTooltip (pl ("CLIPPER: kliknij = WYŁ. → CLASSIC → MODERN → HARD. Narożnik LPF = FILTR CLIP."));
    add<CurveButton> (R (1167, 372, 96, 68), proc, CurveButton::Kind::Gold)
        ->setTooltip (pl ("GOLD: kliknij = CLASSIC / MODERN. Świeci, gdy GOLD > 0 %."));
    clock = add<ClipClockDisplay> (R (1142, 470, 146, 52));
    auto* reset = add<DomeButton> (R (1203, 530, 24, 24));
    reset->onClick = [this] { proc.getEngine().requestClipClockReset(); };
    reset->setTooltip (pl ("RESET Zegara Clip"));

    // ---------------- DOSTROJENIE
    auto linkedTrim = [val] { return val (ids::trimLink) >= 0.5; };
    auto* kIn = add<Knob> (knobRect ({ 127, 387 }, KnobStyle::Medium), proc, ids::inTrim, KnobStyle::Medium, -135.0f, 135.0f);
    kIn->isLinked = linkedTrim;
    kIn->shiftTarget = prm (ids::trimOffset);
    kIn->setTooltip (pl ("Trim wejścia ±12 dB. Przy POŁĄCZ TRIM: Shift + gałka zmienia przesunięcie."));
    auto* kOut = add<Knob> (knobRect ({ 213, 387 }, KnobStyle::Medium), proc, ids::outTrim, KnobStyle::Medium, -135.0f, 135.0f);
    kIn->ledBipolar = kOut->ledBipolar = true;
    kOut->isLinked = linkedTrim;
    kOut->linkedValue = [val] { return juce::jlimit (-12.0, 12.0, -val (ids::inTrim) + val (ids::trimOffset)); };
    kOut->linkedTarget = prm (ids::trimOffset);
    kOut->linkedTargetFromShown = [val] (double shown) { return juce::jlimit (-12.0, 12.0, shown + val (ids::inTrim)); };
    kOut->shiftTarget = prm (ids::trimOffset);
    kOut->setTooltip (pl ("Trim wyjścia ±12 dB (na samym końcu). Przy POŁĄCZ TRIM pokazuje wartość wyliczoną."));
    knobs.push_back (kIn);
    knobs.push_back (kOut);
    boxes.push_back (add<ValueBox> (R (99, 451, 54, 19), [val] { return dbStr (val (ids::inTrim), 1, true) + " dB"; }, col::gold, 13.5f));
    boxes.push_back (add<ValueBox> (R (187, 451, 54, 19), [val] {
        const double o = val (ids::trimLink) >= 0.5 ? juce::jlimit (-12.0, 12.0, -val (ids::inTrim) + val (ids::trimOffset)) : val (ids::outTrim);
        return dbStr (o, 1, true) + " dB"; }, col::gold, 13.5f));
    add<Lever> (leverRect ({ 130, 519 }, 15.5f, 23.0f), proc, ids::trimLink, false, 15.5f, 23.0f)->setTooltip (pl ("POŁĄCZ TRIM: +1 dB na wejściu = −1 dB na wyjściu"));
    add<LedToggle> (R (151, 501, 90, 17).expanded (10.0f), proc, ids::trimLink, col::gold, pl ("POŁĄCZ TRIM"), true);
    auto* trimCaption = add<DynamicText> (R (156, 516, 110, 24), [val] {
        return juce::StringArray (pl ("przesunięcie ") + dbStr (val (ids::trimOffset), 1, true) + " dB", pl ("Shift + gałka: zmiana"));
    }, 8.8f, col::textDim, juce::Justification::centredLeft);
    trimCaption->onDoubleClick = [prm] { auto* o = prm (ids::trimOffset); o->beginChangeGesture(); o->setValueNotifyingHost (o->getDefaultValue()); o->endChangeGesture(); };
    trimCaption->setTooltip (pl ("Dwuklik: reset przesunięcia do 0.0 dB"));
    texts.push_back (trimCaption);

    // ---------------- CLIPPER
    auto* kCeil = add<Knob> (knobRect ({ 371, 397 }, KnobStyle::Large), proc, ids::ceiling, KnobStyle::Large, -135.0f, 135.0f,
                             [] (double v) { return -v / 24.0; }, [] (double p01) { return -24.0 * p01; });
    kCeil->setTooltip (pl ("SUFIT 0.0 … −24 dBFS. Dwuklik lub Alt + klik: 0.0 dBFS"));
    knobs.push_back (kCeil);
    boxes.push_back (add<ValueBox> (R (343, 462, 57, 19), [val] { return dbStr (val (ids::ceiling), 1, false) + " dBFS"; }, col::gold, 13.5f));
    add<Lever> (leverRect ({ 288, 517 }, 15.5f, 23.0f), proc, ids::clipFilter, false, 15.5f, 23.0f);
    add<LedToggle> (R (309, 495, 100, 17).expanded (10.0f), proc, ids::clipFilter, col::gold, pl ("FILTR CLIP / LPF"), true, false, 4.0f, 10.2f)
        ->setTooltip (pl ("Filtr dolnoprzepustowy na redukcji clippera: łagodniejsze obcinanie, mniej ostrych harmonicznych"));

    // ---------------- GOLD
    boxes.push_back (add<ValueBox> (R (520, 345, 55, 19), [this] { return dbStr (proc.getEngine().meters().goldGainDb.load(), 2, true) + " dB"; }, col::gold, 13.5f));
    auto* kGold = add<Knob> (knobRect ({ 547, 416 }, KnobStyle::HeroGold), proc, ids::gold, KnobStyle::HeroGold, -135.0f, 135.0f);
    kGold->setTooltip (pl ("GOLD: nieliniowe podbicie cichych partii (do 6 dB / 2.5 dB), wygasa do 0 dB przy suficie"));
    knobs.push_back (kGold);
    {
        auto* fala = add<HeaderButton> (R (592, 344, 50, 21), HeaderButton::Kind::Text, "FALA");
        fala->isActive = [this] { return (bool) proc.apvts.state.getProperty (ids::state::screenWave, false); };
        fala->onClick = [this] {
            auto& st = proc.apvts.state;
            st.setProperty (ids::state::screenWave, ! (bool) st.getProperty (ids::state::screenWave, false), nullptr);
        };
        fala->setTooltip (pl ("FALA: ekran pokazuje przebieg w czasie (wejście clippera i wyjście) zamiast krzywej transferu"));
        headerButtons.push_back (fala);
    }
    add<LedToggle> (R (538, 464, 18, 18).expanded (10.0f), proc, ids::goldUnity, col::gold, juce::String(), false);
    add<Lever> (leverRect ({ 547, 511 }, 15.5f, 23.0f), proc, ids::goldUnity, false, 15.5f, 23.0f)
        ->setTooltip (pl ("KOMP. UNITY: ścisza o przyrost wniesiony przez Gold – ta sama głośność, niższe szczyty"));

    // ---------------- ALCHEMIA
    boxes.push_back (add<ValueBox> (R (650, 345, 55, 19), [this] { return dbStr (-alchHold, 2, false) + " dB"; }, col::blue, 13.5f));
    auto* kAlch = add<Knob> (knobRect ({ 678, 416 }, KnobStyle::HeroBlue), proc, ids::alchemy, KnobStyle::HeroBlue, -135.0f, 135.0f);
    kAlch->setTooltip (pl ("ALCHEMIA: przy zbliżaniu się do sufitu tłumi środek i górę (do 1 dB / 2 dB)"));
    knobs.push_back (kAlch);
    add<LedToggle> (R (668, 465, 18, 18).expanded (10.0f), proc, ids::alchemyMode, col::blue, juce::String(), false);
    add<Lever> (leverRect ({ 677, 509 }, 15.5f, 23.0f), proc, ids::alchemyMode, false, 15.5f, 23.0f)
        ->setTooltip (pl ("TRYB 2.0 (góra) / 1.0 (dół)"));


    // ---------------- MIKS RÓWNOLEGŁY
    auto linkedMix = [val] { return val (ids::mixLink) >= 0.5; };
    auto dryEffDb = [val] {
        const double wet = val (ids::wet) <= -59.99 ? 0.0 : std::pow (10.0, val (ids::wet) / 20.0);
        const double d = juce::jlimit (0.0, 1.0, (1.0 - wet) * std::pow (10.0, val (ids::mixOffset) / 20.0));
        return d > 0.001 ? juce::jmax (-60.0, 20.0 * std::log10 (d)) : -60.0;
    };
    // duża gałka MIKS RÓWNOLEGŁY 0–100 % (SUCHY / MOKRY)
    auto* kMix = add<Knob> (knobRect ({ 835, 390 }, KnobStyle::Large), proc, ids::mix, KnobStyle::Large, -135.0f, 135.0f);
    kMix->setTooltip (pl ("MIKS RÓWNOLEGŁY 0–100 %: przenikanie wejścia (0 %) i wyniku sekcji SUCHY/MOKRY (100 %). Dwuklik = 100 %."));
    knobs.push_back (kMix);
    // przycisk POWIĄŻ (ogniwa) między podpisami suwaków
    add<SmallRoundButton> (around ({ 835, 452 }, 15.0f), proc, ids::mixLink, "link", col::gold)
        ->setTooltip (pl ("POWIĄŻ: klasyczny miks suchy/mokry z przesunięciem (Shift + suwak MOKRY = przesunięcie)"));
    // suwaki SUCHY / MOKRY (−∞…0 dB) z wartością na nasadce
    auto faderText = [] (double v) { return v <= -59.95 ? pl ("−INF") : dbStr (v, 1, false) + " dB"; };
    auto* kDry = add<Knob> (R (758, 463, 50, 92), proc, ids::dry, KnobStyle::Fader, 0.0f, 0.0f, mixPosFromValue, mixValueFromPos);
    kDry->valueText = faderText;
    kDry->isLinked = linkedMix;
    kDry->linkedValue = dryEffDb;
    kDry->linkedTarget = prm (ids::mixOffset);
    kDry->linkedTargetFromShown = [val] (double shownDb) {
        const double wet = val (ids::wet) <= -59.99 ? 0.0 : std::pow (10.0, val (ids::wet) / 20.0);
        const double rest = 1.0 - wet;
        if (rest <= 1.0e-4 || shownDb <= -59.99) return -12.0;
        return juce::jlimit (-12.0, 12.0, shownDb - 20.0 * std::log10 (rest));
    };
    kDry->setTooltip (pl ("SUCHY (−∞…0 dB), bez oversamplingu. Przy POWIĄŻ zmienia przesunięcie suchego. Dwuklik = −∞."));
    auto* kWet = add<Knob> (R (862, 463, 50, 92), proc, ids::wet, KnobStyle::Fader, 0.0f, 0.0f, mixPosFromValue, mixValueFromPos);
    kWet->valueText = faderText;
    kWet->isLinked = linkedMix;
    kWet->shiftTarget = prm (ids::mixOffset);
    kWet->setTooltip (pl ("MOKRY (−∞…0 dB). Przy POWIĄŻ steruje proporcją suchy/mokry. Dwuklik = 0 dB."));
    knobs.push_back (kDry);
    knobs.push_back (kWet);
    // małe przyciski M / Δ / M pod suwakami
    add<SmallRoundButton> (around ({ 783, 569 }, 14.0f), proc, ids::dryMute, "M", col::gold)->setTooltip (pl ("M: wycisz tor SUCHY"));
    add<SmallRoundButton> (around ({ 835, 569 }, 14.0f), proc, ids::delta, pl ("Δ"), col::gold)->setTooltip (pl ("Δ: DELTA – odsłuch różnicy przetworzony − wejściowy"));
    add<SmallRoundButton> (around ({ 887, 569 }, 14.0f), proc, ids::wetMute, "M", col::gold)->setTooltip (pl ("M: wycisz tor MOKRY"));

    // ---------------- STEREO + OVERSAMPLING
    add<LedRadio> (R (938, 346, 170, 20).expanded (10.0f), proc, ids::stereoMode,
                   std::vector<LedRadio::Item> { { pl ("POŁĄCZONY"), { 10, 10 } }, { "L / P", { 85, 10 } }, { "M / S", { 134, 10 } } }, 10.0f, 9.0f);
    add<OsDropdown> (R (986, 402, 116, 20), proc, ids::osLive);
    add<OsDropdown> (R (986, 429, 116, 20), proc, ids::osRender);
    add<Segmented> (R (984, 456, 118, 20), proc, ids::osPhase);
    add<LedToggle> (R (938, 482, 118, 17).expanded (10.0f), proc, ids::antiOvershoot, col::blue, pl ("ANTI-OVERSHOOT"), true)
        ->setTooltip (pl ("Po downsamplingu szczyty (także międzypróbkowe) nie wychodzą ponad sufit"));
    texts.push_back (add<DynamicText> (R (943, 499, 160, 12), [this] {
        return juce::StringArray (proc.getSampleRate() >= 80000.0 ? pl ("poziomy dla 88.2 kHz i wyżej") : pl ("poziomy dla 44.1 / 48 kHz")); },
        8.8f, col::textDim, juce::Justification::centred));

    tooltips = std::make_unique<juce::TooltipWindow> (this, 700);
    tooltips->setLookAndFeel (&lnf);

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) kW / (double) kH);
    setResizeLimits (1020, 480, 2720, 1280);
    setSize (kDefaultW, kDefaultH);
    updateReadouts();
    startTimerHz (30);
}

MateoClipperProAudioProcessorEditor::~MateoClipperProAudioProcessorEditor()
{
    stopTimer();
    if (tooltips) tooltips->setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void MateoClipperProAudioProcessorEditor::showNotice (const juce::String& t)
{
    notice = t;
    noticeUntilMs = juce::Time::getMillisecondCounterHiRes() + 2500.0;
    for (auto* x : texts) x->update();
}

// =============================================================================================
void MateoClipperProAudioProcessorEditor::resized()
{
    scale = (float) getWidth() / kW;
    lnf.scale = scale;
    for (size_t i = 0; i < comps.size(); ++i) comps[i]->setLogicalBounds (rects[i], scale);
    if (screen) screen->layoutChildren (scale);

    background = juce::Image (juce::Image::RGB, juce::jmax (1, getWidth()), juce::jmax (1, getHeight()), false);
    juce::Graphics g (background);
    g.addTransform (juce::AffineTransform::scale (scale));
    paintStatic (g);
}

void MateoClipperProAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (background.isValid()) g.drawImageAt (background, 0, 0);
}

void MateoClipperProAudioProcessorEditor::paintStatic (juce::Graphics& g)
{
    auto& F = Fonts::get();
    auto ctext = [&g] (const juce::String& s, float cx, float cy, juce::Font f, juce::Colour c, float kern = 0.06f, float w = 160.0f) {
        drawSpaced (g, s, f, kern, R (cx - w * 0.5f, cy - f.getHeight() * 0.62f, w, f.getHeight() * 1.24f), juce::Justification::centred, c);
    };
    auto ltext = [&g] (const juce::String& s, float x, float cy, juce::Font f, juce::Colour c, float kern = 0.06f) {
        drawSpaced (g, s, f, kern, R (x, cy - f.getHeight() * 0.62f, 300.0f, f.getHeight() * 1.24f), juce::Justification::centredLeft, c);
    };
    const auto sectionFont = F.semibold (16.0f);
    const auto labelFont = F.regular (11.4f);
    const auto boldFont = F.regular (11.8f);
    const auto capFont = F.regular (8.8f);

    // tło za panelem i szyny rackowe z otworami
    g.fillAll (col::outer);
    for (float rx : { 9.0f, 1319.0f })
    {
        juce::ColourGradient rail (juce::Colour (0xff1e2024), rx, 0.0f, juce::Colour (0xff121316), rx + 32.0f, 0.0f, false);
        g.setGradientFill (rail);
        g.fillRect (R (rx, 0.0f, 32.0f, kH));
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawRect (R (rx, -1.0f, 32.0f, kH + 2.0f), 0.8f);
        for (float y = 12.0f; y < kH; y += 46.0f)
        {
            g.setColour (juce::Colour (0xff020203));
            g.fillRect (R (rx + 10.0f, y, 12.0f, 12.0f));
            g.setColour (juce::Colours::white.withAlpha (0.05f));
            g.drawLine (rx + 10.0f, y + 12.5f, rx + 22.0f, y + 12.5f, 0.6f);
        }
    }

    // panel główny: szczotkowane anodowane aluminium
    const R panel (47.0f, 40.0f, 1266.0f, 558.0f);
    juce::Path panelPath;
    panelPath.addRoundedRectangle (panel, 6.0f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.85f), 18, { 0, 6 }).drawForPath (g, panelPath);
    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (panelPath);
        const float s = scale;
        auto tex = makeBrushedTexture (juce::roundToInt (panel.getWidth() * s), juce::roundToInt (panel.getHeight() * s), col::panelTop, col::panelBottom, 1360, true);
        g.drawImage (tex, panel, juce::RectanglePlacement::stretchToFit);
    }
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawLine (panel.getX() + 6.0f, panel.getY() + 0.8f, panel.getRight() - 6.0f, panel.getY() + 0.8f, 0.9f);
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.strokePath (panelPath, juce::PathStrokeType (1.0f));

    // śruby panelu
    const float screwAngles[] = { 0.6f, 2.3f, 0.9f, 2.0f, 0.4f, 2.6f };
    int si = 0;
    for (float y : { 67.0f, 321.0f, 572.0f })
        for (float x : { 61.0f, 1298.0f })
            drawScrew (g, { x, y }, 8.0f, screwAngles[si++ % 6]);

    // nagłówek
    drawSpaced (g, "MATEO CLIPPER PRO", F.condBold (40.0f), 0.035f, R (76.0f, 52.0f, 420.0f, 40.0f), juce::Justification::centredLeft, col::text);
    drawSpaced (g, pl ("MASTERINGOWY CLIPPER HARMONICZNY I PROCESOR TRANZJENTÓW"), F.cond (11.6f), 0.105f, R (78.0f, 92.0f, 420.0f, 14.0f),
                juce::Justification::centredLeft, col::label.withAlpha (0.92f));
    auto groupFrame = [&g] (R r) {
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (r.translated (0.0f, 1.0f), 7.0f);
        g.setColour (juce::Colour (0xff0e0f12));
        g.fillRoundedRectangle (r, 7.0f);
        g.setColour (juce::Colour (0xff25272c));
        g.drawRoundedRectangle (r.reduced (0.4f), 7.0f, 0.8f);
    };
    groupFrame (R (466.0f, 62.0f, 286.0f, 37.0f));
    groupFrame (R (755.0f, 62.0f, 73.0f, 37.0f));
    groupFrame (R (831.0f, 62.0f, 112.0f, 37.0f));
    // logo MO + MATEO AUDIO
    MoLogo::draw (g, R (1219.0f, 59.0f, 52.0f, 28.0f), true);
    ctext ("MATEO AUDIO", 1245.0f, 98.5f, F.condSemi (8.8f), col::gold, 0.25f, 90.0f);

    // obudowy wskaźników VU
    for (float ox : { 0.0f, 241.0f })
    {
        const R frame (80.0f + ox, 120.0f, 222.0f, 182.0f);
        juce::Path fp;
        fp.addRoundedRectangle (frame, 11.0f);
        juce::DropShadow (juce::Colours::black.withAlpha (0.75f), 10, { 0, 3 }).drawForPath (g, fp);
        juce::ColourGradient fg (juce::Colour (0xff202227), 0.0f, frame.getY(), juce::Colour (0xff131417), 0.0f, frame.getBottom(), false);
        g.setGradientFill (fg);
        g.fillPath (fp);
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.drawLine (frame.getX() + 10.0f, frame.getY() + 0.8f, frame.getRight() - 10.0f, frame.getY() + 0.8f, 0.8f);
        g.setColour (juce::Colours::black);
        g.strokePath (fp, juce::PathStrokeType (1.0f));
        // wnęka tarczy
        auto face = VuMeter::facePathFor (197.0f, 117.0f);
        face.applyTransform (juce::AffineTransform::translation (92.0f + ox, 133.0f));
        juce::DropShadow (juce::Colours::black, 6, { 0, -1 }).drawForPath (g, face);
        // podświetlenie tarczy: ciepła poświata wychodząca spod szyby na obudowę
        juce::DropShadow (juce::Colour (0xffffc46a).withAlpha (0.42f), 18, { 0, 2 }).drawForPath (g, face);
        g.setColour (juce::Colour (0xff050506));
        g.strokePath (face, juce::PathStrokeType (3.0f));
        for (P sp : { P (90, 130), P (291, 130), P (90, 290), P (291, 290) })
            drawScrew (g, sp.translated (ox, 0.0f), 6.6f, ox > 0 ? 0.35f : 0.75f, true, true);
        // pionowa kratka z wkrętem zera (jak na zdjęciach)
        const R grille (177.0f + ox, 254.0f, 26.0f, 44.0f);
        g.setColour (juce::Colour (0xff09090b));
        g.fillRoundedRectangle (grille, 2.0f);
        for (int i = 0; i < 5; ++i)
        {
            const float x = grille.getX() + 4.0f + 4.5f * (float) i;
            g.setColour (juce::Colour (0xff2b2d32));
            g.drawLine (x + 0.9f, grille.getY() + 3.0f, x + 0.9f, grille.getBottom() - 3.0f, 0.8f);
            g.setColour (juce::Colour (0xff020203));
            g.drawLine (x, grille.getY() + 3.0f, x, grille.getBottom() - 3.0f, 1.4f);
        }
        if (ox < 1.0f) ZeroScrew::drawAt (g, { 190.0f, 276.0f }, 8.5f);
    }

    // ekran analizy – cień oprawy
    {
        juce::Path sp;
        sp.addRoundedRectangle (R (562.0f, 119.0f, 569.0f, 186.0f), 9.0f);
        juce::DropShadow (juce::Colours::black.withAlpha (0.8f), 10, { 0, 3 }).drawForPath (g, sp);
    }
    // ZEGAR CLIP
    // prawa kolumna: tytuły przycisków i ramka Zegara Clip (jak na zdjęciu)
    {
        const auto tf = F.semibold (15.0f);
        const juce::Colour tc (0xff8e9197);
        ctext ("BOX TONE", 1215.0f, 168.0f, tf, tc, 0.03f, 140.0f);
        ctext ("CLIPPER", 1215.0f, 264.0f, tf, tc, 0.03f, 140.0f);
        ctext ("GOLD", 1215.0f, 360.0f, tf, tc, 0.03f, 140.0f);
        juce::Path cp;
        cp.addRoundedRectangle (R (1137.0f, 446.0f, 156.0f, 132.0f), 9.0f);
        juce::DropShadow (juce::Colours::black.withAlpha (0.7f), 10, { 0, 3 }).drawForPath (g, cp);
        g.setColour (juce::Colour (0xff191a1d));
        g.fillPath (cp);
        g.setColour (col::hairline);
        g.strokePath (cp, juce::PathStrokeType (1.0f));
        ctext ("ZEGAR CLIP", 1215.0f, 459.0f, F.semibold (12.5f), tc, 0.08f, 140.0f);
        ctext ("RESET", 1215.0f, 565.0f, F.regular (9.5f), col::label, 0.08f);
    }

    // sekcje dolne: linie podziału
    for (float x : { 265.0f, 477.0f, 617.0f, 738.0f, 931.0f, 1113.0f })
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawLine (x + 1.0f, 322.0f, x + 1.0f, 586.0f, 1.0f);
        g.setColour (col::hairline);
        g.drawLine (x, 322.0f, x, 586.0f, 1.0f);
    }
    // tytuły sekcji
    ctext ("DOSTROJENIE", 170.0f, 334.0f, sectionFont, col::text, 0.06f, 200.0f);
    ctext ("CLIPPER", 370.0f, 334.0f, sectionFont, col::text);
    ctext ("GOLD", 547.0f, 334.0f, sectionFont, col::text);
    ctext ("ALCHEMIA", 678.0f, 334.0f, sectionFont, col::text);
    ctext (pl ("MIKS RÓWNOLEGŁY"), 835.0f, 334.0f, sectionFont, col::text, 0.06f, 220.0f);
    ctext ("STEREO", 1022.0f, 334.0f, sectionFont, col::text);
    ctext ("OVERSAMPLING", 1022.0f, 389.0f, sectionFont, col::text, 0.06f, 200.0f);

    // podziałki gałek: pierścień z kreskami na zewnątrz i opisy liczbowe
    const juce::Colour ringCol (0xffe6dfcf);
    auto numbers = [&] (P c, float r, std::initializer_list<const char*> labels, float fh) {
        const auto f = F.regular (fh);
        const int n = (int) labels.size();
        int i = 0;
        for (auto* t : labels)
        {
            const float a = juce::degreesToRadians (-135.0f + 270.0f * (float) i / (float) (n - 1));
            const P p = c.getPointOnCircumference (r, a);
            ctext (pl (t), p.x, p.y, f, col::label, 0.0f, 40.0f);
            ++i;
        }
    };
    for (float cx : { 127.0f, 213.0f })
    {
        drawRingScale (g, { cx, 387.0f }, knobRingRadius (KnobStyle::Medium), -135.0f, 135.0f, 9, 4.0f, ringCol);
        numbers ({ cx, 387.0f }, 37.5f, { "−12", "−6", "0", "+6", "+12" }, 8.8f);
    }
    drawRingScale (g, { 371.0f, 397.0f }, knobRingRadius (KnobStyle::Large), -135.0f, 135.0f, 9, 4.5f, ringCol);
    numbers ({ 371.0f, 397.0f }, 44.0f, { "0", "−6", "−12", "−18", "−24" }, 9.0f);
    drawRingScale (g, { 547.0f, 416.0f }, knobRingRadius (KnobStyle::HeroGold), -135.0f, 135.0f, 11, 4.5f, col::gold.withAlpha (0.85f), 1.4f, true);
    numbers ({ 547.0f, 416.0f }, 48.0f, { "0", "20", "40", "60", "80", "100" }, 9.0f);
    drawRingScale (g, { 678.0f, 416.0f }, knobRingRadius (KnobStyle::HeroBlue), -135.0f, 135.0f, 11, 4.5f, ringCol);
    numbers ({ 678.0f, 416.0f }, 48.0f, { "0", "20", "40", "60", "80", "100" }, 9.0f);
    drawRingScale (g, { 835.0f, 390.0f }, knobRingRadius (KnobStyle::Large), -135.0f, 135.0f, 11, 4.5f, ringCol);
    numbers ({ 835.0f, 390.0f }, 44.0f, { "0", "20", "40", "60", "80", "100" }, 9.0f);
    ctext (pl ("SUCHY / MOKRY"), 835.0f, 436.0f, labelFont, col::label, 0.06f);
    ctext ("SUCHY", 788.0f, 452.0f, labelFont, col::text, 0.06f, 60.0f);
    ctext ("MOKRY", 884.0f, 452.0f, labelFont, col::text, 0.06f, 60.0f);

    // podpisy
    ctext (pl ("WEJŚCIE"), 126.0f, 443.0f, labelFont, col::label);
    ctext (pl ("WYJŚCIE"), 213.0f, 443.0f, labelFont, col::label);
    // klamra połączenia trimów
    {
        juce::Path br;
        br.startNewSubPath (126.0f, 475.0f);
        br.lineTo (126.0f, 484.0f);
        br.quadraticTo (126.0f, 486.5f, 128.5f, 486.5f);
        br.lineTo (211.5f, 486.5f);
        br.quadraticTo (214.0f, 486.5f, 214.0f, 484.0f);
        br.lineTo (214.0f, 475.0f);
        g.setColour (col::textDim.withAlpha (0.85f));
        g.strokePath (br, juce::PathStrokeType (1.3f));
    }
    ctext ("SUFIT", 372.0f, 454.0f, labelFont, col::label);
    {
        juce::Path lpf; // ikona filtra dolnoprzepustowego
        lpf.startNewSubPath (405.0f, 500.5f);
        lpf.lineTo (418.0f, 500.5f);
        lpf.quadraticTo (423.5f, 500.5f, 427.0f, 508.0f);
        g.setColour (col::text.withAlpha (0.85f));
        g.strokePath (lpf, juce::PathStrokeType (1.2f));
    }
    for (int i = 0; i < 3; ++i)
    {
        static const char* lines[] = { "dwuklik na SUFIT: 0.0 dBFS", "WYŁ.: sufit szary, wejście > 0 dBFS na", "czerwono" };
        ltext (pl (lines[i]), 314.0f, 516.0f + 11.0f * (float) i, capFont, col::textDim, 0.0f);
    }
    ctext (pl ("KOMP. UNITY"), 547.0f, 548.0f, boldFont, col::text, 0.06f);
    ctext ("TRYB 2.0", 678.0f, 549.0f, boldFont, col::text, 0.06f);
    ctext (pl ("w dół: 1.0"), 678.0f, 560.5f, F.regular (9.2f), col::textDim, 0.0f);
    ltext (pl ("ODSŁUCH"), 942.0f, 412.0f, F.cond (12.0f), col::label, 0.05f);
    ltext ("EKSPORT", 942.0f, 439.0f, F.cond (12.0f), col::label, 0.05f);
    ltext ("FAZA", 942.0f, 466.0f, F.cond (12.0f), col::label, 0.05f);
}

// =============================================================================================
void MateoClipperProAudioProcessorEditor::updateReadouts()
{
    auto& m = proc.getEngine().meters();
    const auto prm = proc.readParams();
    const float dt = 1.0f / 30.0f;
    auto lin2db = [] (float v) { return v > 1.0e-6f ? 20.0f * std::log10 (v) : -120.0f; };

    // REDUKCJA SZCZYTÓW: obcięcie clippera + anti-overshoot; natychmiastowy atak, powrót ok. 300 ms
    const float clipNow = m.clipReductionDb.exchange (0.0f), aoNow = m.aoReductionDb.exchange (0.0f);
    grHold = juce::jmax (clipNow + aoNow, grHold * std::exp (-dt / 0.30f));
    clipHold = juce::jmax (clipNow, clipHold * std::exp (-dt / 0.45f));
    alchHold = juce::jmax (m.alchemyAttDb.exchange (0.0f), alchHold * std::exp (-dt / 0.40f));
    grNeedle += (VuMeter::reductionToPos (grHold) - grNeedle) * 0.65f;
    vuGr->setNeedle (grNeedle);

    // VU wyjścia (balistyka 300 ms liczona w silniku), odniesienie 0 VU ze śruby zera
    const double ref = (double) proc.apvts.state.getProperty (ids::state::vuReference, ids::kDefaultVuReference);
    const float vuDb = lin2db (m.outVu.load()) - (float) ref;
    vuNeedle += (VuMeter::vuToPos (vuDb) - vuNeedle) * 0.55f;
    vuOut->setNeedle (vuNeedle);

    // ekran
    const float decay = 20.0f * dt;
    float inMax = -120.0f;
    for (int c = 0; c < 2; ++c)
    {
        inDisp[c] = juce::jmax (lin2db (m.inPeak[c].exchange (0.0f)), inDisp[c] - decay);
        outDisp[c] = juce::jmax (lin2db (m.outPeak[c].exchange (0.0f)), outDisp[c] - decay);
        inMax = juce::jmax (inMax, inDisp[c]);
    }
    if (proc.getMainBusNumOutputChannels() == 1) { inDisp[1] = inDisp[0]; outDisp[1] = outDisp[0]; }
    if (inMax >= inPeakHold) { inPeakHold = inMax; inHoldFrames = 45; }
    else if (inHoldFrames > 0) --inHoldFrames;
    else inPeakHold = juce::jmax (inMax, inPeakHold - 10.0f * dt);
    pointDb = inMax;
    m.outTruePeak.exchange (0.0f);
    m.clipperInPeak.exchange (0.0f);

    ScreenData d;
    for (int c = 0; c < 2; ++c) { d.inPeakDb[c] = inDisp[c]; d.outPeakDb[c] = outDisp[c]; }
    d.inLufs = m.inShortTerm.load();
    d.outLufs = m.outShortTerm.load();
    d.inPeakHoldDb = inPeakHold;
    d.truePeakDb = lin2db (m.outTruePeakHold.load());
    d.clipDb = clipHold;
    d.pointInDb = pointDb;
    d.ceilingDb = prm.ceilingDb;
    d.clipMode = prm.clipMode;
    d.goldChar = prm.goldCharacter;
    d.goldRange = prm.goldRange;
    d.goldPercent = prm.goldPercent;
    d.zoomIn = (bool) proc.apvts.state.getProperty (ids::state::meterZoomIn, false);
    d.zoomOut = (bool) proc.apvts.state.getProperty (ids::state::meterZoomOut, false);

    // FALA: dociągnij nowe szczyty z bufora silnika (zawsze, żeby po włączeniu było od razu 3 s historii)
    {
        const unsigned w = m.waveWrite.load (std::memory_order_acquire);
        unsigned from = waveRead;
        if (w - from > (unsigned) dsp::MeterState::kWaveSize) from = w - (unsigned) dsp::MeterState::kWaveSize;
        for (unsigned i = from; i != w; ++i)
        {
            waveInHist[(size_t) waveHead] = lin2db (m.waveIn[i % dsp::MeterState::kWaveSize].load (std::memory_order_relaxed));
            waveOutHist[(size_t) waveHead] = lin2db (m.waveOut[i % dsp::MeterState::kWaveSize].load (std::memory_order_relaxed));
            waveGrHist[(size_t) waveHead] = m.waveGr[i % dsp::MeterState::kWaveSize].load (std::memory_order_relaxed);
            waveHead = (waveHead + 1) % kWaveHistory;
        }
        waveRead = w;
    }
    d.wave = (bool) proc.apvts.state.getProperty (ids::state::screenWave, false);
    d.scaleMode = juce::jlimit (0, 9, (int) proc.apvts.state.getProperty (ids::state::scaleMode, ids::kDefaultScaleMode));
    if (d.wave || (! d.wave && (d.scaleMode >= 1 && d.scaleMode <= 3)))
    {
        d.waveInDb.resize ((size_t) kWaveHistory);
        d.waveOutDb.resize ((size_t) kWaveHistory);
        d.waveGrDb.resize ((size_t) kWaveHistory);
        for (int i = 0; i < kWaveHistory; ++i)
        {
            const size_t k = (size_t) ((waveHead + i) % kWaveHistory);
            d.waveInDb[(size_t) i] = waveInHist[k];
            d.waveOutDb[(size_t) i] = waveOutHist[k];
            d.waveGrDb[(size_t) i] = waveGrHist[k];
        }
    }
    // Etap 3: odczyty dla trybów skali
    for (int c = 0; c < 2; ++c)
    {
        auto hold = [&] (float v, float& h, int& frames) {
            if (v >= h) { h = v; frames = 45; } else if (frames > 0) --frames; else h = juce::jmax (v, h - 12.0f * dt);
        };
        hold (inDisp[c], inHoldCh[c], inHoldFr[c]);
        hold (outDisp[c], outHoldCh[c], outHoldFr[c]);
        d.inHoldDb[c] = inHoldCh[c];
        d.outHoldDb[c] = outHoldCh[c];
        outSampleMax = juce::jmax (outSampleMax, outDisp[c]);
    }
    d.vuRefDb = (float) ref;
    d.inVuDb = lin2db (m.inVu.load());
    d.outVuDb = lin2db (m.outVu.load());
    d.inRmsDb = lin2db (m.inRms.load());
    d.outRmsDb = lin2db (m.outRms.load());
    d.inM = m.inMomentary.load();  d.inS = m.inShortTerm.load();  d.inI = m.inIntegrated.load();
    d.outM = m.outMomentary.load(); d.outS = m.outShortTerm.load(); d.outI = m.outIntegrated.load();
    d.tpHoldDb = d.truePeakDb;
    d.outSampleMaxDb = outSampleMax;
    if (++lufsTick >= 3)
    {
        lufsTick = 0;
        lufsInHist[(size_t) lufsHead] = d.inS;
        lufsOutHist[(size_t) lufsHead] = d.outS;
        lufsHead = (lufsHead + 1) % kLufsHistory;
    }
    if (! d.wave && d.scaleMode == 5)
    {
        d.lufsHistIn.resize ((size_t) kLufsHistory);
        d.lufsHistOut.resize ((size_t) kLufsHistory);
        for (int i = 0; i < kLufsHistory; ++i)
        {
            const size_t k = (size_t) ((lufsHead + i) % kLufsHistory);
            d.lufsHistIn[(size_t) i] = lufsInHist[k];
            d.lufsHistOut[(size_t) i] = lufsOutHist[k];
        }
    }
    if (! d.wave && d.scaleMode == 7) { updateSpectrum(); d.specInDb = specInDisp; d.specOutDb = specOutDisp; }
    if (d.wave != waveShown)
    {
        waveShown = d.wave;
        rects[screenGoldIdx] = around (screenKnobPos (false, d.wave), 30.0f);
        rects[screenAlchIdx] = around (screenKnobPos (true, d.wave), 30.0f);
        comps[screenGoldIdx]->setLogicalBounds (rects[screenGoldIdx], scale);
        comps[screenAlchIdx]->setLogicalBounds (rects[screenAlchIdx], scale);
    }
    screen->setData (d);

    // ZEGAR CLIP
    const double t = m.clockTimeSeconds.load();
    juce::String timeText = "--:--";
    if (t >= 0.0)
    {
        const int total = (int) std::floor (t);
        timeText = juce::String (total / 60) + ":" + juce::String (total % 60).paddedLeft ('0', 2);
    }
    clock->set (dbStr (m.clockMaxDb.load(), 2, false) + " dB", timeText);

    if (++presetCheckTick >= 6) { presetCheckTick = 0; presetModified = proc.presets.isModified(); }
    if (loudButton != nullptr)
    {
        if (proc.getLoudnessMatch())
        {
            const float g = m.loudnessMatchDb.load();
            loudButton->setText (pl ("WYRÓWNAJ ") + dbStr (g, 1, true) + " dB");
        }
        else
            loudButton->setText (pl ("WYRÓWNAJ GŁOŚNOŚĆ"));
    }
    for (auto* b : boxes) b->update();
    for (auto* x : texts) x->update();
    for (auto* k : knobs) if (k->isLinked) k->refreshLinked();

    const int stamp = (proc.canUndo() ? 1 : 0) | (proc.canRedo() ? 2 : 0) | (proc.isABSynced() ? 4 : 0) | (proc.getABActive() << 3)
                    | ((proc.apvts.getRawParameterValue (ids::bypass)->load() >= 0.5f) ? 32 : 0)
                    | (((bool) proc.apvts.state.getProperty (ids::state::screenWave, false)) ? 64 : 0)
                    | (proc.getLoudnessMatch() ? 128 : 0);
    if (stamp != headerStamp)
    {
        headerStamp = stamp;
        for (auto* b : headerButtons) b->repaint();
    }
}

// Widmo (tryb FFT): ostatnie 4096 próbek z bufora silnika, okno Hanna, maksimum w pasmach logarytmicznych, opadanie 30 dB/s
void MateoClipperProAudioProcessorEditor::updateSpectrum()
{
    constexpr int order = 12, N = 1 << order, pts = 240;
    auto& m = proc.getEngine().meters();
    if (fft.size() != N)
    {
        fft.prepare (order);
        fftBuf.assign ((size_t) N, {});
        window.resize ((size_t) N);
        for (int i = 0; i < N; ++i) window[(size_t) i] = 0.5 - 0.5 * std::cos (2.0 * juce::MathConstants<double>::pi * i / (N - 1));
        specInDisp.assign ((size_t) pts, -120.0f);
        specOutDisp.assign ((size_t) pts, -120.0f);
    }
    const double fs = juce::jmax (8000.0, proc.getSampleRate());
    const unsigned w = m.specWrite.load (std::memory_order_acquire);
    const double norm = 2.0 / (0.5 * N);  // sinus o amplitudzie 1 → 0 dB
    for (int which = 0; which < 2; ++which)
    {
        auto& ring = which == 0 ? m.specIn : m.specOut;
        auto& disp = which == 0 ? specInDisp : specOutDisp;
        for (int i = 0; i < N; ++i)
        {
            const unsigned idx = (w - (unsigned) N + (unsigned) i) % dsp::MeterState::kSpecSize;
            fftBuf[(size_t) i] = { ring[idx].load (std::memory_order_relaxed) * window[(size_t) i], 0.0 };
        }
        fft.forward (fftBuf.data());
        for (int p = 0; p < pts; ++p)
        {
            const double f0 = 20.0 * std::pow (1000.0, (double) p / pts), f1 = 20.0 * std::pow (1000.0, (double) (p + 1) / pts);
            int b0 = (int) std::floor (f0 / fs * N), b1 = (int) std::ceil (f1 / fs * N);
            b0 = juce::jlimit (1, N / 2 - 1, b0); b1 = juce::jlimit (b0 + 1, N / 2, b1);
            double mx = 0.0;
            for (int b = b0; b < b1; ++b) mx = juce::jmax (mx, std::abs (fftBuf[(size_t) b]));
            const float db = mx * norm > 1.0e-9 ? (float) (20.0 * std::log10 (mx * norm)) : -180.0f;
            auto& v = disp[(size_t) p];
            v = juce::jmax (db, v - 1.0f);
        }
    }
}

// =============================================================================================
// Presety: przeglądarka (menu z kategoriami) i zapis
void MateoClipperProAudioProcessorEditor::showPresetMenu (juce::Component* target)
{
    auto& pm = proc.presets;
    pm.refresh();
    const auto& all = pm.all();
    const int cur = pm.currentIndex();
    juce::PopupMenu menu;
    menu.addSectionHeader (pl ("PRESETY FABRYCZNE"));
    for (const auto& cat : PresetManager::categories())
    {
        juce::PopupMenu sub;
        for (int i = 0; i < (int) all.size(); ++i)
            if (all[(size_t) i].factory && all[(size_t) i].category == cat)
                sub.addItem (1000 + i, all[(size_t) i].name, true, i == cur);
        menu.addSubMenu (cat, sub);
    }
    juce::StringArray userCats;
    for (const auto& p : all) if (! p.factory) userCats.addIfNotAlreadyThere (p.category);
    menu.addSectionHeader (pl ("PRESETY UŻYTKOWNIKA"));
    if (userCats.isEmpty())
        menu.addItem (-1, pl ("(brak – użyj „Zapisz jako…”)"), false);
    for (const auto& cat : userCats)
    {
        juce::PopupMenu sub;
        for (int i = 0; i < (int) all.size(); ++i)
            if (! all[(size_t) i].factory && all[(size_t) i].category == cat)
                sub.addItem (1000 + i, all[(size_t) i].name, true, i == cur);
        menu.addSubMenu (cat, sub);
    }
    menu.addSeparator();
    menu.addItem (1, pl ("Zapisz jako…"));
    const bool curIsUser = cur >= 0 && ! all[(size_t) cur].factory;
    menu.addItem (2, pl ("Usuń bieżący preset użytkownika"), curIsUser);
    menu.addItem (3, pl ("Otwórz folder presetów"));
    menu.addItem (4, pl ("Odśwież listę"));
    juce::Component::SafePointer<MateoClipperProAudioProcessorEditor> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target), [safe, cur] (int r) {
        if (safe == nullptr || r == 0) return;
        auto& pmm = safe->proc.presets;
        if (r >= 1000) { pmm.load (r - 1000); return; }
        if (r == 1) safe->showSaveDialog();
        if (r == 2) { const auto name = pmm.all()[(size_t) cur].name; if (pmm.deleteUser (cur)) safe->showNotice (pl ("Usunięto: ") + name); }
        if (r == 3) { auto f = pmm.getUserFolder(); f.createDirectory(); f.startAsProcess(); }
        if (r == 4) pmm.refresh();
    });
}

void MateoClipperProAudioProcessorEditor::showSaveDialog()
{
    auto& pm = proc.presets;
    auto* w = new juce::AlertWindow (pl ("Zapisz preset"), pl ("Preset trafi do folderu: ") + pm.getUserFolder().getFullPathName(),
                                     juce::MessageBoxIconType::NoIcon, this);
    w->setLookAndFeel (&lnf);
    auto name = proc.apvts.state.getProperty (ids::state::presetName).toString();
    const int cur = pm.currentIndex();
    if (cur >= 0 && pm.all()[(size_t) cur].factory) name = pl ("Mój ") + name.fromFirstOccurrenceOf (" ", false, false);
    w->addTextEditor ("name", name, pl ("Nazwa:"));
    juce::StringArray cats;
    for (const auto& p : pm.all()) if (! p.factory) cats.addIfNotAlreadyThere (p.category);
    cats.addIfNotAlreadyThere (pl ("Użytkownika"));
    for (const auto& c : PresetManager::categories()) cats.addIfNotAlreadyThere (c);
    w->addComboBox ("cat", cats, pl ("Kategoria:"));
    if (auto* cb = w->getComboBoxComponent ("cat")) { cb->setEditableText (true); cb->setSelectedItemIndex (0); }
    w->addButton (pl ("Zapisz"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton (pl ("Anuluj"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<MateoClipperProAudioProcessorEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r) {
        if (safe == nullptr || r != 1) return;
        juce::String err;
        const auto nm = w->getTextEditorContents ("name");
        auto* cb = w->getComboBoxComponent ("cat");
        const auto cat = cb != nullptr ? cb->getText() : juce::String();
        if (safe->proc.presets.saveUser (nm, cat, err)) safe->showNotice (pl ("Zapisano preset: ") + nm.trim());
        else safe->showNotice (err);
    }), true);
}
