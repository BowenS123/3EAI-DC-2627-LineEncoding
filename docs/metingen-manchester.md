# Meting Manchester: bitrate-sweep en randgevallen

Project: `src/Manchester/Manchester_App`
Master: `src/SPI_Master/Linecoding_master`

## 1. Doel

- Nagaan tot welke bitrate de Manchester-encoder (Smart I/O) correct werkt.
- Controleren of de codering klopt bij randgevallen: afwisselende bits, lange reeksen nullen en lange reeksen enen.

## 2. Opstelling

| Onderdeel | Instelling |
|---|---|
| Master-bord | SPI master op SCB2, mode 0, MSB eerst |
| Encoder-bord | Manchester (Smart I/O poort 9) |
| Verbinding | P9_0 → P9_0 (MOSI), P9_2 → P9_2 (SCLK), P9_4 → P9_4 (CS), GND → GND |
| CS | niet nodig voor Manchester, wel aansluiten zodat de trigger werkt |
| Scope | Tektronix TBS2000-reeks (100 MHz, 1 GS/s), 15 horizontale hokjes |
| Probes | 10X, korte massaveer |
| CH1 (geel) | MOSI, P9_0 |
| CH2 (cyaan) | CS, P9_4 |
| CH3 (paars) | SCLK, P9_2 |
| CH4 (groen) | Uitgang encoder, P9_1 |
| Trigger | CH2 (CS), flank |
| Measure | CH3 → Frequency |

<img src="images/metingen/man_opstelling.png" alt="Opstelling" width="500">

## 3. Bitrates

Bij SPI is **1 klokperiode = 1 bit**, dus bitrate = `SPI_FREQ_HZ` en bittijd = 1 / `SPI_FREQ_HZ`.

| `SPI_FREQ_HZ` | Bitrate | Bittijd | 1 byte | Halve bit | Tijdbasis scope |
|---|---|---|---|---|---|
| `1000000UL` | 1 Mbit/s | 1 µs | 8 µs | 500 ns | 2 µs/div |
| `2000000UL` | 2 Mbit/s | 500 ns | 4 µs | 250 ns | 1 µs/div |
| `4000000UL` | 4 Mbit/s | 250 ns | 2 µs | 125 ns | 500 ns/div |
| `8000000UL` | 8 Mbit/s | 125 ns | 1 µs | 62,5 ns | 200 ns/div |
| `10000000UL` | 10 Mbit/s | 100 ns | 0,8 µs | 50 ns | 200 ns/div |

## 4. Testpatroon en verwachting

**Regel:** Altijd 1 overgang in het midden van elke bit (1 = hoog→laag, 0 = laag→hoog), plus 1 overgang op de grens tussen twee **gelijke** bits.

Het aantal overgangen geldt **binnen de 8 bits** van de byte (zonder de flank vóór de eerste bit en na de laatste bit).

| Toets | Hex | Bits | Test | Verwachte overgangen |
|---|---|---|---|---|
| `U` | 0x55 | `0101 0101` | afwisselend 0/1 | 8 |

Verwachte hoogste signaalfrequentie op de lijn:

| Patroon | Hoogste frequentie | Waarom |
|---|---|---|
| Afwisselend (0x55) | bitrate / 2 | alleen middenovergangen, 1 bit uit elkaar |

## 5. Metingen per bitrate

### 1 MHz (bittijd 1 µs)

Terminal: `SPI Initialisatie GELUKT!` ja

**0x55 (`U`, `0101 0101`)**

<img src="images/metingen/man_1MHz_0x55.png" alt="Manchester 1 MHz 0x55" width="500">

| Patroon | Bittijd gemeten | Overgangen verwacht | Overgangen gemeten | Correct? | Opmerking |
|---|---|---|---|---|---|
| 0x55 | ± 1 µs (afgelezen) | 8 | 8 | ja | glitch-piekjes op de bitgrenzen (SCLK en MOSI wisselen tegelijk), eerste halve bit langer |

### 2 MHz (bittijd 500 ns)

Terminal: `SPI Initialisatie GELUKT!` ja

**0x55 (`U`, `0101 0101`)**

<img src="images/metingen/man_2MHz_0x55.png" alt="Manchester 2 MHz 0x55" width="500">

| Patroon | Bittijd gemeten | Overgangen verwacht | Overgangen gemeten | Correct? | Opmerking |
|---|---|---|---|---|---|
| 0x55 | ± 0,5–0,6 µs (afgelezen, meet na) | 8 | 8 | ja | glitch-piekjes op de bitgrenzen, eerste halve bit langer |

### 4 MHz (bittijd 250 ns)

Terminal: `SPI Initialisatie GELUKT!` ja

**0x55 (`U`, `0101 0101`)**

<img src="images/metingen/man_4MHz_0x55.png" alt="Manchester 4 MHz 0x55" width="500">

| Patroon | Bittijd gemeten | Overgangen verwacht | Overgangen gemeten | Correct? | Opmerking |
|---|---|---|---|---|---|
| 0x55 | ± 250 ns (afgelezen) | 8 | 8 | ja | meer glitches/ringing op de bitgrenzen, decodering blijft correct |

### 8 MHz (bittijd 125 ns)

Terminal: `SPI Initialisatie GELUKT!` ja

**0x55 (`U`, `0101 0101`)**

<img src="images/metingen/man_8MHz_0x55.png" alt="Manchester 8 MHz 0x55" width="500">

| Patroon | Bittijd gemeten | Overgangen verwacht | Overgangen gemeten | Correct? | Opmerking |
|---|---|---|---|---|---|
| 0x55 | ± 125 ns (afgelezen) | 8 | 8 | ja | flanken afgerond, ringing, overspraak zichtbaar op CS (CH2) |

### 10 MHz (bittijd 100 ns)

Terminal: `SPI Initialisatie GELUKT!` ja

**0x55 (`U`, `0101 0101`)**

<img src="images/metingen/man_10MHz_0x55.png" alt="Manchester 10 MHz 0x55" width="500">

| Patroon | Bittijd gemeten | Overgangen verwacht | Overgangen gemeten | Correct? | Opmerking |
|---|---|---|---|---|---|
| 0x55 | ± 100 ns (afgelezen) | 8 | 8 | ja | flanken sterk afgerond (bijna driehoekig), maar alle 8 middenovergangen nog herkenbaar |

## 6. Samenvatting

| Bitrate | Correct? | Opmerking |
|---|---|---|
| 1 MHz | ja | 8 middenovergangen, `U` correct gedecodeerd |
| 2 MHz | ja | 8 middenovergangen, `U` correct gedecodeerd |
| 4 MHz | ja | 8 middenovergangen, `U` correct gedecodeerd |
| 8 MHz | ja | 8 middenovergangen, flanken afgerond |
| 10 MHz | ja | 8 middenovergangen, flanken sterk afgerond |

Hoogste correcte bitrate: **10 Mbit/s** (hoogste geteste waarde, de grens van de encoder is niet bereikt)
