#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace mateo;
using APVTS = juce::AudioProcessorValueTreeState;

namespace
{
enum RawIndex
{
    rInTrim, rOutTrim, rTrimLink, rTrimOffset, rClipMode, rCeiling, rClipFilter,
    rGold, rGoldRange, rGoldChar, rGoldUnity, rAlchemy, rAlchemyMode, rBoxOn, rBoxMode,
    rDry, rWet, rMixLink, rMixOffset, rDelta, rOsPhase, rOsLive, rOsRender, rAntiOvershoot,
    rStereoMode, rBypass, rDryMute, rWetMute, rMix, rCount
};
static_assert (rCount == (int) (sizeof (ids::allParameterIds) / sizeof (ids::allParameterIds[0])), "lista parametrów");

juce::String fmtDb (float v, int decimals, const char* unit, bool plusSign)
{
    juce::String s = juce::String (std::abs (v), decimals);
    if (v < -0.00049f) s = PL ("−") + s;
    else if (plusSign && v > 0.00049f) s = "+" + s;
    return s + " " + unit;
}

float parseDb (const juce::String& text)
{
    auto t = text.trim().replace (PL ("−"), "-");
    if (t.containsIgnoreCase ("inf") || t.contains (PL ("∞"))) return -60.0f;
    return t.getFloatValue();
}

std::unique_ptr<juce::AudioParameterFloat> dbParam (const char* id, const char* name, float lo, float hi, float def,
                                                    const char* unit, bool plus, bool minusInf = false)
{
    auto attrs = juce::AudioParameterFloatAttributes()
                     .withLabel (unit)
                     .withStringFromValueFunction ([unit, plus, minusInf] (float v, int) {
                         if (minusInf && v <= -59.95f) return PL ("−∞ ") + unit;
                         return fmtDb (v, 1, unit, plus);
                     })
                     .withValueFromStringFunction ([] (const juce::String& t) { return parseDb (t); });
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, PL (name),
                                                        juce::NormalisableRange<float> (lo, hi, 0.01f), def, attrs);
}

std::unique_ptr<juce::AudioParameterFloat> percentParam (const char* id, const char* name)
{
    auto attrs = juce::AudioParameterFloatAttributes()
                     .withLabel ("%")
                     .withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v)) + " %"; })
                     .withValueFromStringFunction ([] (const juce::String& t) { return t.getFloatValue(); });
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, PL (name),
                                                        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, attrs);
}

std::unique_ptr<juce::AudioParameterChoice> choiceParam (const char* id, const char* name,
                                                         std::initializer_list<const char*> items, int def, bool automatable = true)
{
    juce::StringArray arr;
    for (auto* i : items) arr.add (PL (i));
    return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, PL (name), arr, def,
                                                         juce::AudioParameterChoiceAttributes().withAutomatable (automatable));
}

std::unique_ptr<juce::AudioParameterBool> boolParam (const char* id, const char* name, bool def)
{
    return std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { id, 1 }, PL (name), def,
        juce::AudioParameterBoolAttributes().withStringFromValueFunction ([] (bool v, int) { return v ? PL ("WŁ.") : PL ("WYŁ."); }));
}
} // namespace

APVTS::ParameterLayout MateoClipperProAudioProcessor::createParameterLayout()
{
    APVTS::ParameterLayout l;
    // Kolejność = kolejność w Cubase. Identyfikatory stałe (ParamIDs.h).
    l.add (dbParam (ids::inTrim,  "Wejście (trim)", -12.0f, 12.0f, 0.0f, "dB", true));
    l.add (dbParam (ids::outTrim, "Wyjście (trim)", -12.0f, 12.0f, 0.0f, "dB", true));
    l.add (boolParam (ids::trimLink, "Połącz trim", false));
    l.add (dbParam (ids::trimOffset, "Przesunięcie trimu", -12.0f, 12.0f, 0.0f, "dB", true));

    l.add (choiceParam (ids::clipMode, "Tryb clippera", { "WYŁ.", "CLASSIC", "MODERN", "HARD" }, 1));
    l.add (dbParam (ids::ceiling, "Sufit", -24.0f, 0.0f, 0.0f, "dBFS", false));
    l.add (boolParam (ids::clipFilter, "Filtr Clip / LPF", false));

    l.add (percentParam (ids::gold, "Gold"));
    l.add (choiceParam (ids::goldRange, "Zakres Gold", { "PEŁNY (6 dB)", "ŁAGODNY (2.5 dB)" }, 0));
    l.add (choiceParam (ids::goldCharacter, "Charakter Gold", { "CLASSIC", "MODERN" }, 1));
    l.add (boolParam (ids::goldUnity, "Komp. Unity", false));

    l.add (percentParam (ids::alchemy, "Alchemia"));
    l.add (choiceParam (ids::alchemyMode, "Tryb Alchemii", { "1.0", "2.0" }, 0));

    l.add (boolParam (ids::boxOn, "Box Tone", false));
    l.add (choiceParam (ids::boxMode, "Box Tone – tryb", { "FLAT", "CLASSIC", "MODERN" }, 0));

    l.add (dbParam (ids::dry, "Suchy", -60.0f, 0.0f, -60.0f, "dB", false, true));
    l.add (dbParam (ids::wet, "Mokry", -60.0f, 0.0f, 0.0f, "dB", false, true));
    l.add (boolParam (ids::mixLink, "Powiąż miks", false));
    l.add (dbParam (ids::mixOffset, "Przesunięcie miksu", -12.0f, 12.0f, 0.0f, "dB", true));
    l.add (boolParam (ids::delta, "Delta", false));

    // Oversampling zmienia latencję – celowo bez automatyki.
    l.add (choiceParam (ids::osPhase, "Faza oversamplingu", { "LINIOWA", "MINIMALNA" }, 0, false));
    l.add (choiceParam (ids::osLive, "Oversampling – odsłuch", { "HIGH", "PRISTINE", "EXTRA PRISTINE" }, 0, false));
    l.add (choiceParam (ids::osRender, "Oversampling – eksport", { "HIGH", "PRISTINE", "EXTRA PRISTINE" }, 2, false));
    l.add (boolParam (ids::antiOvershoot, "Anti-overshoot", true));

    l.add (choiceParam (ids::stereoMode, "Stereo", { "POŁĄCZONY", "L / P", "M / S" }, 0));
    l.add (boolParam (ids::bypass, "Obejście", false));
    l.add (boolParam (ids::dryMute, "Suchy – wycisz", false));
    l.add (boolParam (ids::wetMute, "Mokry – wycisz", false));
    l.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { ids::mix, 1 }, PL ("Miks równoległy"),
                                                        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
                                                        juce::AudioParameterFloatAttributes().withLabel ("%")
                                                            .withStringFromValueFunction ([] (float v, int) { return juce::String (v, 0) + " %"; })));
    return l;
}

MateoClipperProAudioProcessor::MateoClipperProAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Wejście", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Wyjście", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, ids::state::rootType, createParameterLayout())
{
    for (int i = 0; i < rCount; ++i)
        raw.p[i] = apvts.getRawParameterValue (ids::allParameterIds[i]);
    bypassParam = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter (ids::bypass));
    ensureStateDefaults();
    presets.beginGesture = [this] { beginUndoableGesture(); };
    presets.endGesture = [this] { endUndoableGesture(); };
    startTimerHz (10);
}

MateoClipperProAudioProcessor::~MateoClipperProAudioProcessor()
{
    stopTimer();
}

void MateoClipperProAudioProcessor::ensureStateDefaults()
{
    auto& s = apvts.state;
    if (! s.hasProperty (ids::state::presetName))    s.setProperty (ids::state::presetName, PL ("01 Domyślny master"), nullptr);
    if (! s.hasProperty (ids::state::scaleMode))     s.setProperty (ids::state::scaleMode, ids::kDefaultScaleMode, nullptr);
    if (! s.hasProperty (ids::state::meterZoomIn))   s.setProperty (ids::state::meterZoomIn, false, nullptr);
    if (! s.hasProperty (ids::state::meterZoomOut))  s.setProperty (ids::state::meterZoomOut, false, nullptr);
    if (! s.hasProperty (ids::state::loudnessMatch)) s.setProperty (ids::state::loudnessMatch, false, nullptr);
    if (! s.hasProperty (ids::state::vuReference))   s.setProperty (ids::state::vuReference, ids::kDefaultVuReference, nullptr);
    if ((int) s.getProperty (ids::state::version, 0) != ids::kStateVersion) s.setProperty (ids::state::version, ids::kStateVersion, nullptr);
}

bool MateoClipperProAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return in == out;
}

dsp::EngineParams MateoClipperProAudioProcessor::readParams() const noexcept
{
    auto v = [this] (int i) { return raw.p[i]->load (std::memory_order_relaxed); };
    auto b = [&v] (int i) { return v (i) >= 0.5f; };
    auto c = [&v] (int i) { return juce::roundToInt (v (i)); };
    dsp::EngineParams p;
    p.inTrimDb = v (rInTrim);       p.outTrimDb = v (rOutTrim);
    p.trimLink = b (rTrimLink);     p.trimOffsetDb = v (rTrimOffset);
    p.clipMode = c (rClipMode);     p.ceilingDb = v (rCeiling);       p.clipFilter = b (rClipFilter);
    p.goldPercent = v (rGold);      p.goldRange = c (rGoldRange);     p.goldCharacter = c (rGoldChar);  p.goldUnity = b (rGoldUnity);
    p.alchemyPercent = v (rAlchemy); p.alchemyMode = c (rAlchemyMode);
    p.boxOn = b (rBoxOn);           p.boxMode = c (rBoxMode);
    p.dryDb = v (rDry);             p.wetDb = v (rWet);               p.mixLink = b (rMixLink);
    p.mixOffsetDb = v (rMixOffset); p.delta = b (rDelta);
    p.osPhase = c (rOsPhase);       p.osLive = c (rOsLive);           p.osRender = c (rOsRender);
    p.antiOvershoot = b (rAntiOvershoot);
    p.stereoMode = c (rStereoMode); p.bypass = b (rBypass);
    p.dryMute = b (rDryMute);       p.wetMute = b (rWetMute);   p.mixPercent = v (rMix);
    p.loudnessMatch = loudnessMatchOn.load();
    return p;
}

int MateoClipperProAudioProcessor::computeLatency() const noexcept
{
    return engine.reportedLatency (readParams());
}

void MateoClipperProAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    enginePrepared = false;
    const int ch = juce::jlimit (1, 2, getMainBusNumOutputChannels());
    engine.prepare (sampleRate, ch);
    scratchSize = juce::jmax (512, samplesPerBlock);
    for (auto& s : scratch) s.assign ((size_t) scratchSize, 0.0);
    setLatencySamples (engine.reportedLatency (readParams()));
    enginePrepared = true;
}

void MateoClipperProAudioProcessor::timerCallback()
{
    // Latencja zależy od ustawień oversamplingu (bez automatyki); aktualizacja w wątku komunikatów.
    if (! enginePrepared) return;
    const int l = computeLatency();
    if (l != getLatencySamples()) setLatencySamples (l);
}

template <typename T>
void MateoClipperProAudioProcessor::processGeneric (juce::AudioBuffer<T>& buffer, bool forceBypass) noexcept
{
    juce::ScopedNoDenormals noDenormals;
    const int numCh = juce::jmin (2, getTotalNumInputChannels(), getTotalNumOutputChannels(), buffer.getNumChannels());
    const int n = buffer.getNumSamples();
    for (int c = numCh; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
    if (numCh <= 0 || n <= 0 || ! enginePrepared) return;

    auto p = readParams();
    if (forceBypass) p.bypass = true;

    dsp::TransportInfo t;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto sec = pos->getTimeInSeconds())
            {
                t.hasTime = true;
                t.timeSeconds = *sec;
            }

    const bool offline = isNonRealtime();

    if constexpr (std::is_same_v<T, double>)
    {
        double* ptrs[2] = { buffer.getWritePointer (0), numCh > 1 ? buffer.getWritePointer (1) : nullptr };
        engine.process (ptrs, numCh, n, p, t, offline);
    }
    else
    {
        for (int pos = 0; pos < n; pos += scratchSize)
        {
            const int len = juce::jmin (scratchSize, n - pos);
            double* ptrs[2] = { scratch[0].data(), scratch[1].data() };
            for (int c = 0; c < numCh; ++c)
            {
                const float* src = buffer.getReadPointer (c, pos);
                for (int i = 0; i < len; ++i) ptrs[c][i] = (double) src[i];
            }
            dsp::TransportInfo tt = t;
            if (t.hasTime) tt.timeSeconds += (double) pos / getSampleRate();
            engine.process (ptrs, numCh, len, p, tt, offline);
            for (int c = 0; c < numCh; ++c)
            {
                float* dst = buffer.getWritePointer (c, pos);
                for (int i = 0; i < len; ++i) dst[i] = (float) ptrs[c][i];
            }
        }
    }
}

void MateoClipperProAudioProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) { processGeneric (b, false); }
void MateoClipperProAudioProcessor::processBlock (juce::AudioBuffer<double>& b, juce::MidiBuffer&) { processGeneric (b, false); }
// Gdy host używa własnego obejścia: to samo, bit w bit z wyrównaniem latencji.
void MateoClipperProAudioProcessor::processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer&) { processGeneric (b, true); }
void MateoClipperProAudioProcessor::processBlockBypassed (juce::AudioBuffer<double>& b, juce::MidiBuffer&) { processGeneric (b, true); }

// ---------------------------------------------------------------------------------------------
// Cofnij / ponów i A/B
namespace
{
bool excludedFromAB (const juce::String& id)
{
    // obejście i oversampling (zmienia latencję) nie przełączają się z A/B
    return id == ids::bypass || id == ids::osPhase || id == ids::osLive || id == ids::osRender;
}
} // namespace

std::vector<float> MateoClipperProAudioProcessor::captureParams (bool forAB) const
{
    std::vector<float> v;
    for (auto* id : ids::allParameterIds)
    {
        auto* p = apvts.getParameter (id);
        v.push_back ((forAB && excludedFromAB (id)) || juce::String (id) == ids::bypass ? -1.0f : p->getValue());
    }
    return v;
}

void MateoClipperProAudioProcessor::applyParams (const std::vector<float>& values, const std::vector<float>* onlyWhereDiffersFrom, bool forAB)
{
    for (size_t i = 0; i < values.size() && i < std::size (ids::allParameterIds); ++i)
    {
        const juce::String id (ids::allParameterIds[i]);
        if (values[i] < 0.0f || (forAB && excludedFromAB (id))) continue;
        if (onlyWhereDiffersFrom != nullptr && i < onlyWhereDiffersFrom->size()
            && std::abs ((*onlyWhereDiffersFrom)[i] - values[i]) < 1.0e-9f) continue;
        auto* p = apvts.getParameter (id);
        if (std::abs (p->getValue() - values[i]) < 1.0e-7f) continue;
        p->beginChangeGesture();
        p->setValueNotifyingHost (values[i]);
        p->endChangeGesture();
    }
}

void MateoClipperProAudioProcessor::beginUndoableGesture()
{
    if (gestureDepth++ == 0) gestureBefore = captureParams (false);
}

void MateoClipperProAudioProcessor::endUndoableGesture()
{
    if (gestureDepth <= 0) { gestureDepth = 0; return; }
    if (--gestureDepth > 0) return;
    auto after = captureParams (false);
    if (after != gestureBefore)
    {
        undoStack.push_back ({ gestureBefore, std::move (after) });
        if (undoStack.size() > 200) undoStack.erase (undoStack.begin());
        redoStack.clear();
    }
}

void MateoClipperProAudioProcessor::undo()
{
    if (undoStack.empty()) return;
    auto step = undoStack.back();
    undoStack.pop_back();
    applyParams (step.before, &step.after, false);
    redoStack.push_back (std::move (step));
}

void MateoClipperProAudioProcessor::redo()
{
    if (redoStack.empty()) return;
    auto step = redoStack.back();
    redoStack.pop_back();
    applyParams (step.after, &step.before, false);
    undoStack.push_back (std::move (step));
}

void MateoClipperProAudioProcessor::selectAB (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (abSynced)
    {
        if (slot == abActive) return;
        // wyjście z synchronizacji: oba sloty = bieżące ustawienia, dalej edytujemy wybrany
        abSlots[0] = abSlots[1] = captureParams (true);
        abSynced = false;
        abActive = slot;
    }
    else
    {
        if (slot == abActive) return;
        abSlots[abActive] = captureParams (true);
        abActive = slot;
        applyParams (abSlots[abActive], nullptr, true);
    }
    undoStack.clear();
    redoStack.clear();
}

void MateoClipperProAudioProcessor::copyAToB()
{
    if (abSynced) abSlots[0] = captureParams (true);
    else if (abActive == 0) abSlots[0] = captureParams (true);
    abSlots[1] = abSlots[0];
    abSynced = false;
    if (abActive == 1) applyParams (abSlots[1], nullptr, true);
    undoStack.clear();
    redoStack.clear();
}

juce::ValueTree MateoClipperProAudioProcessor::makeABTree() const
{
    // budowane na kopii stanu – nie modyfikujemy drzewa APVTS poza wątkiem komunikatów
    juce::ValueTree ab (ids::state::abState);
    ab.setProperty ("synced", abSynced, nullptr);
    ab.setProperty ("active", abActive, nullptr);
    if (! abSynced)
    {
        std::vector<float> slots[2] = { abSlots[0], abSlots[1] };
        slots[abActive] = captureParams (true); // slot aktywny = bieżące parametry
        for (int s = 0; s < 2; ++s)
        {
            juce::ValueTree slot (s == 0 ? "A" : "B");
            for (size_t i = 0; i < slots[s].size(); ++i)
                if (slots[s][i] >= 0.0f) slot.setProperty (ids::allParameterIds[i], slots[s][i], nullptr);
            ab.appendChild (slot, nullptr);
        }
    }
    return ab;
}

void MateoClipperProAudioProcessor::loadABFromState()
{
    abSynced = true;
    abActive = 0;
    abSlots[0].clear();
    abSlots[1].clear();
    auto ab = apvts.state.getChildWithName (ids::state::abState);
    if (! ab.isValid()) return;
    abSynced = (bool) ab.getProperty ("synced", true);
    abActive = juce::jlimit (0, 1, (int) ab.getProperty ("active", 0));
    if (abSynced) return;
    for (int s = 0; s < 2; ++s)
    {
        auto slot = ab.getChildWithName (s == 0 ? "A" : "B");
        abSlots[s] = captureParams (true);
        for (size_t i = 0; i < abSlots[s].size(); ++i)
            if (slot.isValid() && slot.hasProperty (ids::allParameterIds[i]))
                abSlots[s][i] = (float) slot.getProperty (ids::allParameterIds[i]);
    }
}

void MateoClipperProAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    ensureStateDefaults();
    auto state = apvts.copyState();
    state.removeChild (state.getChildWithName (ids::state::abState), nullptr);
    state.appendChild (makeABTree(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void MateoClipperProAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            ensureStateDefaults();
            loudnessMatchOn.store ((bool) apvts.state.getProperty (ids::state::loudnessMatch, false));
            loadABFromState();
            undoStack.clear();
            redoStack.clear();
        }
}

void MateoClipperProAudioProcessor::setLoudnessMatch (bool on)
{
    loudnessMatchOn.store (on);
    apvts.state.setProperty (ids::state::loudnessMatch, on, nullptr);
}

juce::AudioProcessorEditor* MateoClipperProAudioProcessor::createEditor()
{
    return new MateoClipperProAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MateoClipperProAudioProcessor();
}
