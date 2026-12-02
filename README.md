# Line encoding met PSoC6 Smart I/O

## Beschrijving

Dit project zet SPI-data om naar een lijncode, volledig in hardware. Een PSoC6-bord is de SPI-master en stuurt bytes. Een tweede PSoC6-bord ontvangt MOSI, SCLK en CS. De **Smart I/O** op poort 9 codeert die data meteen naar een lijncode op pin **P9_1**. Er zit geen CPU tussen, daardoor haalt de encoder bitrates tot 8–10 Mbit/s.

We hebben 2 lijncodes gemaakt:

### 1. Differential Manchester (opgelegde lijncode)

Polaire biphase Differential Manchester, volgens IEEE 802.5.

- In het **midden** van elke bit klapt de lijn **altijd** om. Dat is de klok.
- Aan het **begin** van de bit beslist de data:
  - **0** = de lijn klapt om
  - **1** = de lijn klapt niet om
- De waarde zit dus in de **verandering** ten opzichte van de vorige bit, niet in het niveau. Daardoor maakt het niet uit als de draden omgewisseld worden.

<img src="./docs/images/differential-manchester.svg" alt="Differential Manchester van 0x55" width="600">

### 2. Manchester G.E. Thomas (eigen keuze)

- Elke bit heeft in het midden een overgang.
  - **1** = van hoog naar laag
  - **0** = van laag naar hoog
- De waarde zit in de **richting** van de overgang.
- Hij is eenvoudiger dan Differential Manchester, omdat er geen geheugen van de vorige bit nodig is.

<img src="https://upload.wikimedia.org/wikipedia/commons/9/90/Manchester_encoding_both_conventions.svg" alt="Manchester encoding, beide conventies" width="500">

*Wij gebruiken de G.E. Thomas-conventie.*

### Polariteit

De opdracht vraagt een *polaire* code, dus met positieve en negatieve spanning. Het PSoC6-bord kan **niet onder 0 V** gaan: de pinnen schakelen alleen tussen 0 V en 3,3 V. Een DAC helpt ook niet, want die gaat ook niet onder 0 V.

Om toch een polair signaal te krijgen, kan je AC-koppeling gebruiken: een condensator van 100 nF in serie en een weerstand van 10 kΩ naar GND. Dan wordt het signaal ongeveer ±1,65 V.

### Sequence of operation

1. Verbind de 2 PSoC6-borden (zie de pinnen hieronder) en een gemeenschappelijke GND.
2. Flash de master met `SPI_Master/Linecoding_master` en de encoder met het gewenste encoderproject.
3. De master stuurt continu een byte (bv. `U` = `0x55`).
4. Op P9_1 van de encoder verschijnt het gecodeerde signaal. Meet het met een scoop.

## Materialen en methodes

- **Hardware:** 2× CY8CPROTO-062-4343W (PSoC6), scoop
- **Firmware:** ModusToolbox, C, PDL en HAL
- **Methode:** de codering gebeurt in de Smart I/O met lookup tables (LUTs), zonder CPU

### Pinnen

| Signaal | Master | Encoder |
|---|---|---|
| MOSI | P9_0 | P9_0 |
| SCLK | P9_2 | P9_2 |
| CS (actief laag) | P9_4 | P9_4 |
| Lijncode-uitgang | – | **P9_1** |

SPI staat in mode 0 (SCLK is laag in rust, eerst MSB). De bitrate stel je in met `SPI_FREQ_HZ` in de master.

### Projecten in `src/`

| Map | Inhoud |
|---|---|
| `SPI_Master` | SPI-master die bytes stuurt |
| `Differential_Manchester` | Differential Manchester met Smart I/O (PDL) |
| `Manchester` | Manchester G.E. Thomas met Smart I/O (PDL) |
| `DMan` | Differential Manchester in software (HAL), traag |
| `ManchesterHall` | Manchester in software (HAL), traag |

### Smart I/O Differential Manchester (kort)

| LUT | Taak |
|---|---|
| LUT0 | Vertraagde clk: hiermee zie je wanneer de clk omhoog gaat (midden van de bit) |
| LUT3 | Puls bij elke 1-bit |
| LUT5 | Geheugen: onthoudt of de lijn hoog of laag stond |
| LUT4 | Geeft CS door (LUT0–3 kunnen pin 4 niet lezen) |
| LUT2 | MOSI OF CS: de lijn blijft stil als er niets verstuurd wordt |
| LUT1 | Maakt het echte signaal op P9_1 |

### Smart I/O Manchester (kort)

| LUT | Taak |
|---|---|
| LUT1 | Uitgang = clk XOR MOSI, op P9_1. In de eerste helft van de bit (clk laag) komt de bit zelf op de lijn, in de tweede helft (clk hoog) het omgekeerde. Bij een 1 gaat de lijn dus van hoog naar laag, bij een 0 van laag naar hoog. |
| LUT4 | CS OF LUT1. Deze uitgang staat op P9_4, maar die pin is een ingang (CS), dus deze LUT heeft geen effect. |

Manchester heeft maar 1 echte LUT nodig, omdat er geen geheugen van de vorige bit nodig is.

## Documentatie

Gedetailleerde documentatie staat in de [docs](./docs/) map:

- [Metingen Manchester](./docs/metingen-manchester.md)
- [Metingen Differential Manchester](./docs/metingen-differential-manchester.md)
- [Smart I/O Differential Manchester](./docs/smartio-differential-manchester.md)
- [Smart I/O Manchester](./docs/smartio-manchester.md)

## Resultaten

| Lijncode | Werkt correct tot |
|---|---|
| Manchester G.E. Thomas | 10 Mbit/s |
| Differential Manchester | 8 Mbit/s (10 Mbit/s marginaal) |

- Getest bij 1, 2, 4, 8 en 10 MHz met `U` (`0x55`).
- De HAL-versies in software werken ook, maar alleen rond 1 kbit/s. De CPU is te traag voor hogere snelheden. Daarom gebruiken we de Smart I/O.
- De eerste halve bit is ongeveer 1,5 bit lang, omdat de master MOSI al zet vóór de eerste klokflank.

## Aan de slag

1. Installeer ModusToolbox.
2. Open `src/SPI_Master/Linecoding_master` en flash het op het master-bord.
3. Open `src/Differential_Manchester/Diff_Manchester` of `src/Manchester/Manchester_App` en flash het op het encoder-bord.
4. Verbind de pinnen volgens de tabel hierboven, met GND tussen de 2 borden.
5. Meet P9_1 op de scoop. Kies een andere bitrate met `SPI_FREQ_HZ` in de master.

## Discussie

**Wat werkt al?**

- [x] SPI-master stuurt bytes
- [x] Manchester G.E. Thomas in Smart I/O
- [x] Differential Manchester in Smart I/O
- [x] Software-versies (HAL) van beide codes
- [x] Metingen bij 1–10 MHz

**Bekende beperkingen**

- De uitgang is niet echt polair (0 V tot 3,3 V), omdat het PSoC6-bord niet onder 0 V kan.
- Differential Manchester is marginaal bij 10 Mbit/s.
- De eerste halve bit van elke byte is langer, door de timing van de master.

## Personen

- [@Anish-Pun](https://github.com/Anish-Pun)
- [@BowenS123](https://github.com/BowenS123)
