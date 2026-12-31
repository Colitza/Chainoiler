# Imprimante 3D din debara: listă și calcul de putere

Ultima actualizare: 2026-12-13. Alimentare: 230 V. Circuitul actual din debara nu e cunoscut.

## Imprimante

| # | Imprimantă | Tip | Vârf (încălzire) | Medie la printare | Sursa cifrelor |
|---|---|---|---|---|---|
| 1 | Bambu Lab H2S | FDM | 1800 W | ~200 W (PC: 330 W) | wiki Bambu |
| 2 | Bambu Lab X2D | FDM | 1600 W | ~250 W (PC: ~550 W) | fișa tehnică Bambu |
| 3 | Creality K1 Max | FDM | 1000 W | ~200 W | Creality |
| 4 | Creality K1 | FDM | 350 W | ~120 W | Creality |
| 5 | Anycubic Kobra 3 | FDM | ~400 W | ~120 W | neconfirmat oficial |
| 6 | Creality Halot One | SLA (rășină) | ~100 W | ~50 W | estimare |
| 7 | „Frank” (construcție proprie) | FDM | 1500 W | ~400 W (presupus) | de la proprietar |
| 8 | Mini (construcție proprie) | FDM | 400 W | ~120 W (presupus) | de la proprietar |
| | **Total** | | **7150 W (31 A)** | **~1460 W (6,3 A)** | |

Valorile marcate „estimat”, „neconfirmat” sau „presupus” trebuie verificate cu un wattmetru de priză.

## Situația actuală (2026-12-13)

H2S, X2D, K1 Max și K1 sunt pe același prelungitor cu cablu 2 x 1,5 mm² (probabil fără împământare), într-o priză protejată de un automat C16.

- Vârf dacă pornesc toate patru odată: 4750 W (20,7 A).
- Vârf dacă pornesc pe rând: ~2370 W (10,3 A).
- Medie la printare: ~770 W (3,3 A); cu PC ~1200 W (5,2 A).
- Măsurat de proprietar: X2D + H2S + K1 + K1 Max printând PETG, toate odată: sub 1 kW (~4,3 A). Confirmă estimarea.
- Automatul C16 nu sare repede la 20 A (poate ține minute întregi), deci nu protejează prelungitorul la vârfurile de încălzire.
- Prelungitorul de 1,5 mm² duce cel mult 16 A desfășurat complet, adesea doar 10 A (vezi eticheta). Două imprimante grele care se încălzesc odată (~3400 W, 14,8 A) îl duc la limită.
- Lipsește împământarea, iar H2S, X2D și K1 Max au pat încălzit la 230 V și carcasă metalică.
- De înlocuit cu cablu 3 x 2,5 mm² (cu împământare), pe circuit de 16 A cu diferențial 30 mA.

## Concluzii

- Toate pornite odată: 31 A. Nu încap pe un singur circuit de 16 A.
- Pornite pe rând: vârf ~3060 W (13,3 A). Tot peste limita sigură de ~12,8 A (80% din 16 A).
- Imprimantele „grele” sunt H2S, X2D, Frank și K1 Max. Oricare două care se încălzesc în același timp trag 2500–3400 W.

## Împărțirea recomandată: 3 circuite dedicate

Fiecare circuit: 16 A, cablu Cu 2,5 mm², diferențial 30 mA.

| Circuit | Imprimante | Vârf |
|---|---|---|
| A | H2S + Kobra 3 + Halot One | 2300 W (10,0 A) |
| B | X2D + K1 + Mini | 2350 W (10,2 A) |
| C | Frank + K1 Max | 2500 W (10,9 A) |

Varianta cu 2 circuite merge doar cu regula: niciodată două imprimante grele pe același circuit în același timp (automatizat cu prize smart).

## Căldură și ventilație

- Căldura degajată: ~1,5 kW în medie, până la ~2 kW cu PC/ABS.
- Ca debaraua să fie cel mult cu ~10 °C peste cameră: extracție de ~450 m³/h, cu aer proaspăt care intră jos.
- Halot One: rășina vrea 20–30 °C și scoate vapori, deci are nevoie de ventilație.

## Siguranță

- Lucrarea la tablou o face un electrician autorizat ANRE.
- Nu lega prelungitoare unul în altul.
- Pune un detector de fum în debara.

## Surse

- https://wiki.bambulab.com/en/h2/manual/h2s-faq
- https://wiki.bambulab.com/en/general/power-consumption
- https://www.solidprint3d.co.uk/wp-content/uploads/2026/04/Bambu-Lab-X2D-3d-printer-specification.pdf
- https://store.creality.com/ca/products/k1-max-3d-printer-premium-combo
- https://www.creality.com/pages/compare-k1-flagship-series
- https://www.tomshardware.com/reviews/creality-halot-one-plus-resin-3d-printer

## Plan: tablou secundar în debara (varianta aleasă)

Un singur cablu de la tabloul casei (20 m) până la un tablou nou în debara.

### Alimentarea tabloului din debara

- În tabloul casei: automat C25 (1P+N sau 2P) pentru linia spre debara. Nu C32, ca să sară înaintea generalului C32.
- Cablu ales: CYY-F 3x4 mm² (cupru, fir rigid), sau echivalentul VVG-ng(A)-LS 3x4 (greu inflamabil). Nu PVS 3x4: e cablu flexibil pentru aparate și prelungitoare, nu pentru instalație fixă.
- Lungime: 20 m. Cădere de tensiune la 25 A: ~4,4 V (1,9%), sub limita de 3%.
- Pe 3x4 mm² rămâne automat C25; nu se mărește la C32. Cablul nu se trece prin izolație termică și nu se strânge în mănunchi cu alte cabluri.
- Montaj: aparent, prins direct pe perete cu cleme (fără tub). Așa cablul se răcește mai bine (~36 A capacitate), deci C25 e în regulă.
- Cleme pentru cablu rotund de ~11–12 mm, la cel mult ~30 cm pe orizontală și ~40 cm pe verticală, plus câte una la 5–10 cm de fiecare cot.
- Trasee doar drepte (orizontal/vertical), ca să nu fie găurit pe viitor. Raza la coturi: cel puțin ~5 cm.
- La trecerea prin pereți: o bucată de tub în gaură. Unde poate fi lovit (jos, lângă uși, în zone de trecere): o bucată de canal de protecție.
- Departe de țevi de gaz, cuptor, boiler și alte surse de căldură.
- Debaraua poate trage maximum 25 A (~5750 W). Cele 4 imprimante de acum, pornite odată: 4750 W, încap. Toate 8 (7150 W) nu: pornire pe rând.
- Dacă tabloul casei are deja un diferențial de 30 mA înaintea liniei, în debara nu se mai pune încă unul de 30 mA (sar amândouă). Se discută cu electricianul.

### Tabloul din debara

| Poziție | Aparat | Ce alimentează | Vârf |
|---|---|---|---|
| General | Separator 2P 40 A | tot tabloul | |
| C1 | RCBO 16 A, C, 30 mA, tip A | H2S + K1 | 2150 W (9,3 A) |
| C2 | RCBO 16 A, C, 30 mA, tip A | X2D + K1 Max | 2600 W (11,3 A) |
| C3 | RCBO 16 A, C, 30 mA, tip A | Frank + Mini | 1900 W (8,3 A) |
| C4 | RCBO 10 A, C, 30 mA, tip A | Kobra 3 + Halot One + ventilator + lumină | ~700 W (3 A) |

Tablou de 12 module, cu bare de nul și de împământare.

### Împământarea (lipsește în apartament)

Locuința e un apartament la bloc. Firul de împământare din prize e legat la nul (N), în prize.

- Pericol: dacă nulul se întrerupe sau se inversează cu faza, carcasele metalice ale imprimantelor ajung la 230 V.
- La bloc nu se bat electrozi pe cont propriu; împământarea ține de toată clădirea.

Pași:
1. Tabloul de palier: câte fire intră în apartament? 3 fire (fază, nul, verde-galben separat) = blocul are împământare (PE). 2 fire = nul și împământare comune (PEN, sistem vechi TN-C).
2. Administrația blocului / asociația de proprietari: are blocul priză de pământ și unde se face separarea PE–N (la intrarea în bloc)?
3. Variante, alese de electrician:
   - Blocul are PE: se trage PE de la tabloul de palier la tabloul apartamentului.
   - Blocul n-are PE: separarea PEN în PE + N o singură dată, unde permit normele (la intrarea în clădire), sau priză de pământ pentru bloc făcută prin asociație.
   - Până atunci: RCBO/diferențial 30 mA pe fiecare circuit.
- Interzis: împământare la țevi de apă, calorifere sau țeava de gaz.
- Puntea PE–N din prize nu se scoate de mână; schimbarea o decide electricianul.

Constatat la tabloul de palier: 3 faze + nul (4 fire), fără fir verde-galben separat. Blocul e pe sistemul vechi TN-C: nulul face și rol de împământare (PEN). Nu există PE separat de tras la apartament.

- Soluția corectă: separarea PE–N la intrarea în bloc sau priză de pământ pentru bloc, prin asociație.
- Până atunci: RCBO 30 mA pe fiecare circuit din debara.
- Cablul se trage oricum cu 3 fire (3x4), iar prizele din debara cu împământare. Firul verde-galben leagă toate carcasele între ele (bara PE din tabloul debara). Capătul dinspre tabloul casei îl leagă electricianul, acum sau când blocul are împământare.
- Fiind 3 faze pe palier, se poate cere distribuitorului racord trifazat pentru apartament (contract și contor noi). Ar rezolva limita generalului C32.

### Restul casei și generalul C32

Casa are: mașină de spălat (~2000 W), plită cu inducție (3500–7400 W), cuptor (~3000 W), boiler 50 l (~1500–2000 W), frigider (~150 W), 2 televizoare (~200 W).

- Doar plita, cuptorul, boilerul și mașina de spălat pot trece de 7360 W (C32) și fără imprimante.
- Imprimantele în timpul printării: ~770 W (cele 4 de acum), ~1460 W (toate 8). Încălzirile: până la 4750 W.
- Reguli: imprimantele grele se pornesc pe rând și nu în timp ce se gătește; boilerul pe programator noaptea.
- Dacă generalul sare des: cerere de mărire a puterii aprobate la distribuitor.

### Listă de materiale

| Material | Cantitate |
|---|---|
| Cablu CYY-F 3x4 mm², tablou casă → debara | 22 m |
| Automat C25 (1P+N sau 2P) în tabloul casei | 1 |
| Tablou 12 module cu bare N și PE | 1 |
| Separator 2P 40 A | 1 |
| RCBO 16 A, curba C, 30 mA, tip A | 3 |
| RCBO 10 A, curba C, 30 mA, tip A | 1 |
| Cablu CYY-F 3x2,5 mm², tablou debara → prize | ~10–15 m |
| Priză dublă Schuko 16 A cu împământare | 4 |
| Doze pentru prize | 4 |
| Cleme pentru cablu rotund ~11–12 mm (cu cui sau diblu) | ~80 buc. |
| Tub scurt pentru trecerile prin pereți / canal de protecție în zone expuse | după nevoie |
| Ventilator de extracție ~450 m³/h + tubulatură | 1 |
| Etichete C1–C4 | |

Conectarea în tabloul casei și verificarea finală (împământare, test diferențiale) le face un electrician autorizat ANRE.

## Plan anterior (2 cabluri direct din tabloul casei, înlocuit de cel de mai sus)

Două circuite dedicate de la tablou, fiecare pe cablul lui:

| Circuit | Imprimante | Vârf dacă pornesc odată |
|---|---|---|
| 1 | H2S + K1 | 2150 W (9,3 A) |
| 2 | X2D + K1 Max | 2600 W (11,3 A) |

- Cablu: CYY-F 3x2,5 mm² pe fiecare circuit (până la ~25 m; peste, 3x4 mm²).
- Protecție: câte un RCBO (diferențial + automat) 16 A, curba C, 30 mA, tip A, pe fiecare circuit.
- Prize: câte o priză Schuko 16 A cu împământare pentru fiecare imprimantă, fără prelungitoare.
- Fiecare circuit cu nulul lui; nu se împart nulurile între circuite.
- Pe viitor: Kobra 3 și Halot One încap pe circuitul 1 (~2650 W, 11,5 A); Frank și Mini ar avea nevoie de un circuit 3 (1900 W, 8,3 A).
- Distanța tablou–debara: 20 m. Căderea de tensiune pe 3x2,5 mm² la 16 A: ~4,5 V (1,9%), sub limita de 3%. 2,5 mm² e suficient.
- Automat general: C32 (~7360 W). Cele 4 imprimante pornite odată: 4750 W (20,7 A), rămân ~2600 W (11,3 A) pentru restul casei.
- Toate 8 imprimantele pornite odată: 7150 W (31 A), adică la limita generalului. Când vor fi toate, se pornesc pe rând.
- Conectarea în tablou o face un electrician autorizat ANRE.

### Listă de materiale (2 circuite, 20 m)

| Material | Cantitate |
|---|---|
| Cablu CYY-F 3x2,5 mm² | 2 x 22 m = 44 m (o rolă de 50 m) |
| RCBO 1P+N, 16 A, curba C, 30 mA, tip A | 2 |
| Priză dublă Schuko 16 A cu împământare | 2 |
| Doze pentru prize (aparente sau îngropate) | 2 |
| Canal de cablu ~25x16 mm sau tub 20 mm | ~20 m |
| Cleme, dibluri, etichete C1/C2 | după nevoie |

Cu al treilea circuit (Frank + Mini): încă 22 m de cablu (total ~66 m), încă un RCBO și încă o priză dublă.
