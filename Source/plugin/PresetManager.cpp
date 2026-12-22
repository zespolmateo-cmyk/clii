#include "PresetManager.h"
#include "ParamIDs.h"
#include <map>

namespace ids = mateo::ids;

namespace
{
juce::String pl (const char* s) { return juce::String::fromUTF8 (s); }

// Wartości domyślne parametrów zapisywanych w presecie (jednostki parametru; wybory = indeks).
const std::map<juce::String, float>& baseValues()
{
    static const std::map<juce::String, float> v {
        { ids::inTrim, 0.0f },   { ids::outTrim, 0.0f },   { ids::trimLink, 0.0f },     { ids::trimOffset, 0.0f },
        { ids::clipMode, 1.0f }, { ids::ceiling, 0.0f },   { ids::clipFilter, 0.0f },
        { ids::gold, 0.0f },     { ids::goldRange, 0.0f }, { ids::goldCharacter, 1.0f }, { ids::goldUnity, 0.0f },
        { ids::alchemy, 0.0f },  { ids::alchemyMode, 0.0f },
        { ids::boxOn, 0.0f },    { ids::boxMode, 0.0f },
        { ids::dry, -60.0f },    { ids::wet, 0.0f },       { ids::mixLink, 0.0f },      { ids::mixOffset, 0.0f }, { ids::delta, 0.0f },
        { ids::antiOvershoot, 1.0f }, { ids::stereoMode, 0.0f },
        { ids::dryMute, 0.0f },  { ids::wetMute, 0.0f },   { ids::mix, 100.0f },
    };
    return v;
}

PresetManager::Preset makeFactory (const char* name, const char* category, const char* description,
                                   std::initializer_list<std::pair<const char*, float>> overrides)
{
    PresetManager::Preset p;
    p.name = pl (name);
    p.category = pl (category);
    p.description = pl (description);
    p.factory = true;
    auto vals = baseValues();
    for (auto& [id, v] : overrides)
    {
        jassert (vals.count (id) == 1);
        vals[id] = v;
    }
    for (const auto& id : PresetManager::presetParameterIds())
        p.values.emplace_back (id, vals.at (id));
    return p;
}
} // namespace

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& s) : apvts (s), userFolder (defaultUserFolder())
{
    refresh();
}

juce::File PresetManager::defaultUserFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
        .getChildFile ("Mateo Clipper Pro").getChildFile ("Presety");
}

const juce::StringArray& PresetManager::presetParameterIds()
{
    static const juce::StringArray list = [] {
        juce::StringArray a;
        for (auto* id : ids::allParameterIds)
        {
            const juce::String s (id);
            if (s == ids::bypass || s == ids::osLive || s == ids::osRender || s == ids::osPhase) continue;
            a.add (s);
        }
        return a;
    }();
    return list;
}

juce::StringArray PresetManager::categories()
{
    return { pl ("Mastering"), pl ("Głośność"), pl ("Transjenty"), pl ("Delikatnie"), pl ("Specjalne") };
}

const std::vector<PresetManager::Preset>& PresetManager::factoryPresets()
{
    // Wartości ustalone w Etapie 3 (opisane w INSTRUKCJA.md). Wybory: tryb clippera 0 WYŁ. 1 CLASSIC 2 MODERN 3 HARD,
    // charakter Gold 0 CLASSIC 1 MODERN, zakres Gold 0 PEŁNY 1 ŁAGODNY, tryb Alchemii 0 = 1.0, 1 = 2.0, Box Tone 0 FLAT 1 CLASSIC 2 MODERN.
    static const std::vector<Preset> list {
        makeFactory ("01 Domyślny master", "Mastering", "Punkt wyjścia: CLASSIC, sufit 0.0 dBFS, anti-overshoot.", {}),
        makeFactory ("02 Przezroczysty sufit", "Mastering", "MODERN z filtrem clip – najmniej słyszalne obcinanie szczytów.",
                     { { ids::clipMode, 2 }, { ids::ceiling, -0.3f }, { ids::clipFilter, 1 } }),
        makeFactory ("03 Ciepły master", "Mastering", "CLASSIC, Gold CLASSIC 35 %, Box Tone CLASSIC.",
                     { { ids::inTrim, 1.5f }, { ids::ceiling, -0.5f }, { ids::gold, 35 }, { ids::goldCharacter, 0 },
                       { ids::boxOn, 1 }, { ids::boxMode, 1 } }),
        makeFactory ("04 Nowoczesny pop", "Mastering", "MODERN, Gold MODERN 40 %, Alchemia 2.0, Box Tone MODERN.",
                     { { ids::inTrim, 2.5f }, { ids::clipMode, 2 }, { ids::ceiling, -0.3f }, { ids::gold, 40 },
                       { ids::alchemy, 25 }, { ids::alchemyMode, 1 }, { ids::boxOn, 1 }, { ids::boxMode, 2 } }),
        makeFactory ("05 Głośny i czysty", "Głośność", "+4 dB w clipper MODERN z filtrem, Gold z KOMP. UNITY.",
                     { { ids::inTrim, 4.0f }, { ids::clipMode, 2 }, { ids::ceiling, -0.3f }, { ids::clipFilter, 1 },
                       { ids::gold, 30 }, { ids::goldUnity, 1 }, { ids::alchemy, 20 } }),
        makeFactory ("06 Maksymalna głośność", "Głośność", "+7 dB, HARD z filtrem, Gold 60 %, Alchemia 2.0 – bardzo głośno.",
                     { { ids::inTrim, 7.0f }, { ids::clipMode, 3 }, { ids::ceiling, -0.5f }, { ids::clipFilter, 1 },
                       { ids::gold, 60 }, { ids::alchemy, 40 }, { ids::alchemyMode, 1 } }),
        makeFactory ("07 Streaming −14 LUFS", "Głośność", "Sufit −1.0 dBFS (zapas true peak dla platform), umiarkowany clipping.",
                     { { ids::inTrim, 1.0f }, { ids::clipMode, 2 }, { ids::ceiling, -1.0f }, { ids::gold, 20 }, { ids::alchemy, 15 } }),
        makeFactory ("08 Klub / EDM", "Głośność", "+5 dB, HARD, Gold MODERN 50 %, Box Tone MODERN.",
                     { { ids::inTrim, 5.0f }, { ids::clipMode, 3 }, { ids::ceiling, -0.2f }, { ids::gold, 50 },
                       { ids::alchemy, 30 }, { ids::alchemyMode, 1 }, { ids::boxOn, 1 }, { ids::boxMode, 2 } }),
        makeFactory ("09 Kontrola transjentów perkusji", "Transjenty", "CLASSIC bez filtra: ścina wierzchołki stopy i werbla.",
                     { { ids::inTrim, 3.0f }, { ids::ceiling, -0.3f } }),
        makeFactory ("10 Miękkie kolano", "Transjenty", "CLASSIC z filtrem clip i lekkim Gold CLASSIC – łagodne zaokrąglenie.",
                     { { ids::inTrim, 2.0f }, { ids::ceiling, -0.5f }, { ids::clipFilter, 1 }, { ids::gold, 25 }, { ids::goldCharacter, 0 } }),
        makeFactory ("11 Twarde cięcie HARD", "Transjenty", "HARD bez filtra – najostrzejsze cięcie, najwięcej harmonicznych.",
                     { { ids::inTrim, 3.0f }, { ids::clipMode, 3 }, { ids::ceiling, -0.3f } }),
        makeFactory ("12 Akustyka i jazz", "Delikatnie", "Ledwie dotknięte szczyty, Gold ŁAGODNY 15 %.",
                     { { ids::inTrim, 0.5f }, { ids::ceiling, -0.5f }, { ids::clipFilter, 1 }, { ids::gold, 15 }, { ids::goldRange, 1 } }),
        makeFactory ("13 Klasyka i dynamika", "Delikatnie", "MODERN z filtrem, sufit −1.0 dBFS, bez podbić – tylko bezpiecznik.",
                     { { ids::clipMode, 2 }, { ids::ceiling, -1.0f }, { ids::clipFilter, 1 } }),
        makeFactory ("14 Wokal na przodzie", "Delikatnie", "MODERN, Gold MODERN ŁAGODNY 30 % – więcej obecności cichych partii.",
                     { { ids::inTrim, 1.5f }, { ids::clipMode, 2 }, { ids::ceiling, -0.3f }, { ids::gold, 30 }, { ids::goldRange, 1 } }),
        makeFactory ("15 Równoległy klej", "Specjalne", "HARD +6 dB zmiksowany równolegle 45 % z wejściem.",
                     { { ids::inTrim, 6.0f }, { ids::clipMode, 3 }, { ids::ceiling, -3.0f }, { ids::gold, 40 }, { ids::mix, 45 } }),
        makeFactory ("16 Odsłuch różnicy (DELTA)", "Specjalne", "Jak „05 Głośny i czysty”, z DELTA: słychać tylko to, co clipper zmienia.",
                     { { ids::inTrim, 4.0f }, { ids::clipMode, 2 }, { ids::ceiling, -0.3f }, { ids::clipFilter, 1 },
                       { ids::gold, 30 }, { ids::goldUnity, 1 }, { ids::alchemy, 20 }, { ids::delta, 1 } }),
    };
    return list;
}

juce::String PresetManager::sanitiseFileName (const juce::String& s)
{
    auto t = s.trim();
    for (auto c : juce::String ("\\/:*?\"<>|"))
        t = t.replaceCharacter (c, '_');
    return t.substring (0, 80);
}

bool PresetManager::readPresetFile (const juce::File& f, Preset& out)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr || ! xml->hasTagName ("MateoClipperProPreset")) return false;
    out = {};
    out.name = xml->getStringAttribute ("name", f.getFileNameWithoutExtension());
    out.category = xml->getStringAttribute ("category", pl ("Użytkownika"));
    out.description = xml->getStringAttribute ("description");
    out.file = f;
    for (auto* e : xml->getChildWithTagNameIterator ("PARAM"))
    {
        const auto id = e->getStringAttribute ("id");
        if (presetParameterIds().contains (id))
            out.values.emplace_back (id, (float) e->getDoubleAttribute ("value"));
    }
    return ! out.values.empty();
}

void PresetManager::refresh()
{
    presets = factoryPresets();
    std::vector<Preset> user;
    if (userFolder.isDirectory())
        for (const auto& f : userFolder.findChildFiles (juce::File::findFiles, true, "*.mcpreset"))
        {
            Preset p;
            if (readPresetFile (f, p)) user.push_back (std::move (p));
        }
    std::sort (user.begin(), user.end(), [] (const Preset& a, const Preset& b) {
        return a.category != b.category ? a.category.compareNatural (b.category) < 0 : a.name.compareNatural (b.name) < 0;
    });
    for (auto& p : user) presets.push_back (std::move (p));
}

int PresetManager::currentIndex() const
{
    const auto name = apvts.state.getProperty (ids::state::presetName).toString();
    for (int i = 0; i < (int) presets.size(); ++i)
        if (presets[(size_t) i].name == name) return i;
    return -1;
}

bool PresetManager::isModified() const
{
    const int i = currentIndex();
    if (i < 0) return true;
    for (const auto& [id, v] : presets[(size_t) i].values)
        if (auto* p = apvts.getParameter (id))
        {
            const float cur = p->convertFrom0to1 (p->getValue());
            const float want = p->convertFrom0to1 (p->convertTo0to1 (v));  // zaokrąglenie do kroku parametru
            if (std::abs (cur - want) > 1.0e-3f * juce::jmax (1.0f, std::abs (want))) return true;
        }
    return false;
}

bool PresetManager::load (int index)
{
    if (index < 0 || index >= (int) presets.size()) return false;
    const auto& pr = presets[(size_t) index];
    if (beginGesture) beginGesture();
    for (const auto& [id, v] : pr.values)
        if (auto* p = apvts.getParameter (id))
        {
            const float n = p->convertTo0to1 (v);
            if (std::abs (p->getValue() - n) < 1.0e-7f) continue;
            p->beginChangeGesture();
            p->setValueNotifyingHost (n);
            p->endChangeGesture();
        }
    if (endGesture) endGesture();
    apvts.state.setProperty (ids::state::presetName, pr.name, nullptr);
    return true;
}

void PresetManager::step (int direction)
{
    if (presets.empty()) return;
    int i = currentIndex();
    const int n = (int) presets.size();
    i = i < 0 ? (direction > 0 ? 0 : n - 1) : ((i + direction) % n + n) % n;
    load (i);
}

bool PresetManager::saveUser (const juce::String& nameIn, const juce::String& categoryIn, juce::String& error)
{
    const auto name = nameIn.trim();
    auto category = categoryIn.trim();
    if (name.isEmpty()) { error = pl ("Podaj nazwę presetu."); return false; }
    if (category.isEmpty()) category = pl ("Użytkownika");
    for (const auto& f : factoryPresets())
        if (f.name == name) { error = pl ("Ta nazwa należy do presetu fabrycznego – wybierz inną."); return false; }

    auto dir = userFolder.getChildFile (sanitiseFileName (category));
    if (! dir.createDirectory()) { error = pl ("Nie można utworzyć folderu: ") + dir.getFullPathName(); return false; }
    auto file = dir.getChildFile (sanitiseFileName (name) + ".mcpreset");

    juce::XmlElement xml ("MateoClipperProPreset");
    xml.setAttribute ("version", 1);
    xml.setAttribute ("name", name);
    xml.setAttribute ("category", category);
    for (const auto& id : presetParameterIds())
        if (auto* p = apvts.getParameter (id))
        {
            auto* e = xml.createNewChildElement ("PARAM");
            e->setAttribute ("id", id);
            e->setAttribute ("value", (double) p->convertFrom0to1 (p->getValue()));
        }
    if (! xml.writeTo (file)) { error = pl ("Nie można zapisać pliku: ") + file.getFullPathName(); return false; }
    apvts.state.setProperty (ids::state::presetName, name, nullptr);
    refresh();
    return true;
}

bool PresetManager::deleteUser (int index)
{
    if (index < 0 || index >= (int) presets.size() || presets[(size_t) index].factory) return false;
    const bool ok = presets[(size_t) index].file.deleteFile();
    refresh();
    return ok;
}
