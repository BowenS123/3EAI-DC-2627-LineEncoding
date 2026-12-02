# Meting Differential Manchester: bitrate-sweep en randgevallen

Project: `src/Differential_Manchester/Diff_Manchester`
Master: `src/SPI_Master/Linecoding_master`

## 1. Doel

- Nagaan tot welke bitrate de Differential Manchester-encoder (Smart I/O) correct werkt.
- Controleren of de codering klopt bij randgevallen: afwisselende bits, lange reeksen nullen en lange reeksen enen.

## 2. Opstelling

| Onderdeel | Instelling |
|---|---|
| Master-bord | SPI master op SCB2, mode 0, MSB eerst |
| Encoder-bord | Differential Manchester (Smart I/O poort 9) |
| Verbinding | P9_0 → P9_0 (MOSI), P9_2 → P9_2 (SCLK), P9_4 → P9_4 (CS), GND → GND |
| CS | **nodig**: tussen bytes houdt CS de lijn stil |
| Scope | Tektronix TBS2000-reeks (100 MHz, 1 GS/s), 15 horizontale hokjes |
| Probes | 10X, korte massaveer |
| CH1 (geel) | MOSI, P9_0 |
| CH2 (cyaan) | CS, P9_4 |
| CH3 (paars) | SCLK, P9_2 |
| CH4 (groen) | Uitgang encoder, P9_1 |
| Trigger | CH2 (CS), flank |
| Measure | CH3 → Frequency |

[screenshot] <!-- foto van de opstelling: images/metingen/dman_opstelling.jpg -->

## 3. Bitrates

Bij SPI is **1 klokperiode = 1 bit**, dus bitrate = `SPI_FREQ_HZ` en bittijd = 1 / `SPI_FREQ_HZ`.

| `SPI_FREQ_HZ` | Bitrate | Bittijd | 1 byte | Halve bit | Tijdbasis scope |
|---|---|---|---|---|---|
| `1000000UL` | 1 Mbit/s | 1 µs | 8 µs | 500 ns | 2 µs/div |
| `2000000UL` | 2 Mbit/s | 500 ns | 4 µs | 250 ns | 1 µs/div |
| `4000000UL` | 4 Mbit/s | 250 ns | 2 µs | 125 ns | 500 ns/div |
| `8000000UL` | 8 Mbit/s | 125 ns | 1 µs | 62,5 ns | 200 ns/div |
| `10000000UL` | 10 Mbit/s | 100 ns | 0,8 µs | 50 ns | 200 ns/div |

## 4. Metingen per bitrate

### 1 MHz (bittijd 1 µs)

Terminal: `SPI Initialisatie GELUKT!` ja

**0x55 (`U`, `0101 0101`)**

<img src="images/metingen/dman_1MHz_0x55.png" alt="Differential Manchester 1 MHz 0x55" width="500">

| Patroon | Bittijd gemeten | Overgangen verwacht | Overgangen gemeten | Correct? | Opmerking |
|---|---|---|---|---|---|
| 0x55 | 0,99 µs (f = 1,008 MHz) | 12 | 12 | ja | eerste halve bit ± 1,5 bit lang (MOSI staat klaar vóór de eerste SCLK-flank) |

### 2 MHz (bittijd 500 ns)

Terminal: `SPI Initialisatie GELUKT!` ja

**0x55 (`U`, `0101 0101`)**

<img src="images/metingen/dman_2MHz_0x55.png" alt="Differential Manchester 2 MHz 0x55" width="500">

| Patroon | Bittijd gemeten | Overgangen verwacht | Overgangen gemeten | Correct? | Opmerking |
|---|---|---|---|---|---|
| 0x55 | 496 ns (f = 2,018 MHz) | 12 | 12 | ja | kleine piekjes rond enkele bitgrenzen, decodering correct |

### 4 MHz (bittijd 250 ns)

Terminal: `SPI Initialisatie GELUKT!` ja

**0x55 (`U`, `0101 0101`)**

<img src="images/metingen/dman_4MHz_0x55.png" alt="Differential Manchester 4 MHz 0x55" width="500">

| Patroon | Bittijd gemeten | Overgangen verwacht | Overgangen gemeten | Correct? | Opmerking |
|---|---|---|---|---|---|
| 0x55 | 249 ns (f = 4,016 MHz) | 12 | 12 | ja | meer ringing op de flanken, decodering correct |

### 8 MHz (bittijd 125 ns)

Terminal: `SPI Initialisatie GELUKT!` ja

**0x55 (`U`, `0101 0101`)**

<img src="images/metingen/dman_8MHz_0x55.png" alt="Differential Manchester 8 MHz 0x55" width="500">

| Patroon | Bittijd gemeten | Overgangen verwacht | Overgangen gemeten | Correct? | Opmerking |
|---|---|---|---|---|---|
| 0x55 | 119 ns (f = 8,393 MHz) | 12 | 12 | ja | haalt geen exacte 8 MHz, flanken afgerond, ringing |

### 10 MHz (bittijd 100 ns)

Terminal: `SPI Initialisatie GELUKT!` ja

**0x55 (`U`, `0101 0101`)**

<img src="images/metingen/dman_10MHz_0x55.png" alt="Differential Manchester 10 MHz 0x55" width="500">

| Patroon | Bittijd gemeten | Overgangen verwacht | Overgangen gemeten | Correct? | Opmerking |
|---|---|---|---|---|---|
| 0x55 | 98 ns (f = 10,16 MHz) | 12 | 12 (onder voorbehoud) | ja | pulsen van een halve bit (50 ns) bijna driehoekig, op 400 ns/div niet elke overgang scherp te onderscheiden |

## 5. Samenvatting

| Bitrate | Correct? | Opmerking |
|---|---|---|
| 1 MHz | ja | 12 overgangen, `U` correct gedecodeerd |
| 2 MHz | ja | 12 overgangen, `U` correct gedecodeerd |
| 4 MHz | ja | 12 overgangen, `U` correct gedecodeerd |
| 8 MHz | ja | 12 overgangen, flanken afgerond |
| 10 MHz | ja (marginaal) | vorm herkenbaar, flanken sterk afgerond |
