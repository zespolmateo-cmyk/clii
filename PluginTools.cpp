// Mateo Clipper Pro – narzędzia wtyczki (JUCE):
//   --testy  [raport.md]   testy procesora: identyfikatory, stan, obejście hosta, latencja, alokacje w processBlock…
//   --zrzut  <folder>      zrzuty ekranu PRAWDZIWEGO edytora (Component::createComponentSnapshot)
#include "../Source/plugin/PluginEditor.h"
#include "../Source/plugin/PluginProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <atomic>
#include <cstdlib>
#include <new>
#include <random>

// ---- licznik alokacji ------------------------------------------------------------------------
static std::atomic<bool> gCount { false };
static std::atomic<long long> gAllocs { 0 };
static void* countedAlloc (std::size_t n)
{
    if (gCount.load (std::memory_order_relaxed)) gAllocs.fetch_add (1);
    if (void* p = std::malloc (n == 0 ? 1 : n)) return p;
    throw std::bad_alloc();
}
void* operator new (std::size_t n) { return countedAlloc (n); }
void* operator new[] (std::size_t n) { return countedAlloc (n); }
void* operator new (std::size_t n, const std::nothrow_t&) noexcept { try { return countedAlloc (n); } catch (...) { return nullptr; } }
void* operator new[] (std::size_t n, const std::nothrow_t&) noexcept { try { return countedAlloc (n); } catch (...) { return nullptr; } }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete[] (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }
void operator delete[] (void* p, std::size_t) noexcept { std::free (p); }

namespace
{
struct Report
{
    int checks = 0, failures = 0;
    juce::StringArray lines, failed;
    juce::String current;
    void check (bool ok, const juce::String& what)
    {
        ++checks;
        if (! ok)
        {
            ++failures;
            const auto s = PL ("BŁĄD [") + current + "] " + what;
            std::printf ("%s\n", s.toRawUTF8());
            failed.add (s);
        }
    }
};

class FakePlayHead : public juce::AudioPlayHead
{
public:
    double time = 0.0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setTimeInSeconds (time);
        p.setIsPlaying (true);
        return p;
    }
};

void setParam (MateoClipperProAudioProcessor& p, const char* id, float plain)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
}

std::unique_ptr<MateoClipperProAudioProcessor> makeProc (double fs, int block, int channels = 2)
{
    auto p = std::make_unique<MateoClipperProAudioProcessor>();
    if (channels == 1)
    {
        juce::AudioProcessor::BusesLayout l;
        l.inputBuses.add (juce::AudioChannelSet::mono());
        l.outputBuses.add (juce::AudioChannelSet::mono());
        p->setBusesLayout (l);
    }
    p->setRateAndBufferSizeDetails (fs, block);
    p->prepareToPlay (fs, block);
    return p;
}

void pumpMessages (int ms)
{
    juce::MessageManager::getInstance()->runDispatchLoopUntil (ms);
}

// ---------------------------------------------------------------------------------------------
void testIds (Report& r)
{
    r.current = "identyfikatory_parametrow";
    // Lista zamrożona w Etapie 1 – nie wolno jej zmieniać (tylko dopisywać na końcu).
    const char* frozen[] = { "in_trim", "out_trim", "trim_link", "trim_offset", "clip_mode", "ceiling", "clip_filter",
                             "gold", "gold_range", "gold_char", "gold_unity", "alchemy", "alchemy_mode", "box_on", "box_mode",
                             "dry", "wet", "mix_link", "mix_offset", "delta", "os_phase", "os_live", "os_render",
                             "anti_overshoot", "stereo_mode", "bypass" };
    // Dopisane w Etapie 2 (zawsze za listą zamrożoną):
    const char* appended[] = { "dry_mute", "wet_mute", "mix" };
    MateoClipperProAudioProcessor p;
    const auto& params = p.getParameters();
    const int total = (int) (std::size (frozen) + std::size (appended));
    r.check (params.size() == total, "liczba parametrów = " + juce::String (params.size()));
    for (int i = 0; i < juce::jmin (params.size(), total); ++i)
    {
        const char* want = i < (int) std::size (frozen) ? frozen[i] : appended[i - (int) std::size (frozen)];
        auto* wid = dynamic_cast<juce::AudioProcessorParameterWithID*> (params[i]);
        r.check (wid != nullptr && wid->paramID == want, juce::String ("identyfikator #") + juce::String (i) + " = " + want);
    }
    r.check (p.getBypassParameter() == p.apvts.getParameter ("bypass"), "parametr bypass hosta = Obejście");
    r.lines.add (PL ("Identyfikatory (zamrożone): ") + juce::StringArray (frozen, (int) std::size (frozen)).joinIntoString (", "));
}

void testPolish (Report& r)
{
    r.current = "nazwy_po_polsku";
    MateoClipperProAudioProcessor p;
    auto name = [&] (const char* id) { return p.apvts.getParameter (id)->getName (100); };
    r.check (name ("ceiling") == PL ("Sufit"), "Sufit");
    r.check (name ("bypass") == PL ("Obejście"), "Obejście");
    r.check (name ("clip_mode") == PL ("Tryb clippera"), "Tryb clippera");
    r.check (name ("os_live") == PL ("Oversampling – odsłuch"), "Oversampling – odsłuch");
    auto* dry = p.apvts.getParameter ("dry");
    r.check (dry->getText (0.0f, 20) == PL ("−∞ dB"), PL ("Suchy przy minimum = −∞ dB (jest: ") + dry->getText (0.0f, 20) + ")");
    auto* ceil = p.apvts.getParameter ("ceiling");
    r.check (ceil->getText (1.0f, 20) == "0.0 dBFS", "Sufit 0.0 dBFS");
    r.check (std::abs (ceil->getValueForText (PL ("−6.0 dBFS")) - ceil->convertTo0to1 (-6.0f)) < 1e-4f, PL ("odczyt tekstu „−6.0 dBFS”"));
    juce::StringArray names;
    for (auto* prm : p.getParameters()) names.add (prm->getName (100));
    r.lines.add (PL ("Nazwy parametrów w Cubase: ") + names.joinIntoString (", "));
}

void testState (Report& r)
{
    r.current = "stan_zapis_odczyt";
    std::mt19937 rng (3);
    std::uniform_real_distribution<float> u (0.0f, 1.0f);
    MateoClipperProAudioProcessor a;
    for (auto* prm : a.getParameters()) prm->setValueNotifyingHost (u (rng));
    a.apvts.state.setProperty (mateo::ids::state::presetName, PL ("Test ŁÓDŹ żółć"), nullptr);
    a.apvts.state.setProperty (mateo::ids::state::scaleMode, 3, nullptr);
    a.apvts.state.setProperty (mateo::ids::state::loudnessMatch, true, nullptr);
    juce::MemoryBlock mb;
    a.getStateInformation (mb);

    MateoClipperProAudioProcessor b;
    b.setStateInformation (mb.getData(), (int) mb.getSize());
    // porównujemy rzeczywiste wartości parametrów (AudioParameterBool przechowuje surowe 0…1, logicznie ≥ 0.5)
    bool same = true;
    for (auto* id : mateo::ids::allParameterIds)
    {
        const float va = a.apvts.getRawParameterValue (id)->load(), vb = b.apvts.getRawParameterValue (id)->load();
        if (std::abs (va - vb) > 1e-5f)
        {
            same = false;
            r.lines.add (PL ("różnica: ") + id + " " + juce::String (va, 6) + " / " + juce::String (vb, 6));
        }
    }
    r.check (same, "wszystkie parametry identyczne po zapisie i odczycie");
    r.check (b.apvts.state[mateo::ids::state::presetName].toString() == PL ("Test ŁÓDŹ żółć"), "nazwa presetu (polskie znaki)");
    r.check ((int) b.apvts.state[mateo::ids::state::scaleMode] == 3, "tryb skali");
    r.check ((bool) b.apvts.state[mateo::ids::state::loudnessMatch], PL ("wyrównanie głośności"));
    r.check ((int) b.apvts.state[mateo::ids::state::version] == mateo::ids::kStateVersion, "wersja stanu");

    // stan domyślny nowej wtyczki
    MateoClipperProAudioProcessor c;
    r.check (c.apvts.state[mateo::ids::state::presetName].toString() == PL ("01 Domyślny master"), "preset domyślny");
    r.lines.add (PL ("Rozmiar zapisanego stanu: ") + juce::String ((int) mb.getSize()) + PL (" bajtów."));
}

template <typename T>
juce::AudioBuffer<T> randomBuffer (int ch, int n, unsigned seed)
{
    juce::AudioBuffer<T> b (ch, n);
    std::mt19937 rng (seed);
    std::uniform_real_distribution<float> u (-1.2f, 1.2f);
    for (int c = 0; c < ch; ++c)
        for (int i = 0; i < n; ++i) b.setSample (c, i, (T) u (rng));
    return b;
}

void testBypass (Report& r)
{
    r.current = "obejscie_hosta";
    for (int mode = 0; mode < 2; ++mode) // 0 = parametr Obejście, 1 = processBlockBypassed (obejście hosta)
    {
        auto p = makeProc (48000.0, 512);
        setParam (*p, "gold", 70.0f);
        setParam (*p, "alchemy", 40.0f);
        setParam (*p, "in_trim", 5.0f);
        if (mode == 0) setParam (*p, "bypass", 1.0f);
        const int L = p->getLatencySamples();
        const int blocks = 40, n = 512;
        auto in = randomBuffer<float> (2, blocks * n, 9);
        juce::AudioBuffer<float> out (in);
        juce::MidiBuffer midi;
        for (int b = 0; b < blocks; ++b)
        {
            juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, b * n, n);
            if (mode == 0) p->processBlock (view, midi); else p->processBlockBypassed (view, midi);
        }
        bool exact = true;
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < blocks * n; ++i)
                if (out.getSample (c, i) != (i >= L ? in.getSample (c, i - L) : 0.0f)) exact = false;
        r.check (exact, juce::String (mode == 0 ? PL ("parametr Obejście") : PL ("processBlockBypassed")) + PL (": bit w bit z latencją ") + juce::String (L));
    }
}

void testLatency (Report& r)
{
    r.current = "latencja_procesora";
    auto p = makeProc (44100.0, 256);
    r.check (p->getLatencySamples() == p->computeLatency(), "latencja zgłoszona w prepareToPlay");
    // impuls przez processBlock (faza liniowa, moduły neutralne)
    setParam (*p, "clip_mode", 1.0f);
    const int n = 4096;
    juce::AudioBuffer<float> buf (2, n);
    buf.clear();
    buf.setSample (0, 100, 0.25f);
    buf.setSample (1, 100, 0.25f);
    juce::MidiBuffer midi;
    for (int pos = 0; pos < n; pos += 256)
    {
        juce::AudioBuffer<float> view (buf.getArrayOfWritePointers(), 2, pos, 256);
        p->processBlock (view, midi);
    }
    int arg = 0;
    for (int i = 0; i < n; ++i) if (std::abs (buf.getSample (0, i)) > std::abs (buf.getSample (0, arg))) arg = i;
    r.check (arg - 100 == p->getLatencySamples(), "szczyt impulsu w miejscu zgłoszonej latencji (" + juce::String (arg - 100) + " / " + juce::String (p->getLatencySamples()) + ")");

    // zmiana oversamplingu -> aktualizacja latencji w DAW (timer w wątku komunikatów)
    const int before = p->getLatencySamples();
    setParam (*p, "os_phase", 1.0f);
    pumpMessages (400);
    r.check (p->getLatencySamples() == p->computeLatency() && p->getLatencySamples() != before,
             PL ("po zmianie fazy latencja zaktualizowana: ") + juce::String (before) + " -> " + juce::String (p->getLatencySamples()));
    r.lines.add (PL ("44.1 kHz: latencja faza liniowa ") + juce::String (before) + PL (" próbek, faza minimalna ") + juce::String (p->getLatencySamples()) + PL (" próbek."));
}

void testDouble (Report& r)
{
    r.current = "podwojna_precyzja";
    auto pf = makeProc (48000.0, 512), pd = makeProc (48000.0, 512);
    for (auto* p : { pf.get(), pd.get() }) { setParam (*p, "gold", 60.0f); setParam (*p, "ceiling", -3.0f); setParam (*p, "box_on", 1.0f); }
    const int n = 512 * 30;
    auto inF = randomBuffer<float> (2, n, 4);
    juce::AudioBuffer<double> inD (2, n);
    for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) inD.setSample (c, i, (double) inF.getSample (c, i));
    juce::MidiBuffer midi;
    for (int pos = 0; pos < n; pos += 512)
    {
        juce::AudioBuffer<float> vf (inF.getArrayOfWritePointers(), 2, pos, 512);
        juce::AudioBuffer<double> vd (inD.getArrayOfWritePointers(), 2, pos, 512);
        pf->processBlock (vf, midi);
        pd->processBlock (vd, midi);
    }
    double maxDiff = 0.0;
    for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) maxDiff = std::max (maxDiff, std::abs ((double) inF.getSample (c, i) - inD.getSample (c, i)));
    r.check (maxDiff < 1e-6, PL ("processBlock float i double dają ten sam wynik (różnica ") + juce::String (maxDiff, 9) + ")");
}

void testAllocations (Report& r)
{
    r.current = "alokacje_processBlock";
    auto p = makeProc (48000.0, 512);
    FakePlayHead ph;
    p->setPlayHead (&ph);
    std::mt19937 rng (21);
    std::uniform_real_distribution<float> u (0.0f, 1.0f);
    auto buf = randomBuffer<float> (2, 512, 1);
    juce::MidiBuffer midi;
    long long allocs = 0;
    for (int b = 0; b < 400; ++b)
    {
        if (b % 4 == 0)
            for (auto* prm : p->getParameters()) prm->setValueNotifyingHost (u (rng)); // poza pomiarem (wątek „hosta”)
        gAllocs = 0;
        gCount = true;
        p->processBlock (buf, midi);
        gCount = false;
        allocs += gAllocs.load();
        ph.time += 512.0 / 48000.0;
    }
    r.check (allocs == 0, PL ("0 alokacji w processBlock (400 bloków, losowe zmiany wszystkich parametrów): ") + juce::String (allocs));
    p->setPlayHead (nullptr);
}

void testLayouts (Report& r)
{
    r.current = "uklady_kanalow";
    MateoClipperProAudioProcessor p;
    auto layout = [] (juce::AudioChannelSet in, juce::AudioChannelSet out) {
        juce::AudioProcessor::BusesLayout l; l.inputBuses.add (in); l.outputBuses.add (out); return l;
    };
    r.check (p.checkBusesLayoutSupported (layout (juce::AudioChannelSet::mono(), juce::AudioChannelSet::mono())), "mono");
    r.check (p.checkBusesLayoutSupported (layout (juce::AudioChannelSet::stereo(), juce::AudioChannelSet::stereo())), "stereo");
    r.check (! p.checkBusesLayoutSupported (layout (juce::AudioChannelSet::mono(), juce::AudioChannelSet::stereo())), "mono -> stereo odrzucone");
    r.check (! p.checkBusesLayoutSupported (layout (juce::AudioChannelSet::create5point1(), juce::AudioChannelSet::create5point1())), "5.1 odrzucone");

    for (double fs : { 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0 })
    {
        auto m = makeProc (fs, 480, 1);
        auto buf = randomBuffer<float> (1, 480, 2);
        juce::MidiBuffer midi;
        bool finite = true;
        for (int b = 0; b < 20; ++b)
        {
            m->processBlock (buf, midi);
            for (int i = 0; i < 480; ++i) if (! std::isfinite (buf.getSample (0, i))) finite = false;
        }
        r.check (finite && m->getMainBusNumOutputChannels() == 1, "mono przy " + juce::String (fs, 0) + " Hz");
    }
}

void testEditor (Report& r)
{
    r.current = "edytor";
    auto p = makeProc (48000.0, 512);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditorIfNeeded());
    r.check (ed != nullptr, "edytor utworzony");
    if (! ed) return;
    for (auto size : { juce::Point<int> (1904, 896), juce::Point<int> (1360, 640), juce::Point<int> (2720, 1280) })
    {
        ed->setSize (size.x, size.y);
        if (auto* e = dynamic_cast<MateoClipperProAudioProcessorEditor*> (ed.get())) e->updateReadouts();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds());
        r.check (img.getWidth() == size.x && img.getHeight() == size.y, "skalowanie okna i render " + juce::String (size.x) + "x" + juce::String (size.y));
    }
    p->editorBeingDeleted (ed.get());
    ed.reset();
}


void testPresets (Report& r)
{
    r.current = "presety";
    auto raw = [] (MateoClipperProAudioProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); };
    const auto& fac = PresetManager::factoryPresets();
    r.check (fac.size() == 16, "16 presetów fabrycznych (jest " + juce::String ((int) fac.size()) + ")");
    juce::StringArray names;
    bool numbered = true, catsOk = true;
    for (const auto& f : fac)
    {
        names.addIfNotAlreadyThere (f.name);
        numbered = numbered && f.name.substring (0, 2).containsOnly ("0123456789") && f.name[2] == ' ';
        catsOk = catsOk && PresetManager::categories().contains (f.category) && f.description.isNotEmpty();
    }
    r.check (names.size() == 16, PL ("nazwy presetów są unikalne"));
    r.check (numbered, PL ("nazwy numerowane 01…16"));
    r.check (catsOk, PL ("każdy preset ma kategorię z listy i opis"));
    for (const auto& c : PresetManager::categories())
    {
        int n = 0;
        for (const auto& f : fac) n += f.category == c ? 1 : 0;
        r.check (n >= 2, PL ("kategoria „") + c + PL ("” ma co najmniej 2 presety"));
    }
    const auto& pids = PresetManager::presetParameterIds();
    r.check (! pids.contains ("bypass") && ! pids.contains ("os_live") && ! pids.contains ("os_render") && ! pids.contains ("os_phase"),
             PL ("preset nie zapisuje obejścia ani oversamplingu"));

    auto p = makeProc (48000.0, 512);
    setParam (*p, "os_live", 2.0f);
    setParam (*p, "bypass", 1.0f);
    bool allExact = true, notModified = true;
    for (int i = 0; i < (int) fac.size(); ++i)
    {
        p->presets.load (i);
        for (const auto& [id, v] : fac[(size_t) i].values)
            if (std::abs (raw (*p, id.toRawUTF8()) - v) > 1.0e-3f) allExact = false;
        if (p->presets.isModified()) notModified = false;
        if (p->apvts.state.getProperty (mateo::ids::state::presetName).toString() != fac[(size_t) i].name) allExact = false;
    }
    r.check (allExact, PL ("każdy preset fabryczny ustawia dokładnie swoje wartości i nazwę"));
    r.check (notModified, PL ("po wczytaniu preset nie jest oznaczony jako zmieniony"));
    r.check (raw (*p, "os_live") > 1.5f && raw (*p, "bypass") > 0.5f, PL ("wczytanie presetu nie zmienia oversamplingu ani obejścia"));
    setParam (*p, "gold", 77.0f);
    r.check (p->presets.isModified(), PL ("zmiana parametru oznacza preset jako zmieniony (*)"));
    // COFNIJ cofa wczytanie presetu jednym krokiem
    {
        auto q = makeProc (48000.0, 512);
        q->presets.load (5);  // 06 Maksymalna głośność
        q->undo();
        r.check (std::abs (raw (*q, "in_trim")) < 1e-3f && std::abs (raw (*q, "gold")) < 1e-3f, PL ("COFNIJ cofa wczytanie presetu jednym krokiem"));
    }
    // poprzedni / następny z zawijaniem
    p->presets.load (15);
    p->presets.step (+1);
    r.check (p->presets.currentIndex() == 0, PL ("następny po ostatnim = pierwszy"));
    p->presets.step (-1);
    r.check (p->presets.currentIndex() == 15, PL ("poprzedni przed pierwszym = ostatni"));

    // presety użytkownika w folderze tymczasowym
    auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("MateoClipperPro_test_presety");
    tmp.deleteRecursively();
    p->presets.setUserFolder (tmp);
    setParam (*p, "gold", 33.0f);
    setParam (*p, "ceiling", -2.5f);
    setParam (*p, "clip_mode", 3.0f);
    juce::String err;
    const bool saved = p->presets.saveUser (PL ("Mój ciężki rock"), PL ("Rock / Metal"), err);
    r.check (saved, PL ("zapis presetu użytkownika (") + err + ")");
    auto file = tmp.getChildFile ("Rock _ Metal").getChildFile (PL ("Mój ciężki rock") + ".mcpreset");
    r.check (file.existsAsFile(), PL ("plik w podfolderze kategorii: ") + file.getFileName());
    r.check (! p->presets.saveUser (PL ("01 Domyślny master"), "X", err), PL ("nazwy fabrycznej nie da się nadpisać"));
    p->presets.load (0);
    int idx = -1;
    for (int i = 0; i < (int) p->presets.all().size(); ++i)
        if (p->presets.all()[(size_t) i].name == PL ("Mój ciężki rock")) idx = i;
    r.check (idx >= 16 && ! p->presets.all()[(size_t) idx].factory, PL ("preset użytkownika na liście po fabrycznych"));
    p->presets.load (idx);
    r.check (std::abs (raw (*p, "gold") - 33.0f) < 1e-3f && std::abs (raw (*p, "ceiling") + 2.5f) < 1e-3f && raw (*p, "clip_mode") > 2.5f,
             PL ("wczytanie presetu użytkownika odtwarza wartości"));
    r.check (p->presets.deleteUser (idx) && ! file.existsAsFile(), PL ("usunięcie presetu użytkownika"));
    tmp.deleteRecursively();

    // nazwa presetu i WYRÓWNAJ GŁOŚNOŚĆ zapisane w projekcie
    {
        auto a = makeProc (48000.0, 512);
        a->presets.load (3);
        a->setLoudnessMatch (true);
        juce::MemoryBlock mb;
        a->getStateInformation (mb);
        auto b = makeProc (48000.0, 512);
        b->setStateInformation (mb.getData(), (int) mb.getSize());
        r.check (b->presets.currentIndex() == 3 && b->getLoudnessMatch(), PL ("nazwa presetu i WYRÓWNAJ GŁOŚNOŚĆ przywrócone z projektu"));
    }
}

void testScaleModes (Report& r)
{
    r.current = "tryby_skali";
    auto p = makeProc (48000.0, 512);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditorIfNeeded());
    if (! ed) { r.check (false, "edytor"); return; }
    ed->setSize (1360, 640);
    bool ok = true;
    for (int m = 0; m < 10; ++m)
        for (bool wave : { false, true })
        {
            p->apvts.state.setProperty (mateo::ids::state::scaleMode, m, nullptr);
            p->apvts.state.setProperty (mateo::ids::state::screenWave, wave, nullptr);
            if (auto* e = dynamic_cast<MateoClipperProAudioProcessorEditor*> (ed.get())) { e->updateReadouts(); e->updateReadouts(); }
            auto img = ed->createComponentSnapshot (ed->getLocalBounds());
            ok = ok && img.getWidth() == 1360;
        }
    r.check (ok, PL ("10 trybów skali × FALA: render bez błędów"));
    p->editorBeingDeleted (ed.get());
    ed.reset();
}

void testUndoAB (Report& r)
{
    r.current = "cofnij_ponow_ab";
    auto raw = [] (MateoClipperProAudioProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); };
    {
        auto p = makeProc (48000.0, 512);
        p->beginUndoableGesture(); setParam (*p, "gold", 40.0f); p->endUndoableGesture();
        p->beginUndoableGesture(); setParam (*p, "ceiling", -3.0f); p->endUndoableGesture();
        r.check (p->canUndo() && ! p->canRedo(), PL ("historia: 2 kroki do cofnięcia"));
        p->undo();
        r.check (std::abs (raw (*p, "ceiling")) < 1e-4f && std::abs (raw (*p, "gold") - 40.0f) < 1e-3f, PL ("cofnij: sufit wraca do 0.0, Gold zostaje 40 %"));
        p->undo();
        r.check (std::abs (raw (*p, "gold")) < 1e-3f && ! p->canUndo(), PL ("cofnij: Gold wraca do 0 %"));
        p->redo();
        p->redo();
        r.check (std::abs (raw (*p, "gold") - 40.0f) < 1e-3f && std::abs (raw (*p, "ceiling") + 3.0f) < 1e-3f && ! p->canRedo(), PL ("ponów: oba kroki przywrócone"));
        // zmiana z automatyki (bez gestu w oknie) nie trafia do historii i nie jest cofana
        setParam (*p, "alchemy", 50.0f);
        p->undo();
        r.check (std::abs (raw (*p, "alchemy") - 50.0f) < 1e-3f && std::abs (raw (*p, "ceiling")) < 1e-4f,
                 PL ("automatyka nie trafia do historii; cofnięty tylko ostatni gest"));
    }
    {
        auto p = makeProc (48000.0, 512);
        r.check (p->isABSynced() && p->getABActive() == 0, PL ("A/B startuje zsynchronizowane, aktywne A"));
        setParam (*p, "gold", 20.0f);
        p->selectAB (1);
        r.check (! p->isABSynced() && p->getABActive() == 1 && std::abs (raw (*p, "gold") - 20.0f) < 1e-3f, PL ("wybór B: rozdzielenie, B = kopia A"));
        setParam (*p, "gold", 70.0f);
        setParam (*p, "os_phase", 1.0f);
        p->selectAB (0);
        r.check (std::abs (raw (*p, "gold") - 20.0f) < 1e-3f, PL ("powrót do A: Gold 20 %"));
        r.check (raw (*p, "os_phase") > 0.5f, PL ("A/B nie przełącza oversamplingu (latencja stała)"));
        p->selectAB (1);
        r.check (std::abs (raw (*p, "gold") - 70.0f) < 1e-3f, PL ("B pamięta własne ustawienia (Gold 70 %)"));
        p->copyAToB();
        r.check (std::abs (raw (*p, "gold") - 20.0f) < 1e-3f, PL ("A→B: B przejmuje ustawienia A"));
        // zapis w projekcie
        setParam (*p, "gold", 55.0f); // edycja B
        p->selectAB (0);
        setParam (*p, "gold", 33.0f); // edycja A
        juce::MemoryBlock mb;
        p->getStateInformation (mb);
        auto q = makeProc (48000.0, 512);
        q->setStateInformation (mb.getData(), (int) mb.getSize());
        r.check (! q->isABSynced() && q->getABActive() == 0 && std::abs (raw (*q, "gold") - 33.0f) < 1e-3f, PL ("stan A/B wraca z projektu (A aktywne, Gold 33 %)"));
        q->selectAB (1);
        r.check (std::abs (raw (*q, "gold") - 55.0f) < 1e-3f, PL ("slot B wraca z projektu (Gold 55 %)"));
    }
}

int runTests (const juce::String& reportPath)
{
    Report r;
    struct T { const char* name; void (*fn) (Report&); };
    const T tests[] = { { "identyfikatory_parametrow", testIds }, { "nazwy_po_polsku", testPolish }, { "stan_zapis_odczyt", testState },
                        { "obejscie_hosta", testBypass }, { "latencja_procesora", testLatency }, { "podwojna_precyzja", testDouble },
                        { "alokacje_processBlock", testAllocations }, { "uklady_kanalow", testLayouts }, { "cofnij_ponow_ab", testUndoAB },
                        { "edytor", testEditor }, { "presety", testPresets }, { "tryby_skali", testScaleModes } };
    juce::StringArray summary;
    for (auto& t : tests)
    {
        const int before = r.failures;
        t.fn (r);
        const bool ok = r.failures == before;
        std::printf ("[%s] %s\n", ok ? "OK  " : PL ("BŁĄD").toRawUTF8(), t.name);
        summary.add (juce::String ("| ") + (ok ? PL ("✅") : PL ("❌")) + " | `" + t.name + "` |");
    }
    juce::String md;
    md << PL ("# Wyniki testów wtyczki (JUCE) – Mateo Clipper Pro\n\n");
    md << PL ("Sprawdzeń: ") << r.checks << PL (", nieudanych: ") << r.failures << "\n\n| Wynik | Test |\n|---|---|\n";
    md << summary.joinIntoString ("\n") << "\n";
    if (! r.failed.isEmpty()) md << PL ("\n## Błędy\n\n- ") << r.failed.joinIntoString ("\n- ") << "\n";
    md << PL ("\n## Szczegóły\n\n- ") << r.lines.joinIntoString ("\n- ") << "\n";
    juce::File (reportPath).replaceWithText (md, false, false, "\n");
    std::printf ("Sprawdzeń: %d, nieudanych: %d\n", r.checks, r.failures);
    return r.failures == 0 ? 0 : 1;
}

// ---------------------------------------------------------------------------------------------
// Sygnał „muzyczny” do zrzutów: stopa, bas, werbel, hi-hat, akord – żeby mierniki pokazywały prawdziwą pracę.
void renderProgram (MateoClipperProAudioProcessor& p, FakePlayHead& ph, double seconds)
{
    const double fs = p.getSampleRate();
    const int block = 512, total = (int) (seconds * fs);
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    std::mt19937 rng (8);
    std::normal_distribution<float> nd (0.0f, 1.0f);
    for (int pos = 0; pos < total; pos += block)
    {
        for (int i = 0; i < block; ++i)
        {
            const double t = (pos + i) / fs, beat = std::fmod (t, 0.5), bar = std::fmod (t, 1.0);
            const double kick = std::exp (-beat * 18.0) * std::sin (juce::MathConstants<double>::twoPi * (48.0 + 120.0 * std::exp (-beat * 30.0)) * beat);
            const double snare = (bar > 0.5 ? std::exp (-(bar - 0.5) * 22.0) : 0.0) * nd (rng) * 0.55;
            const double hat = std::exp (-std::fmod (t, 0.125) * 60.0) * nd (rng) * 0.12;
            const double bass = 0.32 * std::sin (juce::MathConstants<double>::twoPi * 55.0 * t);
            const double chord = 0.07 * (std::sin (juce::MathConstants<double>::twoPi * 261.6 * t) + std::sin (juce::MathConstants<double>::twoPi * 329.6 * t)
                                         + std::sin (juce::MathConstants<double>::twoPi * 392.0 * t));
            // poziom jak w gotowym miksie przed masteringiem: szczyty ok. −1 dBFS
            const double l = 0.34 * (0.95 * kick + snare + hat * 0.8 + bass + chord);
            const double rr = 0.34 * (0.95 * kick + snare * 0.9 + hat * 1.1 + bass + chord * 0.9);
            buf.setSample (0, i, (float) l);
            buf.setSample (1, i, (float) rr);
        }
        p.processBlock (buf, midi);
        ph.time += block / fs;
    }
}

int makeScreenshots (const juce::File& folder)
{
    folder.createDirectory();
    auto shot = [&] (bool active, bool wave, const juce::String& file, int scaleMode = 9, bool screenOnly = false) {
        auto p = makeProc (48000.0, 512);
        FakePlayHead ph;
        ph.time = 60.0;
        p->setPlayHead (&ph);
        if (active)
        {
            setParam (*p, "gold", 45.0f);
            setParam (*p, "alchemy", 30.0f);
            setParam (*p, "alchemy_mode", 1.0f);
            setParam (*p, "ceiling", -0.3f);
            setParam (*p, "in_trim", 2.0f);
            setParam (*p, "trim_link", 1.0f);
            setParam (*p, "box_on", 1.0f);
            setParam (*p, "clip_filter", 1.0f);
            setParam (*p, "clip_mode", 2.0f);
            setParam (*p, "box_mode", 2.0f);
        }
        p->apvts.state.setProperty (mateo::ids::state::screenWave, wave, nullptr);
        p->apvts.state.setProperty (mateo::ids::state::scaleMode, scaleMode, nullptr);
        renderProgram (*p, ph, 6.0);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditorIfNeeded());
        ed->setSize (MateoClipperProAudioProcessorEditor::kDefaultW, MateoClipperProAudioProcessorEditor::kDefaultH);
        if (auto* e = dynamic_cast<MateoClipperProAudioProcessorEditor*> (ed.get()))
        {
            e->updateReadouts();
            if (scaleMode == 5)
                for (int k = 0; k < 120; ++k) { renderProgram (*p, ph, 0.1); for (int j = 0; j < 3; ++j) e->updateReadouts(); }
            else if (scaleMode == 0 || scaleMode == 7)
                for (int k = 0; k < 6; ++k) { renderProgram (*p, ph, 0.034); e->updateReadouts(); }
        }
        auto full = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        const float sc = (float) full.getWidth() / 1360.0f;
        auto img = screenOnly ? full.getClippedImage (juce::Rectangle<int> ((int) (556 * sc), (int) (113 * sc), (int) (581 * sc), (int) (198 * sc))).createCopy() : full;
        juce::PNGImageFormat png;
        auto f = folder.getChildFile (file);
        f.deleteFile();
        juce::FileOutputStream out (f);
        const bool ok = out.openedOk() && png.writeImageToStream (img, out);
        std::printf ("%s %s (%dx%d)\n", ok ? "zapisano" : PL ("BŁĄD zapisu").toRawUTF8(), f.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
        p->editorBeingDeleted (ed.get());
        ed.reset();
        p->setPlayHead (nullptr);
        return ok;
    };
    bool ok = shot (false, false, "etap3_panel_domyslny.png");
    ok = shot (true, false, "etap3_panel_praca.png") && ok;
    ok = shot (true, true, "etap3_panel_fala.png") && ok;
    for (int m = 0; m < 9; ++m)
        ok = shot (true, false, juce::String ("etap3_ekran_tryb_") + juce::String (m + 1).paddedLeft ('0', 2) + ".png", m, true) && ok;
    return ok ? 0 : 1;
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::String cmd = argc > 1 ? argv[1] : "--testy";
    if (cmd == "--zrzut")
        return makeScreenshots (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 2 ? argv[2] : "zrzuty"));
    return runTests (argc > 2 ? juce::String (argv[2]) : juce::String ("test_results_plugin.md"));
}
