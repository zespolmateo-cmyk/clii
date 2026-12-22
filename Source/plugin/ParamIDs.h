// Mateo Clipper Pro – STAŁE identyfikatory parametrów i kluczy stanu.
//
// UWAGA: identyfikatorów NIE WOLNO zmieniać ani usuwać (automatyka, presety, stare projekty Cubase).
// Nowe parametry dopisujemy na końcu listy. Test `identyfikatory_parametrow` pilnuje tej listy.
#pragma once

namespace mateo::ids
{
// DOSTROJENIE
inline constexpr const char* inTrim        = "in_trim";
inline constexpr const char* outTrim       = "out_trim";
inline constexpr const char* trimLink      = "trim_link";
inline constexpr const char* trimOffset    = "trim_offset";
// CLIPPER
inline constexpr const char* clipMode      = "clip_mode";
inline constexpr const char* ceiling       = "ceiling";
inline constexpr const char* clipFilter    = "clip_filter";
// GOLD
inline constexpr const char* gold          = "gold";
inline constexpr const char* goldRange     = "gold_range";
inline constexpr const char* goldCharacter = "gold_char";
inline constexpr const char* goldUnity     = "gold_unity";
// ALCHEMIA
inline constexpr const char* alchemy       = "alchemy";
inline constexpr const char* alchemyMode   = "alchemy_mode";
// BOX TONE
inline constexpr const char* boxOn         = "box_on";
inline constexpr const char* boxMode       = "box_mode";
// MIKS RÓWNOLEGŁY
inline constexpr const char* dry           = "dry";
inline constexpr const char* wet           = "wet";
inline constexpr const char* mixLink       = "mix_link";
inline constexpr const char* mixOffset     = "mix_offset";
inline constexpr const char* delta         = "delta";
// OVERSAMPLING
inline constexpr const char* osPhase       = "os_phase";
inline constexpr const char* osLive        = "os_live";
inline constexpr const char* osRender      = "os_render";
inline constexpr const char* antiOvershoot = "anti_overshoot";
// STEREO
inline constexpr const char* stereoMode    = "stereo_mode";
// OBEJŚCIE (parametr bypass hosta)
inline constexpr const char* bypass        = "bypass";
// Dopisane w Etapie 2 (na końcu listy): wyciszenie toru suchego / mokrego (przyciski M)
inline constexpr const char* dryMute       = "dry_mute";
inline constexpr const char* wetMute       = "wet_mute";
inline constexpr const char* mix           = "mix";       // MIKS RÓWNOLEGŁY 0–100 %

inline constexpr const char* allParameterIds[] = {
    inTrim, outTrim, trimLink, trimOffset, clipMode, ceiling, clipFilter,
    gold, goldRange, goldCharacter, goldUnity, alchemy, alchemyMode, boxOn, boxMode,
    dry, wet, mixLink, mixOffset, delta, osPhase, osLive, osRender, antiOvershoot,
    stereoMode, bypass, dryMute, wetMute, mix
};

// Klucze stanu (nie są parametrami automatyki), zapisywane w projekcie.
namespace state
{
inline constexpr const char* rootType      = "MateoClipperPro";
inline constexpr const char* version       = "stateVersion";
inline constexpr const char* presetName    = "presetName";
inline constexpr const char* scaleMode     = "scaleMode";     // 0–9, TRYB SKALI ekranu
inline constexpr const char* meterZoomIn   = "meterZoomIn";
inline constexpr const char* meterZoomOut  = "meterZoomOut";
inline constexpr const char* screenWave    = "screenWave";    // przycisk FALA: przebieg w czasie zamiast krzywej
inline constexpr const char* loudnessMatch = "loudnessMatch"; // WYRÓWNAJ GŁOŚNOŚĆ (Etap 3)
inline constexpr const char* abState       = "abState";       // A/B: węzeł z ustawieniami A i B
inline constexpr const char* vuReference   = "vuReference";   // poziom odniesienia 0 VU (dBFS RMS sinusa)
} // namespace state

inline constexpr int kStateVersion = 1;
inline constexpr int kDefaultScaleMode = 9; // Krzywa transferu
inline constexpr double kDefaultVuReference = -18.0;
} // namespace mateo::ids
