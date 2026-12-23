# Wyniki testów DSP – Mateo Clipper Pro

Testy: 25, nieudane: 0, sprawdzeń: 417, nieudanych sprawdzeń: 0

| Wynik | Test | Nazwa | Czas |
|---|---|---|---|
| ✅ | Krzywe CLASSIC / MODERN / HARD zgodne ze wzorami | `krzywe_clippera` | 0.0 s |
| ✅ | GOLD: podbicie ok. 6 dB / 2.5 dB i wygaszanie przy suficie | `gold_krzywa` | 0.0 s |
| ✅ | GOLD: KOMP. UNITY kompensuje przyrost głośności | `gold_unity` | 0.7 s |
| ✅ | ALCHEMIA: maks. tłumienie ok. 2 dB (1 dB), tylko przy suficie | `alchemia` | 0.1 s |
| ✅ | BOX TONE: płasko poniżej 1 kHz, faza liniowa | `box_tone` | 0.1 s |
| ✅ | LUFS zgodne z sygnałami EBU Tech 3341 (przypadki 1–5) | `lufs_ebu3341` | 0.7 s |
| ✅ | TRUE PEAK zgodny z ITU-R BS.1770-4 | `true_peak_bs1770` | 0.1 s |
| ✅ | Oversampling: filtry półpasmowe i latencja etapów | `oversampling_filtry` | 0.0 s |
| ✅ | Zgłaszana latencja = zmierzona (każda konfiguracja) | `latencja` | 1.7 s |
| ✅ | Suchy i mokry wyrównane: przy wyłączonych modułach DELTA daje ciszę | `delta_cisza` | 4.0 s |
| ✅ | Po anti-overshoot true peak toru mokrego ≤ sufit (każdy oversampling, każda fs) | `sufit_true_peak` | 10.8 s |
| ✅ | Aliasing przy 1×/2×/4×/8×/16× (sinusy wysokich częstotliwości) | `aliasing` | 1.1 s |
| ✅ | FILTR CLIP / LPF: mniej wysokich harmonicznych, sufit zachowany przez sam clipper | `filtr_clip` | 0.4 s |
| ✅ | OBEJŚCIE: wyjście bit w bit równe wejściu (z latencją), bez trzasków | `obejscie` | 0.2 s |
| ✅ | DOSTROJENIE: zakresy ±12 dB, POŁĄCZ TRIM i przesunięcie | `trimy` | 0.3 s |
| ✅ | MIKS RÓWNOLEGŁY: suchy, mokry, POWIĄŻ, DELTA | `miks` | 0.2 s |
| ✅ | Przyciski M, MIKS RÓWNOLEGŁY 0–100 % i bufor przebiegu FALA | `wycisz_i_fala` | 0.2 s |
| ✅ | WYRÓWNAJ GŁOŚNOŚĆ: odsłuch na poziomie wejścia, wyłączone przy eksporcie, obejście bez zmian | `wyrownanie_glosnosci` | 2.1 s |
| ✅ | Mierniki trybów skali: RMS, VU wejścia, bufor widma, historia przycięcia | `mierniki_etap3` | 0.1 s |
| ✅ | STEREO: POŁĄCZONY / L-P / M-S | `stereo` | 0.1 s |
| ✅ | ZEGAR CLIP: wartość i czas zgodne z sygnałem testowym | `zegar_clip` | 0.2 s |
| ✅ | 0 alokacji w wątku audio przy dowolnych zmianach parametrów | `alokacje` | 1.7 s |
| ✅ | Losowa automatyzacja wszystkich parametrów: wyjście zawsze skończone | `losowa_automatyzacja` | 29.0 s |
| ✅ | VU wyjścia: kalibracja RMS sinusa i czas narastania 300 ms | `vu_balistyka` | 0.1 s |
| ✅ | Mierniki toru: wejście po Input Trim, wyjście po Output Trim | `mierniki_toru` | 0.2 s |

## Szczegóły pomiarów

### Krzywe CLASSIC / MODERN / HARD zgodne ze wzorami (`krzywe_clippera`)

| Wejście względem sufitu | CLASSIC | MODERN | HARD |
|---|---|---|---|
| -9.0 dB | -9.00 dB | -9.00 dB | -9.00 dB |
| -6.0 dB | -6.00 dB | -6.00 dB | -6.00 dB |
| -3.0 dB | -3.00 dB | -3.10 dB | -3.00 dB |
| -1.0 dB | -1.21 dB | -1.63 dB | -1.00 dB |
| 0.0 dB | -0.63 dB | -1.12 dB | 0.00 dB |
| 3.0 dB | -0.04 dB | -0.34 dB | 0.00 dB |
| 6.0 dB | -0.00 dB | -0.11 dB | 0.00 dB |
| 12.0 dB | -0.00 dB | -0.01 dB | 0.00 dB |

### GOLD: podbicie ok. 6 dB / 2.5 dB i wygaszanie przy suficie (`gold_krzywa`)

| Poziom względem sufitu | CLASSIC pełny | MODERN pełny | CLASSIC łagodny | MODERN łagodny |
|---|---|---|---|---|
| -40 dB | +6.00 dB | +5.82 dB | +2.50 dB | +2.43 dB |
| -24 dB | +5.95 dB | +4.93 dB | +2.48 dB | +2.06 dB |
| -18 dB | +5.81 dB | +4.01 dB | +2.42 dB | +1.67 dB |
| -12 dB | +5.27 dB | +2.52 dB | +2.19 dB | +1.05 dB |
| -6 dB | +3.36 dB | +0.74 dB | +1.40 dB | +0.31 dB |
| -3 dB | +1.49 dB | +0.15 dB | +0.62 dB | +0.06 dB |
| -1 dB | +0.25 dB | +0.01 dB | +0.11 dB | +0.00 dB |
| 0 dB | +0.00 dB | +0.00 dB | +0.00 dB | +0.00 dB |

### GOLD: KOMP. UNITY kompensuje przyrost głośności (`gold_unity`)

Sinus −20 dBFS, Gold 100% (pełny, CLASSIC): przyrost bez Unity 5.90 dB, z Unity -0.00 dB.

### ALCHEMIA: maks. tłumienie ok. 2 dB (1 dB), tylko przy suficie (`alchemia`)

Tłumienie [dB] dla sinusa na poziomie sufitu:

| Tryb | 100 | 500 | 1k | 2k | 3k | 4k | 6k | 8k | 12k | 16k | 20k |
|---|---|---|---|---|---|---|---|---|---|---|---|
| TRYB 1.0 | 0.00 | 0.03 | 0.15 | 0.67 | 1.00 | 0.80 | 0.59 | 0.58 | 0.68 | 0.75 | 0.80 |
| TRYB 2.0 | 0.00 | 0.03 | 0.13 | 0.70 | 1.88 | 2.01 | 1.22 | 1.13 | 1.30 | 1.48 | 1.61 |

### BOX TONE: płasko poniżej 1 kHz, faza liniowa (`box_tone`)

| fs | Tryb | 1 kHz | 2 kHz | 5 kHz | 8 kHz | 10 kHz | 12 kHz | 16 kHz | 18 kHz | 20 kHz |
|---|---|---|---|---|---|---|---|---|---|---|
| 44.1 k | FLAT | -0.00 | -0.00 | -0.00 | -0.00 | 0.00 | -0.00 | -0.00 | 0.00 | -0.00 |
| 44.1 k | CLASSIC | -0.00 | -0.02 | -0.12 | -0.30 | -0.46 | -0.64 | -1.09 | -1.34 | -1.60 |
| 44.1 k | MODERN | -0.01 | -0.02 | -0.14 | 0.16 | 0.41 | 0.27 | -0.23 | -0.50 | -0.79 |
| 48.0 k | FLAT | -0.00 | -0.00 | -0.00 | -0.00 | -0.00 | 0.00 | -0.00 | 0.00 | -0.00 |
| 48.0 k | CLASSIC | -0.00 | -0.02 | -0.12 | -0.30 | -0.46 | -0.64 | -1.09 | -1.34 | -1.60 |
| 48.0 k | MODERN | -0.01 | -0.02 | -0.14 | 0.16 | 0.41 | 0.27 | -0.23 | -0.50 | -0.79 |
| 96.0 k | FLAT | -0.00 | -0.00 | -0.00 | -0.00 | -0.00 | -0.00 | -0.00 | 0.00 | -0.00 |
| 96.0 k | CLASSIC | -0.00 | -0.02 | -0.12 | -0.30 | -0.46 | -0.64 | -1.09 | -1.34 | -1.60 |
| 96.0 k | MODERN | -0.01 | -0.02 | -0.14 | 0.16 | 0.41 | 0.27 | -0.23 | -0.50 | -0.79 |
| 192.0 k | FLAT | 0.00 | 0.00 | 0.00 | 0.00 | -0.00 | -0.00 | -0.00 | 0.00 | -0.00 |
| 192.0 k | CLASSIC | -0.00 | -0.02 | -0.12 | -0.30 | -0.46 | -0.64 | -1.09 | -1.34 | -1.60 |
| 192.0 k | MODERN | -0.01 | -0.02 | -0.14 | 0.16 | 0.41 | 0.27 | -0.23 | -0.50 | -0.79 |

### LUFS zgodne z sygnałami EBU Tech 3341 (przypadki 1–5) (`lufs_ebu3341`)

Sinus 1 kHz stereo (oba kanały). Tolerancja EBU: ±0.1 LU.

| Sygnał | fs | I (LUFS) | M (LUFS) | S (LUFS) |
|---|---|---|---|---|
| Przypadek 1: −23 dBFS, 20 s | 48.0 k | -22.99 | -22.99 | -22.99 |
| Przypadek 2: −33 dBFS, 20 s | 48.0 k | -32.99 | -32.99 | -32.99 |
| Przypadek 3: −36/−23/−36 | 48.0 k | -23.01 | -35.99 | -35.99 |
| Przypadek 4: −72/−36/−23/−36/−72 | 48.0 k | -23.01 | -71.99 | -71.99 |
| Przypadek 5: −26/−20/−26 | 48.0 k | -22.98 | -25.99 | -25.99 |
| Przypadek 1: −23 dBFS, 20 s | 44.1 k | -22.99 | -22.99 | -22.99 |
| Przypadek 2: −33 dBFS, 20 s | 44.1 k | -32.99 | -32.99 | -32.99 |
| Przypadek 3: −36/−23/−36 | 44.1 k | -23.01 | -35.99 | -35.99 |
| Przypadek 4: −72/−36/−23/−36/−72 | 44.1 k | -23.01 | -71.99 | -71.99 |
| Przypadek 5: −26/−20/−26 | 44.1 k | -22.98 | -25.99 | -25.99 |

### TRUE PEAK zgodny z ITU-R BS.1770-4 (`true_peak_bs1770`)

| Sygnał | fs | Szczyt próbkowy | True peak (zmierzony) | Oczekiwany |
|---|---|---|---|---|
| fs/4, faza 45°, A = −6.02 dB | 44.1 k | -9.03 dBFS | -6.02 dBTP | -6.02 dBTP |
| 997 Hz, 0 dBFS | 44.1 k | 0.00 dBFS | 0.00 dBTP | 0.00 dBTP |
| 10 kHz, −3 dBFS, faza 30° | 44.1 k | -3.00 dBFS | -3.00 dBTP | -3.00 dBTP |
| fs/4, faza 45°, A = −6.02 dB | 48.0 k | -9.03 dBFS | -6.02 dBTP | -6.02 dBTP |
| 997 Hz, 0 dBFS | 48.0 k | 0.00 dBFS | 0.00 dBTP | 0.00 dBTP |
| 10 kHz, −3 dBFS, faza 30° | 48.0 k | -3.00 dBFS | -3.00 dBTP | -3.00 dBTP |
| fs/4, faza 45°, A = −6.02 dB | 96.0 k | -9.03 dBFS | -6.02 dBTP | -6.02 dBTP |
| 997 Hz, 0 dBFS | 96.0 k | 0.00 dBFS | 0.00 dBTP | 0.00 dBTP |
| 10 kHz, −3 dBFS, faza 30° | 96.0 k | -3.00 dBFS | -3.00 dBTP | -3.00 dBTP |
| fs/4, faza 45°, A = −6.02 dB | 192.0 k | -9.03 dBFS | -6.02 dBTP | -6.02 dBTP |
| 997 Hz, 0 dBFS | 192.0 k | 0.00 dBFS | 0.00 dBTP | 0.00 dBTP |
| 10 kHz, −3 dBFS, faza 30° | 192.0 k | -3.00 dBFS | -3.00 dBTP | -3.00 dBTP |

### Oversampling: filtry półpasmowe i latencja etapów (`oversampling_filtry`)

| Etap | Faza | Długość | Opóźnienie (próbki etapu) | Tłumienie zaporowe | Tętnienia |
|---|---|---|---|---|---|
| 1 (2×) | liniowa | 171 | 85.000 | -119.7 dB | 0.000009 dB |
| 2 (4×) | liniowa | 33 | 16.000 | -113.0 dB | 0.000019 dB |
| 3 (8×) | liniowa | 25 | 12.000 | -124.6 dB | 0.000005 dB |
| 4 (16×) | liniowa | 33 | 16.000 | -113.0 dB | 0.000019 dB |
| 1 (2×) | minimalna | 171 | 4.742 | -119.7 dB | 0.000009 dB |
| 2 (4×) | minimalna | 33 | 2.653 | -113.0 dB | 0.000019 dB |
| 3 (8×) | minimalna | 25 | 2.281 | -124.6 dB | 0.000005 dB |
| 4 (16×) | minimalna | 33 | 2.653 | -113.0 dB | 0.000019 dB |

### Zgłaszana latencja = zmierzona (każda konfiguracja) (`latencja`)

| fs | Faza | Poziom | Faktor | Zgłoszona | Zmierzona |
|---|---|---|---|---|---|
| 44.1 k | liniowa | HIGH | 4× | 312 | 312.00 |
| 44.1 k | liniowa | PRISTINE | 8× | 315 | 315.00 |
| 44.1 k | liniowa | EXTRA PRISTINE | 16× | 317 | 317.00 |
| 44.1 k | minimalna | HIGH | 4× | 225 | 225.08 |
| 44.1 k | minimalna | PRISTINE | 8× | 226 | 225.65 |
| 44.1 k | minimalna | EXTRA PRISTINE | 16× | 226 | 225.98 |
| 48.0 k | liniowa | HIGH | 4× | 317 | 317.00 |
| 48.0 k | liniowa | PRISTINE | 8× | 320 | 320.00 |
| 48.0 k | liniowa | EXTRA PRISTINE | 16× | 322 | 322.00 |
| 48.0 k | minimalna | HIGH | 4× | 230 | 230.08 |
| 48.0 k | minimalna | PRISTINE | 8× | 231 | 230.65 |
| 48.0 k | minimalna | EXTRA PRISTINE | 16× | 231 | 230.98 |
| 88.2 k | liniowa | HIGH | 2× | 481 | 481.00 |
| 88.2 k | liniowa | PRISTINE | 4× | 489 | 489.00 |
| 88.2 k | liniowa | EXTRA PRISTINE | 8× | 492 | 492.00 |
| 88.2 k | minimalna | HIGH | 2× | 401 | 400.75 |
| 88.2 k | minimalna | PRISTINE | 4× | 402 | 402.07 |
| 88.2 k | minimalna | EXTRA PRISTINE | 8× | 403 | 402.65 |
| 96.0 k | liniowa | HIGH | 2× | 490 | 490.00 |
| 96.0 k | liniowa | PRISTINE | 4× | 498 | 498.00 |
| 96.0 k | liniowa | EXTRA PRISTINE | 8× | 501 | 501.00 |
| 96.0 k | minimalna | HIGH | 2× | 410 | 409.76 |
| 96.0 k | minimalna | PRISTINE | 4× | 411 | 411.08 |
| 96.0 k | minimalna | EXTRA PRISTINE | 8× | 412 | 411.65 |
| 176.4 k | liniowa | HIGH | 2× | 834 | 834.00 |
| 176.4 k | liniowa | PRISTINE | 4× | 842 | 842.00 |
| 176.4 k | liniowa | EXTRA PRISTINE | 8× | 845 | 845.00 |
| 176.4 k | minimalna | HIGH | 2× | 754 | 753.79 |
| 176.4 k | minimalna | PRISTINE | 4× | 755 | 755.12 |
| 176.4 k | minimalna | EXTRA PRISTINE | 8× | 756 | 755.69 |
| 192.0 k | liniowa | HIGH | 2× | 851 | 851.00 |
| 192.0 k | liniowa | PRISTINE | 4× | 859 | 859.00 |
| 192.0 k | liniowa | EXTRA PRISTINE | 8× | 862 | 862.00 |
| 192.0 k | minimalna | HIGH | 2× | 771 | 770.86 |
| 192.0 k | minimalna | PRISTINE | 4× | 772 | 772.19 |
| 192.0 k | minimalna | EXTRA PRISTINE | 8× | 773 | 772.77 |

### Suchy i mokry wyrównane: przy wyłączonych modułach DELTA daje ciszę (`delta_cisza`)

Maksymalna wartość wyjścia DELTA (wszystkie fs, fazy, poziomy, tryby stereo): dokładnie 0
Różnica suchy/mokry (szum do 12 kHz, faza liniowa, fs 44100): -118.0 dBFS
Różnica suchy/mokry (szum do 12 kHz, faza liniowa, fs 96000): -151.1 dBFS
Faza minimalna, sinus 100 Hz −6 dBFS: różnica suchy/mokry -67.0 dBFS (faza minimalna z definicji nie jest liniowa – DELTA korzysta z toru odniesienia, więc mimo to daje ciszę).

### Po anti-overshoot true peak toru mokrego ≤ sufit (każdy oversampling, każda fs) (`sufit_true_peak`)

Sygnał: wielotony + impulsy + fragmenty naprzemienne + szum, +12 dB ponad sufit; CLASSIC, Filtr Clip wł., Box Tone MODERN wł. (najtrudniejszy przypadek).
Tolerancja: +0.1 dB.

| fs | Faza | Poziom | Sufit | True peak BS.1770 | Szczyt odniesienia 32× |
|---|---|---|---|---|---|
| 44.1 k | lin. | HIGH | 0.0 | -0.027 dBTP | -0.025 dB |
| 44.1 k | lin. | HIGH | -6.0 | -6.027 dBTP | -6.025 dB |
| 44.1 k | lin. | PRISTINE | 0.0 | -0.030 dBTP | -0.022 dB |
| 44.1 k | lin. | PRISTINE | -6.0 | -6.030 dBTP | -6.022 dB |
| 44.1 k | lin. | EXTRA PRISTINE | 0.0 | -0.030 dBTP | -0.022 dB |
| 44.1 k | lin. | EXTRA PRISTINE | -6.0 | -6.030 dBTP | -6.022 dB |
| 44.1 k | min. | HIGH | 0.0 | -0.029 dBTP | -0.028 dB |
| 44.1 k | min. | HIGH | -6.0 | -6.029 dBTP | -6.028 dB |
| 44.1 k | min. | PRISTINE | 0.0 | -0.027 dBTP | -0.024 dB |
| 44.1 k | min. | PRISTINE | -6.0 | -6.027 dBTP | -6.024 dB |
| 44.1 k | min. | EXTRA PRISTINE | 0.0 | -0.029 dBTP | -0.030 dB |
| 44.1 k | min. | EXTRA PRISTINE | -6.0 | -6.029 dBTP | -6.030 dB |
| 48.0 k | lin. | HIGH | 0.0 | -0.030 dBTP | -0.010 dB |
| 48.0 k | lin. | HIGH | -6.0 | -6.030 dBTP | -6.010 dB |
| 48.0 k | lin. | PRISTINE | 0.0 | -0.030 dBTP | -0.010 dB |
| 48.0 k | lin. | PRISTINE | -6.0 | -6.030 dBTP | -6.010 dB |
| 48.0 k | lin. | EXTRA PRISTINE | 0.0 | -0.030 dBTP | -0.010 dB |
| 48.0 k | lin. | EXTRA PRISTINE | -6.0 | -6.030 dBTP | -6.010 dB |
| 48.0 k | min. | HIGH | 0.0 | -0.030 dBTP | -0.027 dB |
| 48.0 k | min. | HIGH | -6.0 | -6.030 dBTP | -6.027 dB |
| 48.0 k | min. | PRISTINE | 0.0 | -0.029 dBTP | -0.029 dB |
| 48.0 k | min. | PRISTINE | -6.0 | -6.029 dBTP | -6.029 dB |
| 48.0 k | min. | EXTRA PRISTINE | 0.0 | -0.030 dBTP | -0.025 dB |
| 48.0 k | min. | EXTRA PRISTINE | -6.0 | -6.030 dBTP | -6.025 dB |
| 88.2 k | lin. | HIGH | 0.0 | -0.030 dBTP | -0.028 dB |
| 88.2 k | lin. | HIGH | -6.0 | -6.030 dBTP | -6.028 dB |
| 88.2 k | lin. | PRISTINE | 0.0 | -0.030 dBTP | -0.028 dB |
| 88.2 k | lin. | PRISTINE | -6.0 | -6.030 dBTP | -6.028 dB |
| 88.2 k | lin. | EXTRA PRISTINE | 0.0 | -0.030 dBTP | -0.028 dB |
| 88.2 k | lin. | EXTRA PRISTINE | -6.0 | -6.030 dBTP | -6.028 dB |
| 88.2 k | min. | HIGH | 0.0 | -0.030 dBTP | -0.030 dB |
| 88.2 k | min. | HIGH | -6.0 | -6.030 dBTP | -6.030 dB |
| 88.2 k | min. | PRISTINE | 0.0 | -0.030 dBTP | -0.028 dB |
| 88.2 k | min. | PRISTINE | -6.0 | -6.030 dBTP | -6.028 dB |
| 88.2 k | min. | EXTRA PRISTINE | 0.0 | -0.030 dBTP | -0.027 dB |
| 88.2 k | min. | EXTRA PRISTINE | -6.0 | -6.030 dBTP | -6.027 dB |
| 96.0 k | lin. | HIGH | 0.0 | -0.030 dBTP | -0.031 dB |
| 96.0 k | lin. | HIGH | -6.0 | -6.030 dBTP | -6.031 dB |
| 96.0 k | lin. | PRISTINE | 0.0 | -0.030 dBTP | -0.031 dB |
| 96.0 k | lin. | PRISTINE | -6.0 | -6.030 dBTP | -6.031 dB |
| 96.0 k | lin. | EXTRA PRISTINE | 0.0 | -0.030 dBTP | -0.031 dB |
| 96.0 k | lin. | EXTRA PRISTINE | -6.0 | -6.030 dBTP | -6.031 dB |
| 96.0 k | min. | HIGH | 0.0 | -0.030 dBTP | -0.027 dB |
| 96.0 k | min. | HIGH | -6.0 | -6.030 dBTP | -6.027 dB |
| 96.0 k | min. | PRISTINE | 0.0 | -0.030 dBTP | -0.030 dB |
| 96.0 k | min. | PRISTINE | -6.0 | -6.030 dBTP | -6.030 dB |
| 96.0 k | min. | EXTRA PRISTINE | 0.0 | -0.030 dBTP | -0.029 dB |
| 96.0 k | min. | EXTRA PRISTINE | -6.0 | -6.030 dBTP | -6.029 dB |
| 176.4 k | lin. | HIGH | 0.0 | -0.030 dBTP | -0.029 dB |
| 176.4 k | lin. | HIGH | -6.0 | -6.030 dBTP | -6.029 dB |
| 176.4 k | lin. | PRISTINE | 0.0 | -0.030 dBTP | -0.029 dB |
| 176.4 k | lin. | PRISTINE | -6.0 | -6.030 dBTP | -6.029 dB |
| 176.4 k | lin. | EXTRA PRISTINE | 0.0 | -0.030 dBTP | -0.029 dB |
| 176.4 k | lin. | EXTRA PRISTINE | -6.0 | -6.030 dBTP | -6.029 dB |
| 176.4 k | min. | HIGH | 0.0 | -0.030 dBTP | -0.029 dB |
| 176.4 k | min. | HIGH | -6.0 | -6.030 dBTP | -6.029 dB |
| 176.4 k | min. | PRISTINE | 0.0 | -0.030 dBTP | -0.030 dB |
| 176.4 k | min. | PRISTINE | -6.0 | -6.030 dBTP | -6.030 dB |
| 176.4 k | min. | EXTRA PRISTINE | 0.0 | -0.030 dBTP | -0.029 dB |
| 176.4 k | min. | EXTRA PRISTINE | -6.0 | -6.030 dBTP | -6.029 dB |
| 192.0 k | lin. | HIGH | 0.0 | -0.030 dBTP | -0.030 dB |
| 192.0 k | lin. | HIGH | -6.0 | -6.030 dBTP | -6.030 dB |
| 192.0 k | lin. | PRISTINE | 0.0 | -0.030 dBTP | -0.030 dB |
| 192.0 k | lin. | PRISTINE | -6.0 | -6.030 dBTP | -6.030 dB |
| 192.0 k | lin. | EXTRA PRISTINE | 0.0 | -0.030 dBTP | -0.030 dB |
| 192.0 k | lin. | EXTRA PRISTINE | -6.0 | -6.030 dBTP | -6.030 dB |
| 192.0 k | min. | HIGH | 0.0 | -0.030 dBTP | -0.032 dB |
| 192.0 k | min. | HIGH | -6.0 | -6.030 dBTP | -6.032 dB |
| 192.0 k | min. | PRISTINE | 0.0 | -0.030 dBTP | -0.030 dB |
| 192.0 k | min. | PRISTINE | -6.0 | -6.030 dBTP | -6.030 dB |
| 192.0 k | min. | EXTRA PRISTINE | 0.0 | -0.030 dBTP | -0.032 dB |
| 192.0 k | min. | EXTRA PRISTINE | -6.0 | -6.030 dBTP | -6.032 dB |

Największe przekroczenie sufitu (BS.1770): -0.027 dB.

### Aliasing przy 1×/2×/4×/8×/16× (sinusy wysokich częstotliwości) (`aliasing`)

HARD, sinus 0 dBFS przy suficie −12 dBFS (12 dB obcinania), anti-overshoot wyłączony (mierzymy sam oversampling).
Wartość = najsilniejszy prążek aliasingu w paśmie 20 Hz–20 kHz względem podstawowej [dBc].

| Częstotliwość | 1× | 2× | 4× | 8× | 16× |
|---|---|---|---|---|---|
| 5000 Hz | -16.3 | -38.1 | -50.1 | -61.6 | -74.5 |
| 10000 Hz | -10.3 | -21.9 | -38.1 | -55.6 | -62.0 |
| 15000 Hz | -10.3 | -16.3 | -38.6 | -49.8 | -59.6 |

### FILTR CLIP / LPF: mniej wysokich harmonicznych, sufit zachowany przez sam clipper (`filtr_clip`)

Sinus 1 kHz, 6 dB ponad sufit, 4×, bez anti-overshoot. Energia powyżej 8 kHz względem całości:

| Tryb | Filtr wył. | Filtr wł. |
|---|---|---|
| CLASSIC | -35.3 dB | -53.3 dB |
| MODERN | -38.3 dB | -49.1 dB |
| HARD | -31.8 dB | -52.4 dB |
Filtr wł., 1×, bez anti-overshoot, sygnał +12 dB ponad sufit −3 dBFS: szczyt wyjścia -3.000 dBFS.

### OBEJŚCIE: wyjście bit w bit równe wejściu (z latencją), bez trzasków (`obejscie`)

Przełączanie obejścia co 70 ms: maks. skok między próbkami 0.1295 (sinus z Gold: ok. 0.1306).

### DOSTROJENIE: zakresy ±12 dB, POŁĄCZ TRIM i przesunięcie (`trimy`)

| Przypadek | Wzmocnienie | Oczekiwane |
|---|---|---|
| wejście +6 | 6.000 dB | 6.0 dB |
| wyjście −12 | -12.000 dB | -12.0 dB |
| wejście +20 (ograniczone do +12) | 12.000 dB | 12.0 dB |
| wyjście −20 (ograniczone do −12) | -12.000 dB | -12.0 dB |
| POŁĄCZ: wejście +5 -> wyjście −5 | -0.000 dB | 0.0 dB |
| POŁĄCZ + przesunięcie +2 | 2.000 dB | 2.0 dB |
| POŁĄCZ: wejście −8, przesunięcie −1.5 | -1.500 dB | -1.5 dB |
| POŁĄCZ: wejście +12, przesunięcie −6 (wyjście −18 -> −12) | -0.000 dB | 0.0 dB |

### MIKS RÓWNOLEGŁY: suchy, mokry, POWIĄŻ, DELTA (`miks`)


### Przyciski M, MIKS RÓWNOLEGŁY 0–100 % i bufor przebiegu FALA (`wycisz_i_fala`)


### WYRÓWNAJ GŁOŚNOŚĆ: odsłuch na poziomie wejścia, wyłączone przy eksporcie, obejście bez zmian (`wyrownanie_glosnosci`)


### Mierniki trybów skali: RMS, VU wejścia, bufor widma, historia przycięcia (`mierniki_etap3`)


### STEREO: POŁĄCZONY / L-P / M-S (`stereo`)


### ZEGAR CLIP: wartość i czas zgodne z sygnałem testowym (`zegar_clip`)

fs 44100: MAKS. CLIP 4.000 dB (oczekiwano 4.000), czas 11.2500 s (oczekiwano 11.2500)
fs 48000: MAKS. CLIP 4.000 dB (oczekiwano 4.000), czas 11.2500 s (oczekiwano 11.2500)
fs 96000: MAKS. CLIP 4.000 dB (oczekiwano 4.000), czas 11.2500 s (oczekiwano 11.2500)

### 0 alokacji w wątku audio przy dowolnych zmianach parametrów (`alokacje`)

fs 44100: alokacje w 600 blokach z losowymi zmianami (także oversamplingu, fazy, stereo, odsłuch/eksport): 0
fs 192000: alokacje w 600 blokach z losowymi zmianami (także oversamplingu, fazy, stereo, odsłuch/eksport): 0

### Losowa automatyzacja wszystkich parametrów: wyjście zawsze skończone (`losowa_automatyzacja`)

Przetworzono 1985450 próbek z losowymi parametrami i sygnałami skrajnymi.

### VU wyjścia: kalibracja RMS sinusa i czas narastania 300 ms (`vu_balistyka`)

Sinus 1 kHz o RMS −18 dBFS: VU -18.01 dBFS RMS, narastanie do 99 %: 299 ms (norma VU: 300 ms).

### Mierniki toru: wejście po Input Trim, wyjście po Output Trim (`mierniki_toru`)

Sinus 1 kHz −23 dBFS stereo, trim wejścia +3, wyjścia −5: LUFS wej. -19.99, wyj. -24.99
