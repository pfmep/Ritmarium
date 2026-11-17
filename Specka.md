# Ritmarijum, detektor i generator ritmova

## 1. Glazbeni identitet i svrha

**Ciljani zvuk:** organski, hipnotički, mediteransko-orijentalni i keltski ritmovi.
Inspiracija: Dead Can Dance, Tool, Hadouk Trio, Anouar Brahem, René Aubry.

**Zvučna paleta:** okvirni bubnjevi (bendir, bodhrán, tar, riq), glinene i ručne udaraljke (udu, darabuka, cajon).

Ritmarijum je isključivo **ritmički** alat i ne proizvodi zvuk. Generira MIDI note koje sviraju instrumenti iza njega (Bitwig Drum Machine, Sampler). Melodijske udaraljke i generiranje visine tona nisu dio opsega.

**Temeljno načelo:** ritam je osnova glazbe. Tempo i mjera dolaze iz odsviranog ritma, a projekt u Bitwigu prilagođava se njima, a ne obrnuto.

## 2. Glazbena logika i algoritmi

Aplikacija ne koristi nasumični kaos, nego kontrolirani, organski red.

### 2.1 Pametna MIDI detekcija (ulaz)

- Korisnik slobodno svira osnovnu ideju na MIDI klavijaturi s najviše 3 tipke i pauzama. Transport u Bitwigu ne mora biti pokrenut.
  - **Dum**: duboki udarac, naglasak
  - **Tak**: visoki udarac, dob
  - **Slap**: ukras
- Tipke za Dum, Tak i Slap su podesive (zadano: C3, D3, E3).
- Korisnik treba odsvirati **najmanje 2 ponavljanja** ciklusa.
- Algoritam:
  1. **Detektira tempo** iz odsviranog (BPM s decimalom, uz opciju zaokruživanja na cijeli BPM).
  2. **Prepoznaje ciklus i mjeru** (npr. 5/8, 7/8, 9/8, 4/4) pomoću periodičnosti udaraca. Podržani su i **složeni ciklusi** s promjenom mjere unutar istog Capturea: npr. 7/8 + 9/8 tretira se kao jedan ciklus od 16/8 s unutarnjim grupiranjem 7+9, koje se čuva i prikazuje.
  3. Zbog dvosmislenosti (7/8 ili 7/4, dvostruki ili polovični tempo) nudi **do 3 kandidata** poredana po vjerojatnosti. Korisnik bira kandidata ili ručno ispravlja tempo i mjeru.
  4. **Čuva ljudski osjećaj**: za svaki korak pamti micro-timing (pomak od grida) i velocity kao **groove predložak**.
  5. **Čisti grube pogreške**: udarac koji od grida odstupa više od praga (zadano ±30 % koraka, podesivo) smatra se pogreškom i ispravlja se.

### 2.2 Euklidski algoritam

Ravnomjerno raspoređuje zadani broj udaraca *k* unutar *n* koraka, za parne i neparne cikluse, s parametrom **rotacije**.

### 2.3 Aksak grupiranje

Dijeli neparne mjere u prirodne kombinacije kratkih (2) i dugih (3) pulseva, npr. 2+2+3 za 7/8 ili 2+2+2+3 za 9/8. Aksak i Euklid dijele istu jezgru, jer E(3,7) daje 2+2+3. Korisnik može birati i alternativne rasporede (3+2+2, 2+3+2).

### 2.4 Vjerojatnost i ghost notes

- Glavni udarci (Dum, Tak) su fiksni.
- Ghost notes su tihi ukrasi s **postotkom vjerojatnosti** okidanja (0–100 %) i vlastitim rasponom velocityja, kako ritam ne bi bio statičan.
- Slučajnost koristi **seed**, tako da se isti rezultat može ponoviti.

### 2.5 Poliritmija

- Svi slojevi dijele **isto trajanje ciklusa** (detektirani ciklus), a svaki ima vlastiti broj jednakih koraka unutar tog trajanja. Primjer: 3 protiv 5 protiv 7 znači tri sloja čiji se koraci dijele na 3, 5 i 7 jednakih dijelova istog ciklusa.
- Unutar svog sloja udarci se raspoređuju Euklidom (*k* od *n* koraka uz rotaciju).
- Slojevi se poravnavaju na početku svakog ciklusa.
- Do **4 sloja**: osnovni (odsvirani) ritam i do 3 poliritmička sloja. Svaki sloj ima vlastitu MIDI notu, velocity, vjerojatnost i groove predložak.

#### Uloge poliritmičkih slojeva

Poliritmički slojevi ne koriste uloge odsviranog ritma (Dum, Tak, Slap, Ghost), nego vlastite, kako ne bi rušili glavne naglaske:

| Uloga | Funkcija | Gustoća | Primjer zvuka | Zadana nota |
|---|---|---|---|---|
| **Temelj** | Rijetki duboki udarci koji se protežu kroz ciklus i daju osjećaj dugog, hipnotičkog vala | malo koraka (2–3) | udu bas, veliki bendir | G#1 / 44 |
| **Kontra** | Naglasci koji namjerno padaju između Dum i Tak i stvaraju napetost | srednje (5 ili 7) | rub tara, cajon | A#1 / 46 |
| **Tekstura** | Gust, tih sloj koji „svjetluca" ispod svega | puno koraka (7–11), niski velocity | riq zvončići, bodhrán prsti, shaker | C2 / 48 |

- Redoslijed dodavanja: 1 sloj = Kontra; 2 sloja = Kontra + Temelj; 3 sloja = Kontra + Temelj + Tekstura.
- Zadani broj koraka sloja bira se tako da se razlikuje od broja koraka osnovnog ciklusa i po mogućnosti s njim nema zajednički djelitelj, da bi nastao pravi poliritam. Primjer za 7/8: Temelj 3, Kontra 5, Tekstura 11.
- Korisnik može promijeniti broj koraka, gustoću i notu svakog sloja.

## 3. Sučelje (UI/UX)

Sučelje je podijeljeno u 3 zone.

### 3.1 Gornja zona: Capture

- Gumb za snimanje (arm, zatim snimanje od prvog udarca i stop).
- Vizualni prikaz odsviranih udaraca po ulozi (Dum, Tak, Slap).
- Ispis prepoznatog tempa i mjere te popis kandidata za odabir.
- Gumb **„Postavi tempo projekta"** (vidi 4.2).

### 3.2 Središnja zona: radijalni sekvencer

- Koncentrični krugovi, jedan po sloju. Svi krugovi predstavljaju isti ciklus (puni krug), podijeljen na broj koraka pojedinog sloja, što vizualno prikazuje poliritam.
- Kazaljka reprodukcije kruži sinkrono s transportom.
- Brzo mijenjanje gustoće (*k*), broja koraka (*n*), rotacije i vjerojatnosti za svaki sloj, mišem izravno na krugu.

### 3.3 Donja zona: varijante ritma

Na temelju odsvirane ideje aplikacija nudi 4 varijante:

1. **Osnova**: očišćeni ulaz s groove predloškom.
2. **Organski**: osnova uz dodane ghost notes.
3. **Poliritam**: osnova uz **1–3 dodana poliritmička sloja** (Kontra, Temelj, Tekstura; vidi 2.5).
4. **Mutacija**: alternativni rasporedi (rotacije, aksak permutacije) uz zadržane glavne naglaske. Ima parametar intenziteta mutacije, gumb za novu generaciju (novi seed) i zaključavanje pojedinih slojeva.

Klik na varijantu je aktivira u pluginu.

## 4. Integracija s Bitwig Studiom

**Ciljane verzije:** Bitwig Studio 5 (završno, iMac 2013 / Catalina) i Bitwig Studio 6.1.4 (razvoj, MacBook Air 2017 / Monterey). Plugin i Controller Extension moraju raditi u obje verzije, pa se koriste samo mogućnosti koje postoje u Bitwigu 5.

### 4.1 Plugin

- Formati: **CLAP** (primarni, kategorija `note-effect`) i **VST3**.
- Postavlja se kao Note FX ispred Bitwigovih instrumenata (Drum Machine, Sampler).
- **Mapiranje uloga i slojeva na MIDI note** je podesivo i sprema se kao preset. Zadano mapiranje prati raspored Bitwig Drum Machinea (Dum = C1/36, Tak = D1/38, Slap = E1/40, ghost = F#1/42, Temelj = G#1/44, Kontra = A#1/46, Tekstura = C2/48).
- Dolazne note s klavijature ne propuštaju se dalje dok je Capture aktivan. Izvan Capturea propuštanje se može uključiti.
- Cijelo stanje (snimljeni capture, groove predložak, varijante, parametri) sprema se u Bitwig projekt.

### 4.2 Prilagodba tempa projekta

Tempo dolazi iz detekcije. Kako VST3 i CLAP plugin ne mogu sami mijenjati tempo hosta, uz plugin dolazi i **Bitwig Controller Extension** (Java). Extension prima detektirani tempo i mjeru od plugina preko lokalne veze (localhost) i postavlja **i tempo i takt (time signature)** projekta.

- Gumb „Postavi tempo projekta" u Capture zoni šalje tempo i takt u Bitwig.
- Kod složenog ciklusa (vidi 2.1) postavlja se ukupni takt ciklusa, npr. 16/8 za 7/8 + 9/8.
- Ako extension nije instaliran, plugin jasno prikazuje tempo za ručni unos (uz kopiranje jednim klikom).
- Nakon prilagodbe tempa reprodukcija se sinkronizira s transportom Bitwiga (početak ciklusa na početku takta).

### 4.3 Transport

- Kad transport stoji, Capture radi slobodno, a generator ne svira.
- Kad transport svira, generator svira odabranu varijantu, poravnatu s pozicijom transporta.
- Ako se tempo projekta naknadno promijeni, ritam se reproducira u novom tempu, a micro-timing se skalira proporcionalno.

### 4.4 Drag & drop MIDI

- Bilo koja od 4 varijante može se mišem povući izravno na traku ili u clip launcher u Bitwigu.
- Exportira se MIDI datoteka (960 PPQ) duljine N ciklusa, gdje je N podesiv (zadano 4). Poliritmički udarci izvan osnovnog grida zadržavaju točan položaj.

### 4.5 Modulacija

- Ključni parametri izloženi su kao automatizabilni, za Bitwigove modulatore (LFO, Random) i automatizaciju:
  - **kontinuirani**: vjerojatnost ghost notes, raspon velocityja, intenzitet groovea, intenzitet mutacije;
  - **diskretni**: *k*, *n* i rotacija po sloju, odabrana varijanta.
- Promjene diskretnih parametara primjenjuju se **kvantizirano na granici ciklusa**, kako ritam ne bi „pucao" usred ciklusa.

## 5. Platforma i tehnički zahtjevi

- **Samo macOS.** Windows verzija nije potrebna.
- Mora raditi na **iMacu iz 2013. (Intel) s macOS Catalina (10.15)** i na novijim Macovima: Universal binary (x86_64 + arm64), deployment target 10.15.
- Lagan 2D UI bez zahtjevnog GPU renderiranja.
- Razvojno testiranje: MacBook Air 2017, macOS Monterey 12.7.6, Bitwig 6.1.4.
- Završno testiranje: stvarni iMac 2013, macOS Catalina, Bitwig 5.
- Predloženi stack: JUCE 8 (C++) + clap-juce-extensions za plugin, Java za Bitwig Controller Extension.
- Distribucija: za javno izdanje potrebni su potpisivanje i notarizacija (Apple Developer račun). Za osobnu upotrebu nisu potrebni.

## 6. Kriteriji uspjeha

- Detekcija ispravno prepoznaje tempo (±1 BPM) i mjeru kao prvog kandidata u ≥ 90 % slučajeva za 4/4, 5/8, 7/8 i 9/8, uz 2 odsvirana ponavljanja.
- Ispravni kandidat nalazi se među ponuđenima u ≥ 98 % slučajeva.
- Nema čujnih kašnjenja ni pucketanja pri 44,1/48 kHz i bufferu od 256 uzoraka na iMacu 2013.
- Drag & drop proizvodi klip koji zvuči identično reprodukciji u pluginu.

## 7. Faze razvoja

1. **Generator (MVP)**: Note FX (CLAP + VST3), Euklid i aksak po sloju, rotacija, vjerojatnost i ghost notes, mapiranje nota, reprodukcija uz transport. Razvoj na MacBook Airu, provjera na iMacu 2013.
2. **Capture i detekcija**: slobodno snimanje, detekcija tempa i mjere s kandidatima, groove predložak, čišćenje pogrešaka.
3. **Prilagodba tempa**: Bitwig Controller Extension i veza s pluginom.
4. **Varijante i drag & drop**: Osnova, Organski, Poliritam, Mutacija i MIDI export.
5. **Radijalni sekvencer i modulacija**: koncentrični krugovi, uređivanje mišem, automatizabilni parametri s kvantizacijom na granicu ciklusa.

## 8. Otvorena pitanja

Trenutno nema otvorenih pitanja.
