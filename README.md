# Mateo Choir – VST3 (Windows 64-bit)

Wtyczka, która z jednego wokalu robi chórek do 5 śpiewaków: harmonie zgodne z akordami, sekcje utworu, humanizacja i pogłos. Działa w czasie rzeczywistym w DAW. Ma standardowy wygląd Mateo: czerwony panel, drewniana obudowa, okrągłe logo **M** i pokrętła 3D.

![Mixer](docs/mixer.png)
![Editor](docs/editor.png)

## Funkcje

| Moduł | Co robi |
|---|---|
| **5 kart śpiewaków** | twarz, wybór śpiewaka, partia, **CHARACTER** (barwa: ciemniej/jaśniej), **VOLUME**, **PAN**, dioda ON/OFF, **S** (solo), miernik |
| **10 śpiewaków** | Ola (sopran), Zuza (mezzo), Kasia (alt), Marta (sopran), Ewa (mezzo), Tomek (tenor), Kuba (baryton), Bartek (tenor), Piotr (bas), Adam (baryton). Każdy ma własną barwę, vibrato i nawyk rytmiczny |
| **Partie** | Lead (jak oryginał), Unison (dubel czysto w skali), Harmony +1/+2/+3 (nad melodią), −1/−2/−3 (pod melodią), Octave +/− |
| **SOURCE** | głośność oryginalnego wokalu, ON/OFF (OFF = sam chór), solo |
| **CHOIR** | głośność całego chóru + mierniki L/P |
| **Sekcje A–H** | 8 sekcji (Verse, Pre-Chorus, Chorus…). Każda ma własnych śpiewaków, partie, akordy, Timing/Variation/Detune/Reverb. Przełączasz je kliknięciem albo automatyką parametru **Section** w DAW. Prawy klik: zmiana nazwy, kopiowanie, reset |
| **HARMONY ENGINE** | **KEY**, **SCALE** (7 skal), **CHORDS FROM**: Chord Lane / MIDI In / Key Only, **HARMONIZE** (CHORD ↔ MELODY), **SMOOTH** (płynność przejść), **DETECT KEY** (rozpoznaje tonację z wokalu) |
| **Chord Lane** (widok EDITOR) | 1–16 taktów akordów na sekcję, od wybranego taktu DAW, zsynchronizowane z tempem i pozycją projektu |
| **ENSEMBLE** | **TIMING** (5 pozycji: Ahead … Behind), **VARIATION** (mikro-przesunięcia na każdej nucie), **DETUNE** (Off/Low/Medium/High), **REVERB** |
| **PERFORMANCE** | **VIBRATO**, **LIFE** (auto-character: barwa i głośność każdego śpiewaka delikatnie „żyją”), **WIDTH** (szerokość stereo) |
| **EDITOR** | podgląd wysokości na żywo: wokal (biały) i każdy głos w swoim kolorze, klawiatura, tonacja, akordy |
| **MIDI** | w trybie MIDI In zagrane akordy ustawiają harmonię (zostają do następnego akordu) |
| **Inne** | skalowanie okna 60–160%, podpowiedzi po najechaniu, bypass z kompensacją opóźnienia, pełny zapis w projekcie |

## Czym różni się od ReSing Choir

- ReSing Choir to samodzielna aplikacja z modelami AI prawdziwych śpiewaków, które renderuje offline. **Mateo Choir to wtyczka VST3 działająca na żywo.** Głosy powstają z Twojego własnego wokalu (zmiana wysokości z zachowaniem formantów + barwa śpiewaka), więc nie zabrzmią jak zupełnie inna osoba tak przekonująco jak modele AI.
- Najlepiej działa na czystym, suchym, jednogłosowym wokalu (bez pogłosu i dubli).
- Piano roll pokazuje głosy na żywo, ale nie rysujesz w nim nut ręcznie. Harmonię ustawiasz partią, tonacją, akordami i suwakiem HARMONIZE.
- Zamiast eksportu stemów: daj **S** na jednym głosie, wyłącz SOURCE i zbounce’uj ścieżkę w DAW.
- Opóźnienie to ok. 100 ms. DAW kompensuje je automatycznie, ale wtyczka jest do miksu, nie do odsłuchu podczas nagrywania.

## Budowanie przez GitHub (tak jak poprzednie wtyczki Mateo)

1. Załóż nowe repozytorium, np. **MateoChoir**.
2. Wgraj **wszystkie** pliki z tego folderu, razem z ukrytym folderem `.github`.
3. Wejdź w **Actions** → *Build Mateo Choir (Windows VST3)*. Uruchamia się samo po wgraniu, albo kliknij **Run workflow**.
4. Po zakończeniu (ok. 10–15 min) pobierz artefakt **MateoChoir-VST3-Windows-x64** i rozpakuj.
5. Skopiuj folder **`Mateo Choir.vst3`** do `C:\Program Files\Common Files\VST3\` i przeskanuj wtyczki w DAW.

## Twarze śpiewaków

- Przy budowaniu skrypt `scripts/download_faces.sh` pobiera 10 losowych twarzy wygenerowanych przez AI (to ludzie, którzy nie istnieją). Pobiera je z fakeface.rest, a gdy to nie zadziała, z thispersondoesnotexist.com. Twarze trafiają do środka wtyczki.
- We wtyczce: **kostka** na zdjęciu pobiera nową losową twarz, a **kliknięcie w zdjęcie** pozwala wczytać własne zdjęcie albo przywrócić oryginał. Zdjęcia zapisują się w `%APPDATA%\Mateo\Mateo Choir\Faces`.
- Jeśli jakiejś twarzy nie udało się pobrać przy budowaniu, wtyczka pobierze ją sama przy pierwszym otwarciu (potrzebny internet).
- Własne twarze na stałe: wrzuć do repo `Resources/faces/face_0.jpg … face_9.jpg` (0–4 to kobiety: Ola, Zuza, Kasia, Marta, Ewa; 5–9 to mężczyźni: Tomek, Kuba, Bartek, Piotr, Adam).

## Szybki start

1. Wstaw Mateo Choir na ścieżkę z wokalem. Na ścieżce stereo chór jest stereo, na monofonicznej wyjście jest mono.
2. Ustaw **KEY/SCALE** albo puść kawałek wokalu i kliknij **DETECT KEY**.
3. W widoku **EDITOR** kliknij takty w linii **CHORDS** i wybierz akordy. Możesz też ustawić *Chords from: MIDI In* i wysyłać akordy z ścieżki MIDI.
4. Wybierz śpiewaków i partie, a potem ustaw **HARMONIZE**: CHORD to głosy na dźwiękach akordu, MELODY to głosy równoległe do melodii.
5. Dla zwrotki i refrenu ustaw różne sekcje i automatyzuj parametr **Section**.

## Struktura projektu

- `Source/ChoirEngine.*` – DSP: detekcja wysokości (YIN), PSOLA z formantami, silnik harmonii, humanizacja, pogłos
- `Source/PluginProcessor.*` – parametry, sekcje, MIDI, transport DAW, zapis stanu
- `Source/PluginEditor.*`, `Source/Components.*`, `Source/MateoLookAndFeel.*` – interfejs w stylu Mateo
- `Source/FaceStore.*` – zdjęcia śpiewaków (wbudowane, pobierane, własne)
- `tests/` – testy DSP i renderowanie zrzutów ekranu (`-DMATEO_BUILD_TESTS=ON`, niepotrzebne do wtyczki)
