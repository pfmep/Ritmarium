# Ritmarium

MIDI Note FX plugin (CLAP + VST3) za Bitwig Studio koji generira organske, aksak i poliritmičke ritmove. Cijela specifikacija je u [Specka.md](Specka.md).

**Trenutna faza:** 1, generator (MVP). Capture i detekcija, Controller Extension, varijante i radijalni UI dolaze u kasnijim fazama.

## Struktura

```
src/core/     ritmička jezgra, čisti C++17 bez JUCE-a (Euklid, aksak, sekvencer)
src/plugin/   JUCE plugin: parametri, transport, MIDI izlaz
tests/        testovi jezgre
```

## Preduvjeti (MacBook Air 2017, Monterey 12.7.6)

Aplikacija Xcode **nije potrebna**. Dovoljni su Appleovi **Command Line Tools** (kompajler `clang`, linker, macOS SDK i `git`) te CMake.

### 1. Command Line Tools

```sh
xcode-select --install
```

Otvorit će se prozor za instalaciju. Nakon instalacije provjerite:

```sh
xcode-select -p      # treba ispisati /Library/Developer/CommandLineTools
clang --version      # Apple clang 14.x
git --version
```

Ako `xcode-select --install` javi da paket nije dostupan, preuzmite **Command Line Tools for Xcode 14.2** s [developer.apple.com/download/all](https://developer.apple.com/download/all/). Za preuzimanje treba besplatan Apple ID. Verzija 14.2 je zadnja koja radi na Montereyu.

### 2. CMake (≥ 3.22)

Preuzmite instalacijski paket (`.dmg`) s [cmake.org/download](https://cmake.org/download/), prebacite CMake.app u Applications i dodajte naredbu `cmake` u terminal:

```sh
sudo "/Applications/CMake.app/Contents/bin/cmake-gui" --install
cmake --version
```

### Napomene

- Prvi build preuzima JUCE 8.0.4 i clap-juce-extensions pa treba internet.
- Build koristi zadani CMake generator (Unix Makefiles). **Nemojte** dodavati `-G Xcode`, jer on traži aplikaciju Xcode.
- Na iMacu 2013 ne treba ništa od ovoga. Tamo se samo kopiraju gotovi pluginovi.

## Build

```sh
# kod s GitHuba (prvi put); kasnije samo: git pull
git clone https://github.com/pfmep/Ritmarium.git
cd Ritmarium

# samo testovi jezgre (brzo, bez JUCE-a)
cmake -B build-tests -DRITMARIUM_BUILD_PLUGIN=OFF
cmake --build build-tests -j4
ctest --test-dir build-tests --output-on-failure

# plugin (Universal binary, macOS 10.15+)
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j4
```

VST3 se nakon builda automatski kopira u `~/Library/Audio/Plug-Ins/VST3/`. CLAP treba kopirati ručno:

```sh
mkdir -p ~/Library/Audio/Plug-Ins/CLAP
cp -R "$(find build -name 'Ritmarium.clap' -maxdepth 5 | head -1)" ~/Library/Audio/Plug-Ins/CLAP/
```

Za brži razvoj na MacBook Airu može se graditi samo za Intel:
`cmake -B build -DCMAKE_BUILD_TYPE=Debug -DCMAKE_OSX_ARCHITECTURES=x86_64`

### Prijenos na iMac 2013

Kopirajte `Ritmarium.clap` i `Ritmarium.vst3` u iste mape na iMacu. Plugin nije potpisan, pa ga macOS može blokirati. U tom slučaju ukloni quarantine:

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/CLAP/Ritmarium.clap
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Ritmarium.vst3
```

## Korištenje u Bitwigu

1. Na instrument traci s **Drum Machineom** dodajte *Ritmarium* (CLAP) u Note FX lanac, ispred Drum Machinea.
2. Postavite takt projekta na mjeru ciklusa (zadano 7/8) i pokrenite transport.
3. Parametri (generički prikaz, radijalni UI dolazi u fazi 5):

| Grupa | Parametri |
|---|---|
| Ciklus | pulsevi (2–32), jedinica pulsa (1/4, 1/8, 1/16), Dum aksak, aksak varijanta, seed, propusti ulaz |
| Dum, Tak, Slap | uklj., udarci, rotacija, nota, velocity, vjerojatnost |
| Ghost | uklj., nota, velocity, vjerojatnost (popunjava prazne korake osnove) |
| Temelj, Kontra, Tekstura | kao osnova + **koraci** (vlastita podjela istog ciklusa = poliritam) |

Promjene udaraca, koraka, rotacije, ciklusa i seeda primjenjuju se **na sljedećoj granici ciklusa**. Uključivanje, nota, velocity i vjerojatnost primjenjuju se odmah.

Zadane note (Bitwig označava note tako da je MIDI 60 = C3, pa je 36 = C1, prvi pad Drum Machinea):

| Uloga | MIDI broj | Nota u Bitwigu | Pad u Drum Machineu |
|---|---|---|---|
| Dum | 36 | C1 | 1 |
| Tak | 38 | D1 | 3 |
| Slap | 40 | E1 | 5 |
| Ghost | 42 | F#1 | 7 |
| Temelj | 44 | G#1 | 9 |
| Kontra | 46 | A#1 | 11 |
| Tekstura | 48 | C2 | 13 |

Broj pada vrijedi kad mreža Drum Machinea počinje od C1, što je zadano. Neke klavijature i drugi programi istu notu 36 prikazuju kao C2 (gdje je 60 = C4), ali MIDI broj je uvijek isti.

## Popis za provjeru (faza 1)

- [x] Testovi jezgre prolaze (`ctest`).
- [x] Zadani 7/8 ritam svira sinkrono s metronomom, bez pomaka nakon više minuta.
- [ - ] Loop u aranžeru: ritam ostaje poravnat nakon skoka natrag.
- [x] Promjena „Ciklus (pulsevi)" usred reprodukcije čeka kraj ciklusa.
- [ ] Bitwig LFO/Random modulator na vjerojatnosti i udarcima radi.
- [ ] Spremanje i ponovno otvaranje projekta čuva sve parametre.
- [ ] Bitwig 5 (iMac 2013, Catalina): učitavanje i reprodukcija; opterećenje CPU-a zanemarivo.
- [ ] VST3 verzija: provjeriti da Bitwig prihvaća plugin bez audio kanala u Note FX slotu.

## Poznata ograničenja faze 1

- Nakon skoka u transportu ciklusi se ponovno poravnavaju s početkom projekta.
- MIDI izlaz je na kanalu 1.
- Nema groove predloška (micro-timing): dolazi s Captureom u fazi 2.
