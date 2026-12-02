# Smart I/O – Differential Manchester

## Doel

De Differential Manchester-codering gebeurt volledig in de **Smart I/O** van poort 9, zonder CPU. De Smart I/O leest de SPI-signalen van de master en zet het gecodeerde signaal op **P9_1**.

Regel (IEEE 802.5):

- In het **midden** van de bit klapt de lijn **altijd** om.
- Aan het **begin** van de bit: **0** = omklappen, **1** = niet omklappen.

## Instellingen

| Instelling | Waarde |
|---|---|
| Poort | 9 |
| Klok | 8-bit divider 6, ± 100 MHz (1 tik = 10 ns) |
| Ingangen | synchroon |
| Uitgang | P9_1 |

| Pin | Signaal |
|---|---|
| P9_0 | MOSI |
| P9_1 | Uitgang (lijncode) |
| P9_2 | SCLK |
| P9_4 | CS (actief laag) |

SPI staat in mode 0: de clk is laag in de eerste helft van de bit en hoog in de tweede helft. De stijgende flank van de clk is dus het **midden** van de bit.

## Routing

<img src="images/smartio/dman-routing.png" width="600">

We gebruiken 6 LUTs. Hieronder staan ze in de volgorde waarin het signaal erdoor gaat.

| LUT | Naam | Mode | Hex | Ingangen (TR0 / TR1 / TR2) |
|---|---|---|---|---|
| LUT0 | Vertraagde clk | Sequential | 0xAA | SCLK / SCLK / SCLK |
| LUT3 | Puls | Combinatorial | 0x20 | SCLK / LUT0 / MOSI |
| LUT5 | Geheugen | Sequential | 0x66 | LUT3 / LUT5 / LUT3 |
| LUT4 | CS doorgeven | Combinatorial | 0xAA | CS / CS / CS |
| LUT2 | Stil zonder data | Combinatorial | 0xEE | MOSI / LUT4 / MOSI |
| LUT1 | Uitgang P9_1 | Sequential | 0x1E | LUT2 / LUT0 / LUT5 |

## LUT0 – vertraagde clk

<img src="images/smartio/dman-lut0.png" width="500">

LUT0 is de vertraagde clk. De Smart I/O weet alleen of een signaal 0 of 1 is, hij weet niet wanneer het verandert. Daarom vergelijken we de vertraagde clk met de clk. Zo weet de Smart I/O wanneer de clk omhoog gaat, en dat gebeurt in het midden van de bit.

## LUT3 – puls

<img src="images/smartio/dman-lut3.png" width="500">

LUT3 maakt de puls. Hij checkt 3 dingen: de clk is hoog, en de vertraagde clk is laag, en MOSI is hoog. Dan is de uitgang 1. Zo krijgt LUT5 een puls per 1-bit, en geen puls bij een 0-bit.

## LUT5 – geheugen

<img src="images/smartio/dman-lut5.png" width="500">

LUT5 is het geheugen. Hij krijgt zijn eigen uitgang terug als ingang en klapt om bij elke puls van LUT3, dus 1 keer per 1-bit. Zo onthoudt hij of de lijn hoog of laag stond. Dat is nodig, omdat Differential Manchester werkt met omklappen ten opzichte van de vorige bit.

## LUT4 – CS doorgeven

<img src="images/smartio/dman-lut4.png" width="500">

LUT4 geeft CS door aan LUT2, zonder vertraging. LUT0 tot LUT3 kunnen alleen pin 0 tot 3 lezen, maar CS zit op pin 4. Daarom leest LUT4 pin 4. Hij rekent zelf niets: wat erin komt, gaat er ook zo uit.

## LUT2 – stil zonder data

<img src="images/smartio/dman-lut2.png" width="500">

De uitgang van LUT2 is 1 als CS of MOSI hoog is. Als de master een byte stuurt, is CS laag en komt de bit van MOSI gewoon door. Als er niets verstuurd wordt, is CS hoog en is de uitgang altijd 1. Een 1 betekent niet omklappen, zo blijft de lijn stil. De uitgang gaat naar LUT1.

## LUT1 – uitgang

<img src="images/smartio/dman-lut1.png" width="500">

LUT1 maakt het echte signaal op P9_1. Met de vertraagde clk weet hij in welke helft van de bit we zitten. In de eerste helft rekent hij het geheugen XOR de uitgang van LUT2: bij een 0 klapt de lijn om, bij een 1 blijft ze staan. In de tweede helft geeft hij het omgekeerde van het geheugen, dus klapt de lijn altijd om in het midden. De flipflop zorgt dat er alleen schone niveaus op de pin komen.

## Samenvatting

1. **LUT0** maakt de vertraagde clk, zo zie je het midden van de bit.
2. **LUT3** geeft een puls bij elke 1-bit.
3. **LUT5** onthoudt of de lijn hoog of laag stond.
4. **LUT4** geeft CS door.
5. **LUT2** zorgt dat de lijn stil blijft als er niets verstuurd wordt.
6. **LUT1** zet het echte signaal op P9_1.

<img src="images/differential-manchester.svg" width="600">
