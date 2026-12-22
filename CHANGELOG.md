# Changelog – Mateo Clipper Pro

## 1.0.0 – Etap 3 (2026-12-22)

### Dodano
- Presety: 16 fabrycznych w 5 kategoriach, presety użytkownika (`Dokumenty/Mateo Clipper Pro/Presety/<kategoria>/*.mcpreset`), poprzedni/następny, zapis z nazwą i kategorią, przeglądarka PRESETY (menu: fabryczne, użytkownika, zapisz jako, usuń, otwórz folder, odśwież), znacznik zmian `*`, wczytanie presetu jako jeden krok COFNIJ. Preset nie zmienia obejścia ani oversamplingu.
- WYRÓWNAJ GŁOŚNOŚĆ (tylko odsłuch): wyjście grane z głośnością surowego wejścia (LUFS 3 s, ±24 dB); przycisk pokazuje korektę; mierniki bez korekty; przy renderowaniu offline i przy obejściu zawsze wyłączone. Stan zapisywany w projekcie.
- 9 trybów skali ekranu: Klasyczna (szczyty z podtrzymaniem), Animowana (przycięcie w czasie), Logarytmiczna, Liniowa, VU / Analogowa, LUFS / EBU R128 (M/S/I + historia 60 s), K-System K-14 (RMS), Widmowa (FFT 4096), Szczytowa (true peak maks., szczyt próbkowy, PLR). Klik w środek ekranu resetuje odczyty w trybach Klasyczna, LUFS i Szczytowa.
- Silnik: RMS wejścia/wyjścia, VU wejścia, bufory widma (8192 próbek) i historii przycięcia, LUFS surowego wejścia – bez blokad i alokacji w wątku audio.
- Testy: `wyrownanie_glosnosci`, `mierniki_etap3` (DSP), `presety`, `tryby_skali` (wtyczka).
- Pełna instrukcja (INSTRUKCJA.md) z tabelą presetów i opisem trybów skali.

### Zmieniono
- Pokrętła GOLD i ALCHEMIA na ekranie: GOLD po lewej, ALCHEMIA po prawej stronie wykresu (w każdym trybie).
- Wybranie trybu skali wyłącza FALĘ.
- BUNDLE_ID `com.mateoaudio.clipperpro`.

### Naprawiono
- Historia przycięcia (FALA/Animowana) gubiła wartość, gdy okno 5 ms zaczynało się w środku bloku.

## 0.2.6 – prawa kolumna według zdjęcia (2026-12-19)

### Zmieniono
- Prawa kolumna panelu ułożona jak na zdjęciu: przycisk Bypass, BOX TONE, CLIPPER, GOLD (tytuł nad przyciskiem, nazwa trybu pogrubiona pod spodem), na dole Zegar Clip z polami MAKS. CLIP (biały) i MIN:SEK (niebieski) oraz RESET.
- Ikony charakterystyk według zdjęcia: BOX TONE Modern (płasko z drobnym falowaniem i stromym spadkiem), Classic (łagodny spadek), Flat (pozioma kreska); CLIPPER Modern (łagodny łuk), Classic (kolano), Hard (ostre załamanie); GOLD „stalówka”. Włączony przycisk: szary korpus ze złotą poświatą u góry.
- BOX TONE: przycisk przełącza WYŁ. → FLAT → CLASSIC → MODERN (zastępuje dźwignię WŁĄCZ); sekcja BOX TONE i sekcja OBEJŚCIE w dolnym rzędzie usunięte, MIKS i STEREO/OVERSAMPLING przesunięte w lewo.
- CLIPPER: gałka SUFIT na środku sekcji. GOLD: KOMP. UNITY pod gałką.

## 0.2.5 – domyślne tryby jak na zdjęciach (2026-12-19)

### Zmieniono
- Domyślne tryby: BOX TONE = FLAT (było CLASSIC), Charakter GOLD = MODERN (było CLASSIC), CLIPPER = CLASSIC bez zmian. Identyfikatory parametrów bez zmian; zapisane projekty zachowują swoje ustawienia.

## 0.2.4 – Etap 2, przyciski charakterystyk i diody gałek (2026-12-19)

### Zmieniono
- Przyciski charakterystyk CLIPPER / GOLD / BOX TONE narysowane według zdjęć: szary korpus z ciemną obwódką i cieniem, po włączeniu złota poświata od góry, proste ikony (Flat – pozioma linia, Classic – łagodne kolano, GOLD – dwie równoległe linie ze „stalówką”), narożnik LPF jako wpuszczony kwadrat, nazwa trybu pod spodem.
- Na skalach gałek wróciły opisy liczbowe: trimy −12/−6/0/+6/+12, SUFIT 0/−6/−12/−18/−24, GOLD, ALCHEMIA i MIKS 0…100.

### Dodano
- Pierścień diod wokół każdej gałki pokazujący nastawę; kolor zmienia się od zielonego przez żółty do czerwonego w miarę przekręcania (trimy świecą od środka w obie strony).

## 0.2.3 – Etap 2, MIKS według zdjęć (2026-12-19)

### Dodano
- Duża gałka MIKS RÓWNOLEGŁY 0–100 % (SUCHY / MOKRY): przenikanie wejścia wyrównanego w czasie (0 %) i wyniku sekcji SUCHY/MOKRY (100 %). Nowy parametr `mix` („Miks równoległy”, domyślnie 100 %) dopisany na końcu listy.
- Pionowe suwaki SUCHY i MOKRY z wartością na nasadce (−INF / dB) zamiast dwóch małych gałek; okrągły przycisk POWIĄŻ z ikoną ogniw między nimi; M / Δ / M pod suwakami.
- Test: MIKS 0 % = wejście bit w bit, MIKS 50 % = średnia.

### Zmieniono
- Dźwignie POWIĄŻ i DELTA zastąpione przyciskami (ogniwa, Δ).

### Naprawiono
- Tablica wskaźników parametrów w procesorze miała stały rozmiar 26 – przy dopisanych parametrach wychodziła poza zakres. Rozmiar wynika teraz z listy identyfikatorów.

## 0.2.2 – Etap 2, przyciski i ekran według zdjęć (2026-12-18)

### Dodano
- Kwadratowe przyciski z ikonami krzywych: CLIPPER (prawdziwa krzywa transferu trybu, klik = WYŁ. → CLASSIC → MODERN → HARD, narożnik LPF = FILTR CLIP), GOLD (charakter Classic / Modern, ikona z rzeczywistej krzywej Gold), BOX TONE (FLAT → CLASSIC → MODERN). Świecą, gdy moduł pracuje, i błyskają po naciśnięciu; nazwa trybu pod przyciskiem.
- Okrągły czarny przycisk OBEJŚCIE (zamiast dźwigni), dioda nad nim.
- Przycisk FALA między GOLD a ALCHEMIĄ: ekran pokazuje przebieg w czasie (3 s) – linia = szczyt na wejściu clippera, pole = szczyt wyjścia, niebieska linia CLIP = sufit. Dane z silnika (bufor pierścieniowy bez blokad, szczyt co 5 ms). Stan zapisywany w projekcie.
- Dwa pokrętła na ekranie głównym: GOLD (złoty łuk) i ALCHEMIA (niebieski łuk), sterują tymi samymi parametrami co duże gałki.
- Małe okrągłe przyciski M / Δ / M w MIKSIE: wycisz suchy, DELTA, wycisz mokry. Nowe parametry dopisane na końcu listy: `dry_mute` („Suchy – wycisz”), `wet_mute` („Mokry – wycisz”); istniejące identyfikatory bez zmian.
- Podświetlane tarcze VU (ciepła lampa pod tarczą, poświata na obudowie).
- Test `wycisz_i_fala` (przyciski M, poprawność bufora FALA); zrzut `etap2_panel_fala.png`.

### Zmieniono
- Przełącznik obrotowy TRYB clippera, lista diod BOX TONE i dźwignia CHARAKTER zastąpione przyciskami z krzywymi.

## 0.2.1 – Etap 2, wygląd według zdjęć referencyjnych (2026-12-18)

### Zmieniono
- Dźwignie, gałki i przycisk RESET są teraz fotorealistyczną grafiką wyrenderowaną offline (`tools/render_assets/render_assets.py`, oświetlenie i odbicia chromu) i osadzoną jako PNG; przy każdym rozmiarze okna przeskalowywane do faktycznej liczby pikseli.
- Dźwignie: satynowa nakrętka sześciokątna z fazką i znacznikiem, chromowana podkładka, gruba dźwignia z kulką.
- Gałki: czarny karbowany kołnierz (8 płatków, połysk), nasadka toczona koncentrycznie (GOLD złota), jasna belka wskaźnika na kołnierzu.
- Podziałki gałek: cienki pierścień z kreskami na zewnątrz, opisy tylko na końcach (−/+, 0/100%, 0.0/−24, −∞/0). GOLD ma złoty świecący pierścień i jaśniejszy łuk wartości, ALCHEMIA niebieski łuk wartości.
- Diody: oprawka z odblaskiem, jasny środek soczewki, poświata na panelu (bez przycinania).
- Przyciski nagłówka: zaokrąglone korpusy z cieniem i połyskiem krawędzi, A | B ze złotym aktywnym.
- Wskaźniki VU: czarne śruby krzyżakowe, pionowa kratka z wkrętem zera, brązowa osłona osi, grot wskazówki, opisy zwykłym krojem, bez haczyków na końcach skali.
- Mierniki ekranu: segmenty jak w mierniku diodowym.
- Napisy sekcji i podpisy przełączników krojem Barlow (jak na zdjęciach).

### Dodano
- Suwaki na miernikach ekranu (nasadka z wartością, jak na zdjęciach): lewy = WEJŚCIE TRIM, prawy = WYJŚCIE TRIM, ±12 dB, dwuklik = 0, z obsługą POŁĄCZ TRIM i Shift.

## 0.2.0 – Etap 2 (2026-12-18)

### Dodano
- Pełny panel rackowy 3U według makiety: szyny z otworami, szczotkowane aluminium, śruby, nagłówek, dwa wskaźniki VU za szybą, ekran analizy z krzywą transferu i miernikami L/P, ZEGAR CLIP z metalowym przyciskiem RESET, 8 sekcji sterowania.
- Paleta HEX z projektu, czcionki Barlow / Barlow Condensed (OFL) osadzone.
- Logo MO rysowane wektorowo (szczotkowany metal, fazowanie, ciepła poświata) + plik `Resources/images/logo_mo.svg`.
- Gałki z podziałką (karbowane, GOLD ze złotą nasadką i pierścieniem, ALCHEMIA z niebieskim pierścieniem przerywanym), przełącznik obrotowy TRYB, dźwignie na sześciokątnych nakrętkach, diody wpuszczone w panel, listy diod, przełącznik segmentowy FAZA, listy rozwijane oversamplingu z faktorem zależnym od częstotliwości.
- POŁĄCZ TRIM: gałka WYJŚCIE pokazuje wartość wyliczoną, Shift + gałka zmienia przesunięcie, dwuklik na podpisie zeruje przesunięcie. POWIĄŻ działa analogicznie dla SUCHY / MOKRY.
- COFNIJ / PONÓW (historia gestów z okna; automatyka nie trafia do historii).
- A | B | A→B (start zsynchronizowany, niezależne ustawienia, oversampling i obejście poza A/B, zapis w projekcie).
- VU wyjścia z balistyką 300 ms liczony w silniku; śruba zera zmienia odniesienie 0 VU (−20 / −18 / −14 / −12 dBFS RMS).
- Dwuklik na miernikach ekranu powiększa skalę (+6…−12 dB).
- Testy: VU (kalibracja i czas narastania), cofnij/ponów i A/B, render okna w trzech rozmiarach.

### Zmieniono
- Logo: litera M w Cinzel zastąpiona monogramem MO (decyzja z 18.12.2026); czcionka Cinzel usunięta z projektu.

## 0.1.0 – Etap 1 (2026-12-18)

### Dodano
- Silnik DSP w 64-bit double, bez zależności od JUCE: pełny tor sygnału wg specyfikacji.
- CLIPPER (WYŁ. / CLASSIC / MODERN / HARD), SUFIT, FILTR CLIP / LPF (wygładzanie redukcji z wyprzedzeniem).
- GOLD (pełny 6 dB / łagodny 2.5 dB, CLASSIC / MODERN, KOMP. UNITY), ALCHEMIA (1.0 / 2.0), BOX TONE (FLAT / CLASSIC / MODERN, faza liniowa).
- Oversampling 2×–16× w fazie liniowej i minimalnej, osobne ustawienia odsłuchu i eksportu, stała latencja.
- ANTI-OVERSHOOT (interpolacja ≥ 352.8 kHz z doprecyzowaniem wierzchołka, wyprzedzenie 1 ms).
- STEREO: POŁĄCZONY / L-P / M-S. Miks równoległy z POWIĄŻ i DELTA (tor odniesienia – dokładna cisza przy wyłączonych modułach).
- Mierniki: szczyt, LUFS M/S/I (BS.1770-4 / R128), TRUE PEAK, ZEGAR CLIP z pozycją transportu DAW.
- Wtyczka VST3 (JUCE 8.0.9), 26 parametrów ze stałymi identyfikatorami, polskie nazwy, bypass hosta, zapis stanu, mono/stereo, 44.1–192 kHz, przetwarzanie float i double.
- Proste okno techniczne po polsku z prawdziwymi odczytami (czcionki Barlow / Cinzel osadzone).
- Testy: 21 testów DSP (397 sprawdzeń), 9 testów wtyczki (60 sprawdzeń), licznik alokacji, raporty Markdown.
- GitHub Actions: kompilacja Windows x64 → testy → pakowanie (VST3 + README + instrukcja + wyniki testów + zrzuty), szybkie testy DSP na Linuksie.
- Narzędzie zrzutów ekranu prawdziwego edytora (`MateoClipperProNarzedzia --zrzut`).

### Zmiany w trakcie etapu (wynik testów)
- Anti-overshoot: detektor 4× zastąpiony interpolacją 8× + parabolą i blokadą otoczenia szczytu – wcześniej do +1.5 dB ponad sufit przy 44.1/48 kHz.
- Filtr Clip: zamiast filtrowania residuum obcinania (anti-overshoot musiał zbijać do 7.6 dB) – filtr na sygnale redukcji; wyjście clippera nigdy ponad sufit.
- Alchemia: udziały pasm dobrane pomiarem do nominalnych 1.0 / 2.0 dB.
