# Bord digital pentru Dnepr MT-10

![Previzualizare](docs/preview.png)

Placă **Waveshare ESP32-P4-WIFI6-Touch-LCD-3.4C** (rotundă, 800x800). Afișează viteza, turația,
ora, kilometrajul total și TRIP, tensiunea, temperatura uleiului și martorii: încărcare, ulei,
poziții, fază lungă, neutru, semnalizare stânga/dreapta.

**Stare:** calculele și desenul sunt testate pe PC, iar firmware-ul se compilează. Nu a rulat încă pe
o placă reală. Pinii vin din schema Waveshare, iar inițializarea ecranului din
[exemplul oficial](https://github.com/waveshareteam/ESP32-P4-WIFI6-Touch-LCD-XC).

## Navigația de pe telefon (Android 10+)

Aplicația din `android/` are două moduri. Dacă merg amândouă, bordul arată harta.

### 1. Indicații prin Bluetooth, cu telefonul în buzunar

![Indicații](docs/preview-turns.png)

Aplicația citește notificarea de navigație și trimite săgeata, distanța, strada și ora sosirii.

| Aplicație | Indicații |
|---|---|
| Google Maps, OsmAnd | ținta principală; textul depinde de versiune, verifică în aplicație |
| Waze | doar dacă pune distanța în notificare, neverificat |
| Wikiloc | improbabil: folosește modul 2 |

1. Apasă „Permite citirea indicațiilor” și activează Dnepr Bord. Android dă acces la toate
   notificările; aplicația le folosește doar pe cele de navigație și nu trimite nimic pe internet.
   Dacă opțiunea e blocată: Setări > Aplicații > Dnepr Bord > meniul ⋮ > Permite setările restricționate.
2. Pornește o navigație: în aplicație vezi exact ce ar apărea pe bord, **chiar și fără placă**.
3. Cu motocicleta oprită, apasă „Asociază bordul” și scrie PIN-ul afișat pe bord. O singură dată.

Dacă indicațiile dispar după un timp, scoate aplicația de la optimizarea bateriei.

### 2. Harta întreagă prin WiFi, cu ecranul aprins

![Hartă](docs/preview-nav.png)

Aplicația trimite ecranul telefonului pe bord prin WiFi. Merge cu orice aplicație de
hărți: Google Maps, Waze, OsmAnd, Wikiloc. Harta din imagine e fictivă.

1. Conectează bordul la calculator și dă comanda `wifi`: afișează rețeaua și parola, unice plăcii.
2. Instalează aplicația pe telefon, scrie parola și apasă „Trimite ecranul pe bord”.
3. Acceptă conectarea la `Dnepr-MT10` și capturarea **întregului ecran**.
4. Deschide harta, cu telefonul vertical. Din glisor alegi ce parte a ecranului se vede.

- Bordul arată singur harta când o primește și revine la normal după 3 secunde fără semnal.
- Dacă se aprinde martorul de ulei cu motorul pornit, revine imediat bordul complet.
- Doar aplicația folosește WiFi-ul bordului; hărțile rămân pe datele mobile.
- Telefonul trebuie să stea cu ecranul aprins, deci pune-l la încărcat. Pe bord apar și notificările lui.
- Alege traseul înainte de plecare. Bordul nu controlează telefonul.

Compilare: `cd android && gradle assembleDebug` (JDK 17+, Android SDK 35, Gradle 8.13+). Aplicația nu a
fost încă probată pe un telefon. Bluetooth-ul, WiFi-ul și fluiditatea hărții se pot verifica doar cu
placa reală; ambele trec prin cipul ESP32-C6, al cărui firmware din fabrică poate cere actualizare.

## Dimensiuni și limite

- Exterior 115 mm, imagine Ø 87,6 mm. Locașul MT-10 are aproximativ 80 mm, deci bordul stă
  **deasupra** locașului, într-o carcasă de aproximativ 120 mm.
- Luminozitate 300 cd/m²: puțin pentru soare direct. Prevede un cozoroc.
- Temperatură de lucru 0-60 °C. Nu-l lăsa în soare puternic sau la ger.
- Placa nu e etanșă: carcasa are nevoie de garnitură și geam.

## Piese

| Piesă | Rol |
|---|---|
| Placa 3.4C + soclu/pini 2x20 | ecran și procesor |
| Senzor Hall unipolar open-collector, auto, la 5 V | viteză |
| 4 magneți neodim mici, identici | pe roată |
| 7 PC817 + 7 rezistențe 2,2 kΩ / 0,25 W + 7 diode 1N4148 | martori |
| Pentru turație: PC817, 2 rezistențe 22 kΩ / 2 W în serie, 1N4148 | semnal de la bobină |
| Rezistențe 68 kΩ și 10 kΩ, condensator 100 nF, diodă Schottky BAT85 | tensiunea |
| Senzor NTC 10 kΩ B3950, rezistență 10 kΩ (opțional) | temperatura uleiului |
| Convertor coborâtor auto 12 V → 5 V, minimum 3 A | alimentare |
| Siguranță 2 A, TVS SMBJ18A, diodă la inversarea polarității | protecție |
| Rezistență 4,7 kΩ, condensator 10 nF, buton rezistent la apă | Hall, buton |

## Conexiuni

Numerele sunt cele tipărite pe spatele plăcii, lângă conectorul de 40 de pini.

| Pin | Semnal | Circuit |
|---|---|---|
| 5V, GND | alimentare | de la convertor |
| 28 | Hall | ieșirea senzorului; 4,7 kΩ la 3V3, 10 nF la masă |
| 29 | turație | colectorul optocuplorului de la bobină |
| 30 | ulei | optocuplor |
| 31 | încărcare | optocuplor |
| 32 | neutru | optocuplor |
| 49 | semnalizare stânga | optocuplor |
| 50 | semnalizare dreapta | optocuplor |
| 51 | fază lungă | optocuplor |
| 52 | poziții | optocuplor |
| 20 | tensiune | +12 V → 68 kΩ → pin; 10 kΩ și 100 nF de la pin la masă; BAT85 de la pin (anod) la 3V3 (catod) |
| 21 | temperatură | NTC la masă, 10 kΩ la 3V3 |
| 22 | buton | la masă |

```
+12V dupa contact -- siguranta 2A -- dioda --+-- convertor 5V -- 5V placa
                                             TVS
masa ----------------------------------------+-- GND placa

Martor: bec 12V -- 2,2k -- LED PC817 (1N4148 antiparalel); colector -> pin, emitor -> GND
Turatie: firul bobina-ruptor -- 22k -- 22k -- LED PC817 (1N4148 antiparalel) -- masa
```

- **Nu lega niciodată 12 V sau bobina direct la placă.** Primarul bobinei dă vârfuri de sute de volți:
  izolează bine rezistențele și ține firul departe de restul cablajului. Circuitul de turație e un punct
  de plecare, neverificat pe o MT-10. Dacă ai aprindere electronică, folosește ieșirea ei de turometru.
- Optocuplorul se leagă **în paralel cu becul martor existent**, cu polaritatea măsurată.
- Păstrează becul de încărcare (sau o rezistență echivalentă): la unele generatoare, curentul lui
  contribuie la excitație.
- Verifică întâi că instalația e de 12 V.

## Magneții

Montează-i aproape de butuc, la distanțe egale, cu aceeași polaritate spre senzor și 2-4 mm joc.
Lipește-i cu epoxid **și** asigură-i mecanic. Ține senzorul și cablul departe de frână și spițe,
apoi învârte roata cu mâna și verifică jocul.

## Instalare

```
pip install platformio
pio run -t upload
pio device monitor
```

Folosește mufa marcată **USB**, nu **USB TO UART**. Nu lega simultan USB și convertorul de 5 V.
Firmware-ul e pentru cip **revizia 3.x** (plăcile noi); la încărcare, esptool afișează revizia.
Pentru revizia 1.x, schimbă în `platformio.ini` `board` în `esp32-p4` (necompilat aici).

| Comandă | Efect |
|---|---|
| `wifi` | arată rețeaua și parola pentru telefon |
| `demo` | plimbă viteza și turația, doar cu motorul oprit |
| `info` | setări și impulsuri |
| `circ 2110` | circumferința roții, mm |
| `magneti 4` | numărul de magneți |
| `scantei 1` | scântei pe rotație de arbore cotit |
| `total 48213` | preia kilometrajul vechi |
| `volt 12.6` | calibrează după multimetru |
| `ora 12:20` | potrivește ceasul |
| `inv 0` | martori inversați: suma ulei 1, neutru 2, încărcare 4, fază 8, stânga 16, dreapta 32, poziții 64 |

Buton: apăsare scurtă = luminozitate 100/50/15 %; 2 secunde = reset TRIP.

La contact se aprind toți martorii 2 secunde: dacă unul nu se aprinde, nu te baza pe el.
Proba verifică ecranul, nu și cablajul martorilor.

## Calibrare

- **Viteza:** 2110 mm e o **estimare pentru 3.75-19**. Pune un semn cu cretă pe cauciuc, rulează o
  tură cu tine pe motocicletă și măsoară. Apoi verifică prin GPS:
  `circ nou = circ vechi x viteza GPS / viteza afișată`.
- **Turația:** pornesc de la 1 scânteie pe rotație (bobină comună la doi cilindri). Dacă arată dublu
  sau jumătate, schimbă `scantei`. Zona roșie începe la 6000 rot/min, tot o estimare: corecteaz-o din
  manual în `lib/core/dial.h`.
- **Ceasul** se poate pierde când tai alimentarea; placa are mufă pentru baterie RTC, dar păstrarea
  orei cu ea nu e verificată.
- **Kilometrajul** se salvează la 500 m și la oprire; la o pană de curent pierzi cel mult 500 m.

Păstrează vitezometrul original până validezi totul și întreabă stația ITP despre înlocuirea bordului.

## Teste

`./test/run.sh`

## Probă pe telefon

Google Maps: indicațiile sunt citite corect (confirmat pe telefon). OsmAnd și Waze: nu încă. Butonul „Trimite raport de
probă” arată exact ce conțin notificările aplicațiilor de navigație, inclusiv numele străzilor.
