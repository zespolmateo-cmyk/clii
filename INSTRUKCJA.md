# Mateo Clipper Pro – instrukcja (wersja 1.0)

Masteringowy clipper harmoniczny i procesor tranzjentów, VST3 dla Windows x64 (Cubase 15). Silnik liczy w 64-bitowej precyzji, wszystkie wartości na ekranie pochodzą z prawdziwego sygnału.

## 1. Instalacja (Windows x64)

1. Pobierz artefakt **MateoClipperPro-VST3-Windows-x64** z zakładki Actions w repozytorium.
2. Rozpakuj i skopiuj cały folder **`Mateo Clipper Pro.vst3`** do:
   `C:\Program Files\Common Files\VST3\`
   (to folder, nie pojedynczy plik – kopiuj go w całości).
3. Uruchom Cubase 15.

## 2. Cubase 15

1. Studio → **VST Plug-in Manager** → jeśli wtyczki nie ma na liście, kliknij *Rescan All*.
2. Wtyczka jest w kategorii **Dynamics** (producent **Mateo Audio**).
3. Wstaw ją jako insert na ścieżce, grupie lub na sumie.
4. Latencja jest zgłaszana do Cubase i kompensowana automatycznie (ok. 7 ms przy 44.1/48 kHz z ustawieniami domyślnymi). Przy nagrywaniu z odsłuchem przez wtyczkę użyj *Constrain Delay Compensation* albo wyłącz wtyczkę na czas nagrania.
5. Eksport (Audio Mixdown) używa ustawienia **Oversampling – eksport**. Latencja jest taka sama dla odsłuchu i eksportu, więc plik nie jest przesunięty. **WYRÓWNAJ GŁOŚNOŚĆ jest przy eksporcie zawsze wyłączone.**
6. Precyzja 64-bit (Studio Setup → Audio System → Processing Precision) jest obsługiwana bezpośrednio.

Sprawdzenie po instalacji (zalecane): wstaw wtyczkę na ścieżkę z muzyką, ustaw clipper WYŁ., Gold i Alchemię na 0 i włącz Δ (DELTA) – powinna być cisza.

## 3. Panel

### Nagłówek
- **‹ ›** – poprzedni / następny preset (z zawijaniem). Pole obok pokazuje nazwę presetu; **\*** oznacza, że ustawienia zmieniono po wczytaniu.
- **Dyskietka** – zapis bieżących ustawień jako preset użytkownika (nazwa + kategoria).
- **COFNIJ / PONÓW** – cofa zmiany zrobione w oknie wtyczki (także wczytanie presetu, jednym krokiem). Automatyka z Cubase nie trafia do historii.
- **A | B | A→B** – na starcie A i B są zsynchronizowane. Pierwsze kliknięcie B rozdziela je; od tej chwili każde pamięta własne ustawienia (oversampling i obejście nie przełączają się z A/B). A→B kopiuje A do B. Stan zapisuje się w projekcie.
- **WYRÓWNAJ GŁOŚNOŚĆ** – patrz punkt 6.
- **PRESETY** – przeglądarka (punkt 5).

### Wskaźniki VU
- **REDUKCJA SZCZYTÓW** (0–12 dB): łączna redukcja (clipper + anti-overshoot).
- **POZIOM WYJŚCIOWY VU**: skala VU, balistyka 300 ms. **Śruba zera** pod wskaźnikiem ustawia odniesienie 0 VU = −20 / −18 / −14 / −12 dBFS (domyślnie −18). Tarcze są podświetlane.

### Ekran główny
- Góra: **PRZYCIĘCIE** (dB) i **TRUE PEAK** (maksimum od resetu, dBTP). **TRYB SKALI** wybiera zawartość środka (punkt 4).
- Po bokach: mierniki wejścia (lewy) i wyjścia (prawy) z linią sufitu, LUFS krótkoterminowe, szczyt wejścia i true peak. Dwuklik na mierniku powiększa skalę do +6…−12 dB.
- **Suwaki na miernikach**: lewy = WEJŚCIE TRIM, prawy = WYJŚCIE TRIM (±12 dB, dwuklik = 0).
- **Pokrętła GOLD (lewa strona) i ALCHEMIA (prawa strona)** – to samo co duże gałki w sekcjach.
- **FALA** (przycisk między GOLD a ALCHEMIĄ): przebieg ostatnich 3 s – jasna linia = szczyt na wejściu clippera, pole = szczyt wyjścia, niebieska linia CLIP = sufit. Wybranie trybu skali wyłącza FALĘ.

### Prawa kolumna
- **Bypass** – obejście hosta (to samo co bypass w Cubase). Bez trzasków; wyjście bit w bit równe wejściu (z latencją). Napis świeci na złoto, gdy obejście jest aktywne.
- **BOX TONE / CLIPPER / GOLD** – przyciski z krzywą charakterystyki; kliknięcie przełącza tryb, nazwa trybu jest pod przyciskiem, przycisk świeci, gdy moduł pracuje:
  BOX TONE: WYŁ. → FLAT → CLASSIC → MODERN; CLIPPER: WYŁ. → CLASSIC → MODERN → HARD (narożnik **LPF** = FILTR CLIP); GOLD: CLASSIC / MODERN.
- **ZEGAR CLIP**: **MAKS. CLIP** – największe obcięcie od resetu, **MIN:SEK** – miejsce w utworze (z transportu Cubase). **RESET** zeruje.

### Obsługa
- Gałki i suwaki: przeciągnij w górę/w dół (Ctrl = precyzyjnie), kółko myszy, dwuklik lub Alt + klik = wartość domyślna.
- **Diody wokół gałek** pokazują nastawę: od zielonych (mało) przez żółte do czerwonych (dużo); przy trimach świecą od środka.
- Dźwignie: kliknij, aby przełączyć (góra = włączone; TRYB ALCHEMII: góra 2.0, dół 1.0). Diody z napisem też są klikalne.
- Okno jest skalowalne (prawy dolny róg), proporcje stałe. Najedź na element, aby zobaczyć podpowiedź.

## 4. Tryby skali ekranu

Wybór: przycisk **TRYB SKALI** na górze ekranu. Zapisywany w projekcie.

| # | Tryb | Co pokazuje |
|---|------|-------------|
| 1 | Klasyczna (szczyty dBFS) | Poziome mierniki szczytów WEJ./WYJ. L i P (−36…+6 dBFS) z podtrzymaniem 1,5 s i pasek PRZYCIĘCIA. Klik = reset podtrzymań. |
| 2 | Animowana | Przycięcie clippera w czasie (0–12 dB, ostatnie 3 s). |
| 3 | Logarytmiczna | Przebieg szczytów w skali −60…+6 dBFS: wejście (linia) i wyjście (pole), linia sufitu. |
| 4 | Liniowa | Obwiednia ± w amplitudzie liniowej (1 = 0 dBFS): wejście (linia), wyjście (pole). |
| 5 | VU / Analogowa | Poziom VU wejścia i wyjścia (balistyka 300 ms) względem odniesienia ze śruby zera. |
| 6 | LUFS / EBU R128 | M (400 ms), S (3 s), I (zintegrowana) dla wejścia i wyjścia oraz historia S z 60 s, linia −14 LUFS. Klik = reset zintegrowanej. |
| 7 | K-System (K-14) | RMS wejścia i wyjścia; 0 = −14 dBFS RMS, zielony < 0, żółty do +4, czerwony powyżej. |
| 8 | Widmowa (FFT) | Widmo 20 Hz–20 kHz (FFT 4096, okno Hanna): wyjście złote, wejście szare. |
| 9 | Szczytowa (Peak) | TRUE PEAK MAKS., szczyt próbkowy wyjścia, PLR (true peak − LUFS zintegrowane) i pasek true peak. Klik = reset. |
| 10 | Krzywa transferu | GOLD + kolano clippera względem sufitu; złoty punkt to bieżący poziom wejścia. |

## 5. Presety

**PRESETY** otwiera menu: presety fabryczne (w kategoriach), presety użytkownika, **Zapisz jako…**, **Usuń bieżący preset użytkownika**, **Otwórz folder presetów**, **Odśwież listę**.

- Presety użytkownika: `Dokumenty\Mateo Clipper Pro\Presety\<kategoria>\<nazwa>.mcpreset` (XML – można je kopiować na inny komputer).
- Preset **nie zmienia** obejścia ani ustawień oversamplingu (to ustawienia sesji). Nazw fabrycznych nie można nadpisać.
- Nazwa bieżącego presetu zapisuje się w projekcie Cubase.

### Presety fabryczne

Domyślnie (jeśli nie podano inaczej): trimy 0 dB, CLASSIC, sufit 0.0 dBFS, filtr clip wył., Gold 0 %, zakres PEŁNY, charakter MODERN, Alchemia 0 % (1.0), Box Tone wył. (FLAT), SUCHY −∞, MOKRY 0 dB, MIKS 100 %, ANTI-OVERSHOOT wł., stereo POŁĄCZONY.

| Preset | Kategoria | Ustawienia |
|--------|-----------|------------|
| 01 Domyślny master | Mastering | wartości domyślne |
| 02 Przezroczysty sufit | Mastering | MODERN, sufit −0.3, filtr clip |
| 03 Ciepły master | Mastering | wejście +1.5, sufit −0.5, Gold 35 % CLASSIC, Box Tone CLASSIC |
| 04 Nowoczesny pop | Mastering | wejście +2.5, MODERN, sufit −0.3, Gold 40 %, Alchemia 25 % (2.0), Box Tone MODERN |
| 05 Głośny i czysty | Głośność | wejście +4, MODERN, sufit −0.3, filtr clip, Gold 30 % + KOMP. UNITY, Alchemia 20 % |
| 06 Maksymalna głośność | Głośność | wejście +7, HARD, sufit −0.5, filtr clip, Gold 60 %, Alchemia 40 % (2.0) |
| 07 Streaming −14 LUFS | Głośność | wejście +1, MODERN, sufit −1.0, Gold 20 %, Alchemia 15 % |
| 08 Klub / EDM | Głośność | wejście +5, HARD, sufit −0.2, Gold 50 %, Alchemia 30 % (2.0), Box Tone MODERN |
| 09 Kontrola transjentów perkusji | Transjenty | wejście +3, CLASSIC, sufit −0.3 |
| 10 Miękkie kolano | Transjenty | wejście +2, sufit −0.5, filtr clip, Gold 25 % CLASSIC |
| 11 Twarde cięcie HARD | Transjenty | wejście +3, HARD, sufit −0.3 |
| 12 Akustyka i jazz | Delikatnie | wejście +0.5, sufit −0.5, filtr clip, Gold 15 % ŁAGODNY |
| 13 Klasyka i dynamika | Delikatnie | MODERN, sufit −1.0, filtr clip |
| 14 Wokal na przodzie | Delikatnie | wejście +1.5, MODERN, sufit −0.3, Gold 30 % ŁAGODNY |
| 15 Równoległy klej | Specjalne | wejście +6, HARD, sufit −3.0, Gold 40 %, MIKS 45 % |
| 16 Odsłuch różnicy (DELTA) | Specjalne | jak 05, z DELTA (słychać tylko to, co clipper zmienia) |

Presety głośnościowe podnoszą poziom – porównuj je z obejściem przy włączonym WYRÓWNAJ GŁOŚNOŚĆ.

## 6. WYRÓWNAJ GŁOŚNOŚĆ (tylko odsłuch)

- Po włączeniu wyjście wtyczki jest grane z tą samą głośnością (LUFS krótkoterminowe, 3 s) co surowe wejście. Dzięki temu porównanie z obejściem, A/B i presetami słyszysz jako różnicę brzmienia, a nie głośności.
- Przycisk pokazuje bieżącą korektę, np. „WYRÓWNAJ −4.2 dB” (zakres ±24 dB, płynnie).
- **Mierniki pokazują wyjście bez tej korekty** – czyli to, co trafi do pliku.
- **Przy eksporcie (render offline) korekta jest zawsze wyłączona.** Przy eksporcie w czasie rzeczywistym (Real-Time Export) Cubase gra jak przy odsłuchu – wtedy wyłącz przycisk przed eksportem.
- Przy obejściu korekty nie ma (słychać czyste wejście).

## 7. Moduły

### DOSTROJENIE
- **WEJŚCIE / WYJŚCIE** (±12 dB). **POŁĄCZ TRIM**: +1 dB na wejściu = −1 dB na wyjściu; gałka WYJŚCIE (albo Shift + WEJŚCIE) zmienia wtedy przesunięcie.

### CLIPPER
- **Tryb** (przycisk w prawej kolumnie): WYŁ. (sufit nieaktywny), CLASSIC (kolano od −3 dB), MODERN (kolano od −6 dB, łagodniej), HARD (liniowo do sufitu).
- **SUFIT** (0…−24 dBFS). Gold i Alchemia pracują względem sufitu.
- **FILTR CLIP / LPF**: wygładza redukcję clippera – mniej ostrych harmonicznych; sufit trzyma dalej sam clipper.

### GOLD
- Podbicie cichych partii próbka po próbce, wygasające do 0 dB przy suficie: szczyty zostają, rośnie gęstość i sustain.
- **Charakter** (przycisk): CLASSIC (gęściej) lub MODERN (przejrzyściej).
- **ZAKRES** PEŁNY (do 6 dB) / ŁAGODNY (do 2.5 dB) – parametr „Zakres Gold” w Cubase (automatyka / ogólny edytor) i w presetach.
- **KOMP. UNITY**: ścisza tor mokry o przyrost głośności z Gold.

### ALCHEMIA
- Gdy sygnał zbliża się do sufitu (od −6 dB), tłumi środek i górę: do ok. 1 dB (TRYB 1.0) lub 2 dB (TRYB 2.0).

### BOX TONE (faza liniowa, płasko poniżej 1 kHz)
- **FLAT**: tylko filtr ultradźwiękowy. **CLASSIC**: łagodny LPF (−0.5 dB przy 10 kHz, −1.6 dB przy 20 kHz). **MODERN**: +1 dB od ok. 8 kHz + lekki LPF.

### MIKS RÓWNOLEGŁY
- **Gałka 0–100 %**: przenikanie wejścia (0 %, wyrównanego w czasie) i wyniku sekcji SUCHY/MOKRY (100 %).
- **Suwaki SUCHY / MOKRY** (−∞…0 dB, wartość na nasadce). Suchy jest bez oversamplingu i opóźniony dokładnie o latencję.
- **Ogniwa** = POWIĄŻ (klasyczny miks; Shift + MOKRY zmienia przesunięcie suchego).
- **M / Δ / M**: wycisz suchy, DELTA (różnica przetworzony − wejściowy), wycisz mokry.

### STEREO + OVERSAMPLING
- **STEREO**: POŁĄCZONY / L / P / M / S.
- **ODSŁUCH / EKSPORT**: HIGH 4× / PRISTINE 8× / EXTRA PRISTINE 16× (przy 88.2 kHz i wyżej 2× / 4× / 8×).
- **FAZA**: LINIOWA lub MINIMALNA (krótsza latencja).
- **ANTI-OVERSHOOT**: szczyty (także międzypróbkowe) nie wychodzą ponad sufit. Zostaw włączony do masteringu.

## 8. Porady

**Mastering:** zacznij od „01 Domyślny master” albo „02 Przezroczysty sufit”, sufit −0.3…−1.0 dBFS, eksport EXTRA PRISTINE. Podnoś trim wejścia, aż PRZYCIĘCIE pokazuje 1–2 dB w najgłośniejszych miejscach. Gold 20–45 % (ŁAGODNY) dla gęstości, Alchemia 20–40 % (2.0), jeśli góra robi się ostra. Porównuj z obejściem przy włączonym WYRÓWNAJ GŁOŚNOŚĆ. Tryb „LUFS / EBU R128” i „Szczytowa” pokażą głośność i zapas true peak.

**Wokal i chórki:** MODERN, sufit kilka dB poniżej szczytów, POŁĄCZ TRIM. MIKS 50–70 % zachowuje transjenty spółgłosek. DELTA pokazuje, co jest obcinane.

**Perkusja:** HARD lub CLASSIC z FILTREM CLIP; tryb „Animowana” pokaże, jak często i jak mocno clipper pracuje.

## 9. Rozwiązywanie problemów

- **Nie słychać różnicy przy włączaniu modułów** – sprawdź, czy sygnał dochodzi do sufitu (PRZYCIĘCIE > 0) i czy nie jest włączony Bypass.
- **Eksport jest cichszy/głośniejszy niż odsłuch** – wyłącz WYRÓWNAJ GŁOŚNOŚĆ przed eksportem w czasie rzeczywistym.
- **Za duże obciążenie CPU** – obniż „Oversampling – odsłuch” (eksport może zostać na EXTRA PRISTINE; latencja się nie zmienia).
- **Preset użytkownika nie pojawia się na liście** – PRESETY → Odśwież listę; plik musi mieć rozszerzenie `.mcpreset`.
