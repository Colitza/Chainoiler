# Vitezometru digital pentru Dnepr MT-10

![Previzualizare](docs/preview.png)

ESP32-S3 cu ecran rotund, senzor Hall și magneți pe roată. Afișează viteza (ac și
cifre), kilometrajul total/parțial și cinci martori: **U** ulei, **B** baterie/încărcare,
**N** neutru, **T** semnalizare, **F** fază lungă.

**Stare:** calculele și desenul sunt testate pe PC, iar firmware-ul se compilează. Nu a rulat încă pe o
placă reală. Pinii, timpii și inițializarea ecranului sunt cele din [documentația](https://www.waveshare.com/wiki/ESP32-S3-LCD-2.8C)
și exemplul oficial Waveshare.

## Înainte să cumperi

Codul este scris pentru **Waveshare ESP32-S3-LCD-2.8C** (rotund, 2,8", 480x480, IPS), varianta
**fără touch**. Dimensiuni din [desenul producătorului](https://files.waveshare.com/wiki/ESP32-S3-LCD-2.8C/ESP32-S3-LCD-2_8C.zip):

| | mm |
|---|---|
| Imagine | Ø 70,13 |
| Modul, fără touch | 73,00 x 77,59, grosime 8,25 |
| Cel mai mic cerc care cuprinde modulul | ≈ Ø 83 (imaginea descentrată cu ≈ 5 mm) |
| Cerc cu imaginea centrată | ≈ Ø 92 |

Ultimele două sunt calculate din desen. Pagina producătorului dă 95,86 mm pentru ambele variante,
dar desenul variantei fără touch arată cotele de mai sus.

La un locaș de aproximativ 80 mm, modulul **nu intră complet**: colțurile clapetei cu cablul ies puțin.
Soluția este o carcasă cu gât de sub 80 mm, care intră în locaș cu electronica, și un cap de
aproximativ 96 mm deasupra, cu ecranul centrat. Măsoară locașul cu șublerul înainte de proiectare.
Verifică și luminozitatea: un ecran slab nu se citește în soare.

## Piese

| Piesă | Rol |
|---|---|
| Waveshare ESP32-S3-LCD-2.8C | placă + ecran |
| Senzor Hall unipolar open-collector, pentru auto (alimentat la 5 V) | viteză |
| 4 magneți neodim mici, identici | pe roată |
| PCF8574**A**, modul, alimentat la 3,3 V, adresa 0x38 | citește martorii |
| 5 optocuploare PC817 + 5 rezistențe 2,2 kΩ / 0,25 W + 5 diode 1N4148 | izolează cei 12 V |
| Convertor coborâtor auto 12 V → 5 V, minimum 2 A | alimentare |
| Siguranță 1 A, diodă TVS SMBJ18A, diodă de protecție la inversare | protecție |
| Rezistență 4,7 kΩ, condensator 10 nF, buton rezistent la apă | Hall, buton |

## Conexiuni

```
+12V dupa contact -- siguranta 1A -- dioda --+-- convertor 5V -- 5V placa
                                             TVS
masa -----------------------------------------+-- GND placa

Hall:    +5V, GND, iesire -> GPIO44 (RXD); 4,7k intre iesire si 3,3V; 10nF la masa
Toate semnalele sunt pe conectorul de 12 pini al placii.
PCF8574A: SDA -> GPIO15, SCL -> GPIO7, 3,3V, GND
         P0 ulei  P1 incarcare  P2 neutru  P3 semnalizare  P4 faza lunga  P5 buton la masa
Martor:  bec 12V -- 2,2k -- LED PC817 (1N4148 antiparalel); colector -> Px, emitor -> GND
```

- Optocuplorul se leagă **în paralel cu becul martor existent**, cu polaritatea măsurată
  cu multimetrul. Astfel se aprinde exact când se aprindea becul.
- Păstrează becul (sau o rezistență echivalentă) la încărcare: la unele generatoare,
  curentul prin martor contribuie la excitație.
- Dacă un martor iese inversat: `inv` cu suma U=1, B=2, N=4, T=8, F=16.
- **Nu lega niciodată 12 V direct la ESP32.** Verifică întâi că ai instalație de 12 V.
- Dacă expanderul nu răspunde, U și B se aprind intenționat.

## Magneții

Montează-i cât mai aproape de butuc, la distanțe egale, cu aceeași polaritate spre senzor
și 2-4 mm joc. Lipește-i cu epoxid **și** asigură-i mecanic. Ține senzorul și cablul departe
de frână și spițe, apoi învârte roata cu mâna și verifică jocul.

## Instalare și calibrare

```
pip install platformio
pio run -t upload
pio device monitor
```

| Comandă | Efect |
|---|---|
| `circ 2110` | circumferința roții, mm |
| `magneti 4` | numărul de magneți |
| `total 48213` | preia kilometrajul vechi |
| `inv 0` | martori inversați |
| `demo` | plimbă acul, doar pe loc |
| `info` | setări și numărul de impulsuri |

Circumferința implicită (2110 mm) este **o estimare pentru 3.75-19**. Pune un semn cu cretă
pe cauciuc, rulează o tură cu tine pe motocicletă și măsoară distanța. Verifică apoi cu GPS-ul
la 50 km/h: `circ nou = circ vechi × viteză GPS / viteză afișată`.

Buton: apăsare scurtă = total/parțial; 2 secunde pe parțial = resetare.
Kilometrajul se salvează la 500 m și la oprire; la o pană de curent pierzi cel mult 500 m.

## Prima pornire, pe masă

1. Folosește mufa **USB** a plăcii, nu mufa **UART**: aceasta din urmă ocupă GPIO44, unde e senzorul Hall.
2. Alimentează doar din USB și dă `demo`. Nu lega simultan USB și convertorul de 5 V.
3. Trece un magnet prin fața senzorului: `impulsuri` crește cu câte 1.
4. Abia apoi montează pe motocicletă. Păstrează vitezometrul original până validezi totul.

Înlocuirea bordului poate conta la ITP și la evidența kilometrajului: întreabă stația înainte.

## Teste

`./test/run.sh`
