# Mateo Clipper Pro – analiza i plan (Etapy 1–2)

Dokument opisuje decyzje podjęte przed napisaniem kodu Etapu 1, sprzeczności znalezione w specyfikacji i makiecie oraz plan Etapów 2 i 3. Wszystkie liczby w tym dokumencie pochodzą z testów (`docs/wyniki_testow/`).

## 1. Zakres Etapu 1

- Silnik DSP w C++17, 64-bit double, bez zależności od JUCE (`Source/dsp`). Dzięki temu cały tor sygnału da się testować także poza wtyczką.
- Wszystkie parametry ze stałymi identyfikatorami (26 parametrów, lista zamrożona w `ParamIDs.h` i pilnowana testem).
- Wtyczka VST3 (JUCE 8.0.9), mono i stereo, 44.1–192 kHz, zapis stanu, proste okno techniczne po polsku z prawdziwymi odczytami.
- Testy: 21 testów DSP (397 sprawdzeń) i 9 testów procesora wtyczki (60 sprawdzeń), uruchamiane w GitHub Actions przed pakowaniem.

Poza zakresem (zgodnie z punktem 12): pełny panel 3U i wskaźniki (Etap 2), presety, A/B, cofnij/ponów, tryby skali i wyrównanie głośności (Etap 3). Klucze stanu dla tych funkcji są już zarezerwowane, żeby nie trzeba było ich zmieniać później.

## 2. Tor sygnału (potwierdzony)

```
Input Trim → miernik wejścia (szczyt, LUFS) → rozdział
  SUCHY: kopia sprzed oversamplingu, opóźniona o całą latencję toru mokrego
  MOKRY: [M/S kodowanie] → upsampling → GOLD → ALCHEMIA → CLIPPER (+ FILTR CLIP)
         → downsampling → [M/S dekodowanie] → BOX TONE → ANTI-OVERSHOOT → KOMP. UNITY
  ODNIESIENIE (dla DELTA): ten sam upsampling + identyczny downsampling, bez obróbki
→ mikser SUCHY/MOKRY (+ DELTA) → Output Trim → miernik wyjścia (szczyt, LUFS, true peak)
→ OBEJŚCIE (przenikanie 10 ms, po zakończeniu wyjście = wejście opóźnione, bit w bit)
```

### Decyzje

| Kwestia | Decyzja | Uzasadnienie i weryfikacja |
|---|---|---|
| Kolejność BOX TONE / ANTI-OVERSHOOT | **BOX TONE przed anti-overshoot** (jak w specyfikacji) | FIR Box Tone (zwłaszcza MODERN z podbiciem +1 dB) może wytworzyć przerosty. Anti-overshoot jako ostatni element nieliniowy pilnuje sufitu. Test `sufit_true_peak` z Box Tone MODERN: najgorszy wynik −0.027 dBTP przy suficie 0. |
| KOMP. UNITY | Na końcu toru mokrego, **tylko tłumienie (≤ 0 dB)** | Tłumienie po anti-overshoot nie może przekroczyć sufitu. Przyrost Gold mierzony energetycznie (stała czasowa 1.5 s). Test: przyrost +5.90 dB bez Unity, 0.00 dB z Unity. |
| DELTA | Różnica **mokry − odniesienie**, gdzie odniesienie = wejście przez identyczny up/downsampling | Suchy w mikserze jest bez oversamplingu (zgodnie ze spec.), ale dla DELTA potrzebny jest sygnał, który przeszedł te same filtry. Dzięki temu DELTA daje **dokładnie 0** przy wyłączonych modułach, także w fazie minimalnej (test `delta_cisza`: wszystkie fs, fazy, poziomy, tryby stereo). |
| Latencja odsłuch / eksport | **Stała**: zgłaszana = max(odsłuch, eksport); krótszy tor dopełniany opóźnieniem | Cubase przełącza wtyczkę w tryb offline przy eksporcie. Gdyby latencja się zmieniała, eksport byłby przesunięty względem odsłuchu. Test: latencja identyczna dla obu ustawień. |
| Parametry oversamplingu | **Bez automatyki** | Zmiana fazy lub poziomu zmienia latencję. Automatyzowanie tego w trakcie odtwarzania nie ma sensu i grozi przesunięciami. Latencja aktualizuje się w wątku komunikatów (timer 10 Hz), nie w wątku audio. |
| Faza minimalna | Zgłaszana latencja = opóźnienie przy niskich częstotliwościach, zaokrąglone | Faza minimalna z definicji nie ma stałego opóźnienia. Zmierzona różnica ≤ 0.35 próbki (test `latencja`). Suchy i mokry są wyrównane przy basie (−67 dBFS różnicy przy 100 Hz), przy wysokich częstotliwościach nie w pełni (to cecha fazy minimalnej). DELTA nadal daje ciszę. |
| ANTI-OVERSHOOT | Aktywny, gdy clipper ≠ WYŁ. Dodatkowo parametr „Anti-overshoot” (domyślnie WŁ.) | Makieta pokazuje diodę ANTI-OVERSHOOT jak przy innych przełącznikach. Identyfikatory muszą być stałe od Etapu 1, więc parametr dodałem od razu. Przy WYŁ. clippera sufit jest nieaktywny (wskaźnik szary). |
| Detekcja szczytów anti-overshoot | Interpolacja 8× (44.1/48 kHz), 4× (88.2/96), 2× (176.4/192), filtr 64 współczynniki/fazę + paraboliczne doprecyzowanie wierzchołka, blokada ±12 próbek wokół szczytu, wyprzedzenie 1 ms | Pierwsza wersja (4×, 16 współczynników) przepuszczała do +1.5 dB przy 44.1/48 kHz (składowe blisko Nyquista). Po zmianie: wszystkie 72 konfiguracje poniżej sufitu, także według niezależnego odniesienia 32×. |
| FILTR CLIP / LPF | **Filtr dolnoprzepustowy na sygnale redukcji clippera** (min-hold + średnia krocząca, wyprzedzenie ok. 0.1 ms), nie na samym dźwięku | Pierwsza wersja filtrowała residuum obcinania filtrem 12 kHz. Pomiary: przy 3.7 dB obcinania anti-overshoot musiał zbijać 2.9 dB, przy 9.7 dB aż 7.6 dB (filtr „oddawał” szczyty szumu werbla i hi-hatu). Obecna wersja: −11 do −20 dB energii harmonicznych powyżej 8 kHz, a wyjście clippera **nigdy** nie przekracza sufitu (test `filtr_clip`). Anti-overshoot przy 9.7 dB obcinania: 0.9 dB zamiast 7.6 dB. |
| M/S | Sufit pilnowany na M i S; anti-overshoot pracuje na L/P | L = M + S, więc wyjście L/P mogłoby przekroczyć sufit. Anti-overshoot w dziedzinie L/P gwarantuje wyjście. Test: sygnał mono w M/S zostaje mono bit w bit. |
| POŁĄCZONY | Wspólne wzmocnienie dla Gold, Alchemii i clippera (detektor = max(|L|,|P|)) | Obraz stereo zachowany: przy L = 2·P na wejściu, wyjście L = 2·P z błędem < 10⁻¹² (test `stereo`). |
| POŁĄCZ TRIM | Wyjście efektywne = −wejście + przesunięcie, ograniczone do ±12 dB; parametr „Wyjście” jest wtedy ignorowany | Brak sprzężeń parametr→parametr z wątku audio, automatyka działa przewidywalnie. W oknie pokazywana jest wartość efektywna. |
| POWIĄŻ (miks) | Suchy = (1 − mokry_liniowo) · przesunięcie, ograniczone do 0 dB | Klasyczny miks suchy/mokry jedną gałką (MOKRY) + przesunięcie suchego. |
| Mono a LUFS | Waga kanału mono = 1.0 (BS.1770) | Część mierników dodaje +3 dB dla mono („dual mono”); trzymam się normy. |

## 3. Moduły – definicje (do odsłuchu i ewentualnej korekty)

Wszystkie krzywe działają względem sufitu (u = |x| / sufit), zgodnie z wymaganiem „Gold i Alchemia pracują względem sufitu”.

**CLIPPER**
- HARD: y = min(u, 1), dokładnie liniowy do sufitu.
- CLASSIC: liniowo do −3 dB, dalej nasycenie tanh (ciągła pochodna, asymptota = sufit). Wejście równe sufitowi daje −0.63 dB.
- MODERN: liniowo do −6 dB, dalej krzywa algebraiczna z/(1+z^2.5)^0.4 (wolniej dochodzi do sufitu). Wejście równe sufitowi daje −1.12 dB.

**GOLD** (bez attack/release, próbka po próbce)
- Podbicie w dB = maks · gałka · w(u), dla u ≥ 1 podbicie = 0.
- CLASSIC: w = (1 − u²)², podbicie rozłożone na cały zakres (np. przy −12 dB względem sufitu +5.27 dB).
- MODERN („bardziej przejrzysty”): w = (1 − u)³, podbicie skupione na najcichszych partiach, głośna treść prawie nietknięta (przy −12 dB tylko +2.52 dB, przy −6 dB +0.74 dB).
- Zakres: PEŁNY 6 dB lub ŁAGODNY 2.5 dB. Obie krzywe mają w'(1) = 0 (gładkie przejście w 0 dB przy suficie) i transfer monotoniczny (sprawdzone testem).

**ALCHEMIA**
- Dynamiczny dzwon (środek) + półka 1. rzędu (góra) w postaci równoległej y = x + kb·BP(x) + ks·HP(x). Filtry mają stałe współczynniki, zmienia się tylko skalar, więc modulacja nie daje artefaktów.
- Działa od −6 dB poniżej sufitu (krzywa smoothstep), poniżej progu wyjście = wejście dokładnie.
- TRYB 1.0: 2.8 kHz + półka od 8 kHz, atak 2 ms, powrót 120 ms, maks. 1.0 dB (zmierzone 1.00 dB przy 3 kHz).
- TRYB 2.0: 3.4 kHz + półka od 9 kHz, atak 0.5 ms, powrót 60 ms, maks. 2.0 dB (zmierzone 2.01 dB przy 4 kHz). Bas (100 Hz): 0.00 dB.

**BOX TONE** (FIR fazy liniowej, 255/511/1023 współczynników dla 44.1–48 / 88.2–96 / 176.4–192 kHz)
- Filtr ultradźwiękowy we wszystkich trybach: płasko do 20 kHz, łagodne zejście do zera przy 32 kHz.
- FLAT: tylko filtr ultradźwiękowy.
- CLASSIC: łagodny LPF 1. rzędu, fc = 30 kHz (−0.46 dB przy 10 kHz, −1.6 dB przy 20 kHz).
- MODERN: +1 dB narastające między 5 a 11 kHz (środek ok. 8 kHz) + lekki LPF (fc = 28 kHz).
- Odchyłka poniżej 1 kHz < 0.05 dB we wszystkich trybach i fs (test `box_tone`).

**OVERSAMPLING**
- Kaskada etapów 2× z filtrami półpasmowymi (Kaiser, tłumienie zaporowe 113–125 dB, tętnienia < 0.00002 dB). Faza minimalna to te same charakterystyki amplitudowe przeliczone metodą cepstrum.
- Opóźnienia etapów dobrane tak, żeby latencja w fazie liniowej była całkowitą liczbą próbek bazowych.

## 4. Parametry (identyfikatory stałe od Etapu 1)

| ID | Nazwa w Cubase | Zakres | Domyślnie | Automatyka |
|---|---|---|---|---|
| `in_trim` | Wejście (trim) | −12…+12 dB | 0.0 dB | tak |
| `out_trim` | Wyjście (trim) | −12…+12 dB | 0.0 dB | tak |
| `trim_link` | Połącz trim | WYŁ./WŁ. | WYŁ. | tak |
| `trim_offset` | Przesunięcie trimu | −12…+12 dB | 0.0 dB | tak |
| `clip_mode` | Tryb clippera | WYŁ., CLASSIC, MODERN, HARD | CLASSIC | tak |
| `ceiling` | Sufit | −24…0 dBFS | 0.0 dBFS | tak |
| `clip_filter` | Filtr Clip / LPF | WYŁ./WŁ. | WYŁ. | tak |
| `gold` | Gold | 0…100 % | 0 % | tak |
| `gold_range` | Zakres Gold | PEŁNY (6 dB), ŁAGODNY (2.5 dB) | PEŁNY | tak |
| `gold_char` | Charakter Gold | CLASSIC, MODERN | CLASSIC | tak |
| `gold_unity` | Komp. Unity | WYŁ./WŁ. | WYŁ. | tak |
| `alchemy` | Alchemia | 0…100 % | 0 % | tak |
| `alchemy_mode` | Tryb Alchemii | 1.0, 2.0 | 1.0 | tak |
| `box_on` | Box Tone | WYŁ./WŁ. | WYŁ. | tak |
| `box_mode` | Box Tone – tryb | FLAT, CLASSIC, MODERN | CLASSIC | tak |
| `dry` | Suchy | −∞…0 dB | −∞ | tak |
| `wet` | Mokry | −∞…0 dB | 0.0 dB | tak |
| `mix_link` | Powiąż miks | WYŁ./WŁ. | WYŁ. | tak |
| `mix_offset` | Przesunięcie miksu | −12…+12 dB | 0.0 dB | tak |
| `delta` | Delta | WYŁ./WŁ. | WYŁ. | tak |
| `os_phase` | Faza oversamplingu | LINIOWA, MINIMALNA | LINIOWA | nie (latencja) |
| `os_live` | Oversampling – odsłuch | HIGH, PRISTINE, EXTRA PRISTINE | HIGH | nie (latencja) |
| `os_render` | Oversampling – eksport | HIGH, PRISTINE, EXTRA PRISTINE | EXTRA PRISTINE | nie (latencja) |
| `anti_overshoot` | Anti-overshoot | WYŁ./WŁ. | WŁ. | tak |
| `stereo_mode` | Stereo | POŁĄCZONY, L / P, M / S | POŁĄCZONY | tak |
| `bypass` | Obejście (bypass hosta) | WYŁ./WŁ. | WYŁ. | tak |

Klucze stanu (nie są parametrami): `presetName`, `scaleMode`, `meterZoomIn`, `meterZoomOut`, `loudnessMatch`, `abState`, `stateVersion`.

## 5. Latencja (ustawienia domyślne: odsłuch HIGH, eksport EXTRA PRISTINE, faza liniowa)

| fs | Latencja | Składniki |
|---|---|---|
| 44.1 kHz | 317 próbek (7.2 ms) | oversampling 98 + filtr clip 4 + Box Tone 127 + anti-overshoot 88 |
| 48 kHz | 322 próbki (6.7 ms) | 98 + 5 + 127 + 92 |
| 96 kHz | 501 próbek (5.2 ms) | 96 + 10 + 255 + 140 |
| 192 kHz | 862 próbki (4.5 ms) | 96 + 19 + 511 + 236 |

Box Tone i anti-overshoot są zawsze w latencji (także po wyłączeniu), żeby włączanie nie zmieniało latencji i nie dawało trzasków. Przy fazie minimalnej latencja jest krótsza o ok. 90 próbek.

## 6. Sprzeczności i pytania do decyzji

1. **Logo** – rozstrzygnięte 18.12.2026: monogram **MO** (wektorowo, `Resources/images/logo_mo.svg`) zamiast litery M w Cinzel.
2. **Zakres Gold (pełny 6 dB / łagodny 2.5 dB)**: jest w specyfikacji, a na makiecie nie ma na niego przełącznika. Panel odwzorowuje makietę 1:1, więc parametr jest dostępny tylko z Cubase (automatyka / ogólny edytor). Do decyzji: czy dodać mały przełącznik na panelu.
3. **Domyślny tryb Alchemii**: przyjąłem 1.0 (łagodniejszy). Na makiecie preset „02 Złoty master” ma 2.0, to będzie ustawienie presetu.
4. **Identyfikator wtyczki**: `Mclp` (producent `Mteo`). Nie mam listy kodów Twoich pozostałych wtyczek Mateo. Jeśli któraś używa `Mclp`, wystarczy zmienić jedną linię w `CMakeLists.txt` (najlepiej teraz, przed pierwszym projektem w Cubase).
5. **Shift na gałkach trimu (przesunięcie)** – zrobione w Etapie 2 (Shift + gałka, dwuklik na podpisie = reset).

## 7. Etap 2 – zrealizowany (pełny interfejs)

Panel zbudowany według pomiarów makiety (współrzędne w jednostkach 1360 × 640, porównanie: `docs/porownanie_z_makieta.png`). Dodatkowo, z Etapu 3, od razu zrobione: COFNIJ / PONÓW i A / B. Elementy nagłówka, których funkcje są w Etapie 3, są narysowane jak na makiecie i po kliknięciu informują o tym (zasada „żadnych udawanych funkcji”).

Pierwotny plan Etapu 2:

- Panel 3U wg makiety: szczotkowane aluminium, śruby, uszy rackowe, wszystko rysowane wektorowo i skalowalne (bazowo 1900×840).
- Karbowane gałki z podziałką (GOLD ze złotą nasadką i pierścieniem, ALCHEMIA z niebieskim pierścieniem przerywanym), dźwignie na sześciokątnej nakrętce, diody wpuszczone w panel bez pierścieni.
- Dwa wskaźniki za szybą: REDUKCJA SZCZYTÓW 0–12 dB (czerwone od 8) i VU z prawdziwą skalą 20…+3 i balistyką VU (300 ms).
- Ekran środkowy: mierniki L/P z linią sufitu, LUFS, TRUE PEAK, PRZYCIĘCIE, krzywa transferu na żywo (kolano Classic/Modern/Hard, wpływ Gold, sufit, punkt bieżącego sygnału – silnik już podaje szczyt na wejściu clippera).
- ZEGAR CLIP (bursztynowy) z przyciskiem RESET, dwuklik na mierniku = powiększenie skali, Shift + gałka = przesunięcie trimów/miksu.
- Zrzuty ekranu z prawdziwego edytora (narzędzie `--zrzut`, także w CI na Windows).

## 8. Plan Etapu 3 (wersja końcowa)

- Presety: przeglądarka z kategoriami, 16 presetów fabrycznych (wartości ustalone i opisane w README), zapisz/nowy/import/eksport/zarządzaj, folder Dokumenty/Mateo Clipper Pro/Presety.
- WYRÓWNAJ GŁOŚNOŚĆ (tylko odsłuch, wg LUFS), pozostałe 9 trybów skali, pełna INSTRUKCJA. (A/B i cofnij/ponów są już zrobione w Etapie 2.)

## 9. Ryzyka i ograniczenia

- Testów nie da się uruchomić w Cubase po stronie CI. Weryfikacja w Cubase 15 jest po Twojej stronie (instrukcja w `INSTRUKCJA.md`).
- Obciążenie CPU (silnik, jeden rdzeń, Linux, -O2, wszystkie moduły aktywne): ok. 4–5% przy 44.1 kHz / 4×, 11% przy 16×, 14% przy 96 kHz / 8×, 28% przy 192 kHz / 8×. Na Windowsie liczby mogą się różnić; optymalizacja Box Tone przy 192 kHz (splot FFT) jest możliwa w kolejnych etapach.
- Latencja 6–7 ms przy 44.1/48 kHz (Box Tone w fazie liniowej + wyprzedzenie anti-overshoot) – Cubase ją kompensuje, ale przy nagrywaniu z odsłuchem przez wtyczkę jest odczuwalna.
