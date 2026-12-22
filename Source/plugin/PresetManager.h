// Mateo Clipper Pro – presety: 16 fabrycznych (w kodzie) + presety użytkownika w
// Dokumenty/Mateo Clipper Pro/Presety/<kategoria>/<nazwa>.mcpreset (XML).
// Preset nie zmienia: obejścia oraz ustawień oversamplingu (odsłuch, eksport, faza) – to ustawienia sesji, nie brzmienia.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include <vector>

class PresetManager
{
public:
    struct Preset
    {
        juce::String name, category, description;
        bool factory = false;
        juce::File file;                                   // tylko presety użytkownika
        std::vector<std::pair<juce::String, float>> values; // id → wartość w jednostkach parametru
    };

    explicit PresetManager (juce::AudioProcessorValueTreeState&);

    static juce::File defaultUserFolder();
    static const juce::StringArray& presetParameterIds();  // parametry zapisywane w presecie
    static const std::vector<Preset>& factoryPresets();
    static juce::StringArray categories();                  // kategorie fabryczne (kolejność menu)

    void setUserFolder (const juce::File& f) { userFolder = f; refresh(); }
    juce::File getUserFolder() const { return userFolder; }
    void refresh();                                          // ponowne wczytanie presetów użytkownika

    const std::vector<Preset>& all() const { return presets; } // fabryczne, potem użytkownika
    int currentIndex() const;                                  // wg nazwy zapisanej w stanie (−1 = brak)
    bool isModified() const;                                   // bieżące ustawienia różnią się od presetu

    // wczytanie (z gestami hosta, jako jeden krok COFNIJ, jeśli podano wrappery)
    bool load (int index);
    void step (int direction);                                 // poprzedni / następny (z zawijaniem)
    bool saveUser (const juce::String& name, const juce::String& category, juce::String& error);
    bool deleteUser (int index);

    std::function<void()> beginGesture, endGesture;            // COFNIJ / PONÓW procesora

    static bool readPresetFile (const juce::File&, Preset& out);
    static juce::String sanitiseFileName (const juce::String&);

private:
    juce::AudioProcessorValueTreeState& apvts;
    juce::File userFolder;
    std::vector<Preset> presets;
};
