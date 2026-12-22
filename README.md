# Mateo Clipper Pro

**Mateo Audio** · masteringowy clipper harmoniczny i procesor transjentów · VST3, Windows x64 · C++17, JUCE 8.0.9, własny DSP w 64-bit double.

Stan: **wersja 1.0 – Etap 3 z 3 ukończony**: panel według zdjęć referencyjnych, presety, wyrównanie głośności, 10 trybów skali, testy, GitHub Actions.

![Panel](docs/screenshots/etap3_panel_praca.png)

*Zrzut z prawdziwego edytora (narzędzie `MateoClipperProNarzedzia --zrzut`, nie rysowany osobno), po 6 s sygnału testowego. Wszystkie liczby, wskazówki, słupki i krzywe pochodzą z silnika. Zrzuty wszystkich trybów skali: `docs/screenshots/etap3_ekran_tryb_01…09.png`.*

Instrukcja obsługi: **[INSTRUKCJA.md](INSTRUKCJA.md)**. Zmiany: **[CHANGELOG.md](CHANGELOG.md)**.

## Etap 3 – presety, wyrównanie głośności, tryby skali

- **Presety**: 16 fabrycznych w 5 kategoriach (Mastering, Głośność, Transjenty, Delikatnie, Specjalne), presety użytkownika w `Dokumenty/Mateo Clipper Pro/Presety/<kategoria>/*.mcpreset` (XML), ‹ › z zawijaniem, zapis z nazwą i kategorią, przeglądarka (menu), znacznik zmian `*`, wczytanie jako jeden krok COFNIJ. Preset nie zmienia obejścia ani oversamplingu. Kod: `Source/plugin/PresetManager.*`.
- **WYRÓWNAJ GŁOŚNOŚĆ**: odsłuch z głośnością surowego wejścia (LUFS 3 s, ±24 dB), mierniki bez korekty, przy renderowaniu offline zawsze wyłączone (test bit w bit), przy obejściu bez korekty.
- **10 trybów skali**: Klasyczna, Animowana, Logarytmiczna, Liniowa, VU, LUFS / EBU R128, K-14, Widmowa (FFT 4096), Szczytowa, Krzywa transferu. Nowe dane z silnika (RMS, VU wejścia, bufory widma i historii przycięcia) zapisywane bez blokad i alokacji.
- **Testy**: DSP (m.in. `wyrownanie_glosnosci`, `mierniki_etap3`), wtyczka (`presety`, `tryby_skali`). Wyniki: `docs/wyniki_testow/`.

## Etap 2 – panel 3U

- Panel rackowy według makiety i zdjęć referencyjnych: fotorealistyczne dźwignie, gałki i przyciski (render offline, `tools/render_assets`), podświetlane VU, pierścienie diod na gałkach, przyciski charakterystyk w prawej kolumnie, logo **MO**.
- COFNIJ / PONÓW, A | B | A→B, FALA, pokrętła na ekranie, suwaki na miernikach, MIKS RÓWNOLEGŁY 0–100 %, M / Δ / M.

---

## Etap 1 – silnik i parametry

| Obszar | Stan |
|---|---|
| Analiza i plan | `docs/ANALIZA_I_PLAN.md` – decyzje, sprzeczności spec/makieta, plan Etapów 2–3 |
| Tor sygnału | pełny, zgodnie z punktem 4 specyfikacji (kolejność Box Tone / anti-overshoot potwierdzona) |
| CLIPPER | WYŁ. / CLASSIC / MODERN / HARD, SUFIT 0…−24 dBFS, FILTR CLIP / LPF |
| GOLD | 0–100 %, pełny 6 dB / łagodny 2.5 dB, CLASSIC / MODERN, KOMP. UNITY |
| ALCHEMIA | 0–100 %, TRYB 1.0 / 2.0 (maks. 1 dB / 2 dB) |
| BOX TONE | FLAT / CLASSIC / MODERN, faza liniowa, filtr ultradźwiękowy, płasko < 1 kHz |
| DOSTROJENIE | trim wejścia/wyjścia ±12 dB, POŁĄCZ TRIM, przesunięcie |
| MIKS RÓWNOLEGŁY | SUCHY / MOKRY (−∞…0 dB), POWIĄŻ z przesunięciem, DELTA |
| OVERSAMPLING | faza liniowa / minimalna, HIGH / PRISTINE / EXTRA PRISTINE (4/8/16× lub 2/4/8×), osobno odsłuch i eksport, ANTI-OVERSHOOT |
| STEREO | POŁĄCZONY / L-P / M-S |
| OBEJŚCIE | parametr bypass hosta, przenikanie bez trzasków, bit w bit z latencją |
| Mierniki | szczyt L/P wejścia i wyjścia, LUFS M/S/I (BS.1770-4 / R128) wejścia i wyjścia, TRUE PEAK dBTP, PRZYCIĘCIE, anti-overshoot, Gold, Alchemia, Unity |
| ZEGAR CLIP | maks. obcięcie + czas z pozycji transportu DAW, RESET |
| Stan projektu | wszystkie parametry + klucze stanu (nazwa presetu, tryb skali, zoom mierników, wyrównanie głośności) |
| Okno | od Etapu 2: panel 3U wg makiety (patrz wyżej) |

Nie ma jeszcze (Etap 3): presetów i przeglądarki, wyrównania głośności, 9 pozostałych trybów skali, pełnej instrukcji.

## Wyniki testów (Etap 1)

Uruchomione lokalnie (Linux, GCC 13, ten sam kod i te same testy co w CI). W GitHub Actions (Windows, MSVC) te testy uruchamiają się automatycznie przed pakowaniem, a ich raporty trafiają do artefaktu:

- **Testy DSP: 22/22**, 399 sprawdzeń, 0 błędów → `docs/wyniki_testow/test_results_dsp.md`
- **Testy wtyczki (JUCE): 10/10**, 75 sprawdzeń, 0 błędów → `docs/wyniki_testow/test_results_plugin.md`

Najważniejsze pomiary:

| Test | Wynik |
|---|---|
| Krzywe Classic/Modern/Hard | zgodne ze wzorami (błąd < 10⁻¹²), HARD dokładnie liniowy do sufitu |
| True peak toru mokrego po anti-overshoot | ≤ sufit we wszystkich 72 konfiguracjach (6 fs × 2 fazy × 3 poziomy × 2 sufity); najgorzej −0.027 dB pod sufitem |
| Latencja zgłoszona = zmierzona | faza liniowa: co do próbki we wszystkich konfiguracjach; faza minimalna: ≤ 0.35 próbki |
| DELTA przy wyłączonych modułach | dokładnie 0 (wszystkie fs, fazy, poziomy, tryby stereo) |
| Suchy vs mokry (faza liniowa) | różnica −118 dBFS (44.1 kHz), −151 dBFS (96 kHz) |
| Obejście | bit w bit z latencją (float i double, parametr i obejście hosta) |
| Gold | maks. +6.00 / +2.50 dB, 0 dB przy suficie, Unity: +5.90 dB → 0.00 dB |
| Alchemia | maks. 1.00 dB (1.0) / 2.01 dB (2.0), bas 0.00 dB, poniżej progu wyjście = wejście |
| Box Tone | odchyłka < 0.05 dB poniżej 1 kHz, współczynniki symetryczne (faza liniowa) |
| LUFS (EBU Tech 3341, przypadki 1–5) | wszystkie w ±0.1 LU (np. −22.99 / −23.01) przy 44.1 i 48 kHz |
| True peak (BS.1770-4) | fs/4 z fazą 45°: −6.02 dBTP (oczekiwane −6.02) |
| Zegar Clip | 4.000 dB i 11.2500 s (oczekiwane 4.000 dB, 11.2500 s) przy 44.1/48/96 kHz |
| Alokacje w wątku audio | 0 (silnik: 600 bloków losowych zmian; processBlock: 400 bloków) |
| Losowa automatyzacja | ~2 mln próbek, sygnały skrajne (+20 dB, denormale, Nyquist), wszystkie wyjścia skończone |
| Filtr Clip | −11 do −20 dB energii harmonicznych powyżej 8 kHz; wyjście clippera nigdy ponad sufit |
| VU wyjścia | sinus RMS −18 dBFS → −18.01 dBFS, narastanie do 99 % w 299 ms (norma 300 ms) |
| Cofnij / ponów, A/B | cofanie i ponawianie gestów z okna, automatyka poza historią, A/B z A→B, zapis i odczyt w projekcie |
| Okno | render przy 1904×896, 1360×640 i 2720×1280 |

Aliasing (HARD, 12 dB obcinania, najsilniejszy prążek aliasingu w paśmie 20 Hz–20 kHz, dBc):

| Częstotliwość | 1× | 2× | 4× | 8× | 16× |
|---|---|---|---|---|---|
| 5000 Hz | −16.3 | −38.1 | −50.1 | −61.6 | −74.5 |
| 10000 Hz | −10.3 | −21.9 | −38.1 | −55.6 | −62.0 |
| 15000 Hz | −10.3 | −16.3 | −38.6 | −49.8 | −59.6 |

Obciążenie CPU silnika (jeden rdzeń, chmurowy Linux, wszystkie moduły aktywne): ok. 4–5 % przy 44.1 kHz / 4×, 11 % przy 16×, 14 % przy 96 kHz / 8×, 28 % przy 192 kHz / 8×.

## Pobranie gotowej wtyczki z GitHub Actions

1. Wrzuć cały folder projektu do repozytorium GitHub (razem z ukrytym folderem `.github`).
2. Zakładka **Actions** → workflow **Budowa Mateo Clipper Pro** uruchomi się sam po pushu (albo ręcznie: *Run workflow*).
3. Po zakończeniu (zielony znaczek) pobierz artefakt **MateoClipperPro-VST3-Windows-x64**. Zawiera `Mateo Clipper Pro.vst3`, README, INSTRUKCJĘ, CHANGELOG, wyniki testów z Windows i zrzuty ekranu z Windows.

Instalacja i pierwsze uruchomienie w Cubase: `INSTRUKCJA.md`.

## Budowanie lokalnie (opcjonalnie)

```
cmake -S . -B build -A x64            # JUCE 8.0.9 pobiera się automatycznie
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Opcje: `-DJUCE_DIR=ścieżka` (lokalny JUCE), `-DMATEO_BUILD_PLUGIN=OFF` (same testy DSP, bez JUCE).

## Struktura

```
Source/dsp/        silnik DSP (bez JUCE): Engine, Oversampling, Curves, Alchemia, BoxTone,
                   AntiOvershoot, Meters (LUFS, true peak), Interpolator, FirDesign, FFT
Source/plugin/     procesor JUCE, stałe identyfikatory (ParamIDs.h), okno (PluginEditor)
Source/plugin/gui/ panel 3U: motyw i paleta, logo MO, gałki/dźwignie/diody, VU, ekran, zegar
tests/             testy DSP (własny mini-framework, raport Markdown, licznik alokacji)
tools/             testy procesora wtyczki + generator zrzutów ekranu prawdziwego edytora
Resources/         czcionki Barlow i Barlow Condensed (OFL), logo MO (SVG)
docs/              analiza i plan, makieta, zrzuty ekranu, wyniki testów
.github/workflows/ GitHub Actions: kompilacja → testy → pakowanie
```

## Identyfikacja wtyczki

- Nazwa: Mateo Clipper Pro, producent: Mateo Audio
- PLUGIN_CODE: `Mclp`, PLUGIN_MANUFACTURER_CODE: `Mteo` (zmiana w jednym miejscu: `CMakeLists.txt`)
- Kategoria VST3: Fx | Dynamics | Distortion

## Licencje

Czcionki Barlow i Barlow Condensed: SIL Open Font License 1.1 (`Resources/fonts/OFL-Barlow.txt`), osadzone we wtyczce. JUCE 8: licencja JUCE (AGPLv3 lub komercyjna) – przed dystrybucją wtyczki sprawdź warunki licencji JUCE dla swojego przypadku.

## Grafika elementów sprzętowych

Dźwignie, gałki i przycisk RESET są renderowane skryptem `tools/render_assets/render_assets.py` (numpy + Pillow) do `Resources/images/hw/`.
Gotowe PNG są w repozytorium, więc kompilacja ich nie wymaga. Po zmianie skryptu: `python3 tools/render_assets/render_assets.py Resources/images/hw`.
