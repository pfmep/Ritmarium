# Ritmarijum

MIDI Note FX plugin (CLAP + VST3) za Bitwig Studio koji generira organske, aksak i poliritmičke ritmove. Cijela specifikacija je u [Specka.md](Specka.md).

**Trenutna faza:** 1, generator (MVP). Capture i detekcija, Controller Extension, varijante i radijalni UI dolaze u kasnijim fazama.

## Struktura

```
src/core/     ritmička jezgra, čisti C++17 bez JUCE-a (Euklid, aksak, sekvencer)
src/plugin/   JUCE plugin: parametri, transport, MIDI izlaz
tests/        testovi jezgre
```

## Preduvjeti (MacBook Air 2017, Monterey 12.7.6)

1. **Xcode 14.2** (zadnji koji radi na Monterey) ili barem Command Line Tools: `xcode-select --install`
2. **CMake ≥ 3.22**: instalacijski paket s [cmake.org](https://cmake.org/download/); zatim u terminalu
   `sudo "/Applications/CMake.app/Contents/bin/cmake-gui" --install`
3. **Git** (dolazi s Command Line Tools).

Prvi build preuzima JUCE 8.0.4 i clap-juce-extensions pa treba internet.

## Build

```sh
# samo testovi jezgre (brzo, bez JUCE-a)
cmake -B build-tests -DRITMARIJUM_BUILD_PLUGIN=OFF
cmake --build build-tests -j4
ctest --test-dir build-tests --output-on-failure

# plugin (Universal binary, macOS 10.15+)
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j4
```

VST3 se nakon builda automatski kopira u `~/Library/Audio/Plug-Ins/VST3/`. CLAP treba kopirati ručno:

```sh
mkdir -p ~/Library/Audio/Plug-Ins/CLAP
cp -R "$(find build -name 'Ritmarijum.clap' -maxdepth 5 | head -1)" ~/Library/Audio/Plug-Ins/CLAP/
```

Za brži razvoj na MacBook Airu može se graditi samo za Intel:
`cmake -B build -DCMAKE_BUILD_TYPE=Debug -DCMAKE_OSX_ARCHITECTURES=x86_64`

### Prijenos na iMac 2013

Kopirajte `Ritmarijum.clap` i `Ritmarijum.vst3` u iste mape na iMacu. Plugin nije potpisan, pa ga macOS može blokirati. U tom slučaju ukloni quarantine:

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/CLAP/Ritmarijum.clap
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Ritmarijum.vst3
```

## Korištenje u Bitwigu

1. Na instrument traci s **Drum Machineom** dodajte *Ritmarijum* (CLAP) u Note FX lanac, ispred Drum Machinea.
2. Postavite takt projekta na mjeru ciklusa (zadano 7/8) i pokrenite transport.
3. Parametri (generički prikaz, radijalni UI dolazi u fazi 5):

| Grupa | Parametri |
|---|---|
| Ciklus | pulsevi (2–32), jedinica pulsa (1/4, 1/8, 1/16), Dum aksak, aksak varijanta, seed, propusti ulaz |
| Dum, Tak, Slap | uklj., udarci, rotacija, nota, velocity, vjerojatnost |
| Ghost | uklj., nota, velocity, vjerojatnost (popunjava prazne korake osnove) |
| Temelj, Kontra, Tekstura | kao osnova + **koraci** (vlastita podjela istog ciklusa = poliritam) |

Promjene udaraca, koraka, rotacije, ciklusa i seeda primjenjuju se **na sljedećoj granici ciklusa**. Uključivanje, nota, velocity i vjerojatnost primjenjuju se odmah.

Zadane note: Dum 36, Tak 38, Slap 40, Ghost 42, Temelj 44, Kontra 46, Tekstura 48.

## Popis za provjeru (faza 1)

- [ ] Testovi jezgre prolaze (`ctest`).
- [ ] Bitwig 6.1.4 (MacBook Air): CLAP i VST3 se učitavaju u Note FX slot.
- [ ] Zadani 7/8 ritam svira sinkrono s metronomom, bez pomaka nakon više minuta.
- [ ] Loop u aranžeru: ritam ostaje poravnat nakon skoka natrag.
- [ ] Promjena „Ciklus (pulsevi)" usred reprodukcije čeka kraj ciklusa.
- [ ] Bitwig LFO/Random modulator na vjerojatnosti i udarcima radi.
- [ ] Spremanje i ponovno otvaranje projekta čuva sve parametre.
- [ ] Bitwig 5 (iMac 2013, Catalina): učitavanje i reprodukcija; opterećenje CPU-a zanemarivo.
- [ ] VST3 verzija: provjeriti da Bitwig prihvaća plugin bez audio kanala u Note FX slotu.

## Poznata ograničenja faze 1

- Nakon skoka u transportu ciklusi se ponovno poravnavaju s početkom projekta.
- MIDI izlaz je na kanalu 1.
- Nema groove predloška (micro-timing): dolazi s Captureom u fazi 2.
