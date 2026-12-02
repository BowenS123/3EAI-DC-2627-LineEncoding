# Smart I/O – Manchester (G.E. Thomas)

## Doel

De Manchester-codering gebeurt volledig in de **Smart I/O** van poort 9, zonder CPU. De Smart I/O leest de SPI-signalen van de master en zet het gecodeerde signaal op **P9_1**.

Regel (G.E. Thomas):

- In het **midden** van elke bit is er een overgang.
- **1** = van hoog naar laag
- **0** = van laag naar hoog

## Instellingen

| Instelling | Waarde |
|---|---|
| Poort | 9 |
| Klok | 8-bit divider 6, ± 100 MHz (1 tik = 10 ns) |
| Ingangen | asynchroon |
| Uitgang | P9_1 |

| Pin | Signaal |
|---|---|
| P9_0 | MOSI |
| P9_1 | Uitgang (lijncode) |
| P9_2 | SCLK |
| P9_4 | CS (actief laag) |

SPI staat in mode 0: de clk is laag in de eerste helft van de bit en hoog in de tweede helft.

## Routing

<img src="images/smartio/manchester-routing.png" width="600">

| LUT | Naam | Mode | Hex | Ingangen (TR0 / TR1 / TR2) |
|---|---|---|---|---|
| LUT1 | Uitgang P9_1 | Sequential (gated) output | 0x66 | SCLK / MOSI / SCLK |
| LUT4 | CS OF LUT1 | TR2 gated, combinatorial output | 0xFE | CS / CS / LUT1 |

## LUT1 – uitgang

<img src="images/smartio/manchester-lut1.png" width="500">

LUT1 maakt het echte signaal op P9_1. De uitgang is clk XOR MOSI. In de eerste helft van de bit is de clk laag, dan komt de bit zelf op de lijn. In de tweede helft is de clk hoog, dan komt het omgekeerde van de bit op de lijn. Bij een 1 gaat de lijn dus van hoog naar laag, en bij een 0 van laag naar hoog. De flipflop zorgt dat er alleen schone niveaus op de pin komen.

TR0 en TR2 zijn allebei de clk. Daardoor kunnen alleen de rijen voorkomen waar TR0 en TR2 gelijk zijn:

| clk | MOSI | Uitgang |
|---|---|---|
| 0 | 0 | 0 |
| 0 | 1 | 1 |
| 1 | 0 | 1 |
| 1 | 1 | 0 |

## LUT4 – CS OF LUT1

<img src="images/smartio/manchester-lut4.png" width="500">

LUT4 rekent CS OF de uitgang van LUT1. Deze uitgang staat op P9_4, maar die pin is ingesteld als ingang (CS). Daardoor komt de uitgang van LUT4 nergens terecht, en heeft deze LUT geen effect op het signaal.

## Samenvatting

1. **LUT1** zet clk XOR MOSI op P9_1. Dat is Manchester G.E. Thomas.
2. **LUT4** heeft geen effect.

Manchester heeft maar 1 echte LUT nodig, omdat er geen geheugen van de vorige bit nodig is. Bij Differential Manchester zijn er 6 LUTs nodig.
