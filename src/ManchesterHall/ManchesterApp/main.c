/*******************************************************************************
 * Header Files
 ******************************************************************************/

#if defined(CY_USING_HAL)
#include "cyhal.h"
#endif

#include "cybsp.h"
#include "cy_gpio.h"

/*******************************************************************************
 * Configuration
 ******************************************************************************/

/* GPIO */
#define PIN_LINE_OUT       P9_0

/* Direct PDL GPIO mapping */
#define LINE_PORT          GPIO_PRT9
#define LINE_PIN           0u

/* SPI */
#define PIN_SPI_MOSI       P13_0
#define PIN_SPI_MISO       P13_1
#define PIN_SPI_CLK        P13_2
#define PIN_SPI_CS         P13_3

/* Timing */
#define BITRATE_HZ         10000u
#define TICK_HZ            (BITRATE_HZ * 2u)

#define TIMER_CLK_HZ       1000000u

/* Ringbuffer */
#define RX_SIZE            64u
#define RX_MASK            (RX_SIZE - 1u)

/*******************************************************************************
 * Global Variables
 ******************************************************************************/

static cyhal_spi_t spi;
static cyhal_timer_t tick_timer;

/*
 * Ringbuffer bevat gecodeerde 16-bit niveaupatronen
 * (1 bit per halve bittijd) in plaats van ruwe SPI-bytes.
 */
static volatile uint16_t ring[RX_SIZE];

static volatile uint32_t head = 0u;
static volatile uint32_t tail = 0u;

/* SPI */
static uint8_t rx_byte;
static const uint8_t dummy_tx = 0x00u;

/* Encoder state: alleen timer-ISR */
static uint16_t shift_pattern = 0u;
static uint8_t ticks_left = 0u;
static bool encoder_active = false;

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/

static void spi_cb(void *arg, cyhal_spi_event_t event);
static void tick_cb(void *arg, cyhal_timer_event_t event);

static uint16_t encode_byte(uint8_t data);

/*******************************************************************************
 * Manchester Encoder (G.E. Thomas)
 *
 * Per bit (twee halve bits, eerste halve bit eerst):
 *   1 = hoog -> laag  -> "10"
 *   0 = laag -> hoog  -> "01"
 *
 * MSB first.
 *
 * Output:
 *   16-bit niveaupatroon: elke bit is het niveau van een halve bittijd.
 *
 ******************************************************************************/

static uint16_t encode_byte(uint8_t data)
{
    uint16_t pattern = 0u;

    for (uint8_t mask = 0x80u; mask != 0u; mask >>= 1u)
    {
        pattern <<= 2u;

        if ((data & mask) == 0u)
        {
            pattern |= 0x01u;   /* 0: laag, dan hoog */
        }
        else
        {
            pattern |= 0x02u;   /* 1: hoog, dan laag */
        }
    }

    return pattern;
}

/*******************************************************************************
 * SPI Callback
 *
 * Ontvangt een byte.
 * Start zo snel mogelijk de volgende SPI-transfer.
 * Plaatst een vooraf gecodeerd patroon in de ringbuffer.
 ******************************************************************************/

static void spi_cb(void *arg, cyhal_spi_event_t event)
{
    (void)arg;

    if ((event & CYHAL_SPI_IRQ_DONE) == 0u)
    {
        return;
    }

    /* Kopieer ontvangen byte voordat RX-buffer opnieuw gebruikt wordt */
    uint8_t received = rx_byte;

    /* Start direct volgende SPI-ontvangst */
    cy_rslt_t result;

    result = cyhal_spi_transfer_async(&spi, &dummy_tx, 1u, &rx_byte, 1u);

    (void)result;

    /* Codeer byte naar 16-bit transitiepatroon */
    uint16_t encoded = encode_byte(received);

    /* Plaats in ringbuffer indien niet vol */
    uint32_t current_head = head;

    if ((uint32_t)(current_head - tail) < RX_SIZE)
    {
        ring[current_head & RX_MASK] = encoded;

        /* Publiceer pas nadat data geschreven is */
        head = current_head + 1u;
    }

    /* Buffer vol: byte wordt genegeerd */
}

/*******************************************************************************
 * Timer Callback
 *
 * Elke halve bittijd.
 *
 * Zo weinig mogelijk berekeningen:
 *   1. Indien idle: haal nieuw patroon op (geen data: lijn in rust hoog).
 *   2. Zet het niveau van het hoogste bit op de uitgang.
 *   3. Shift patroon.
 ******************************************************************************/

static void tick_cb(void *arg, cyhal_timer_event_t event)
{
    (void)arg;
    (void)event;

    /* Nieuw bytepatroon ophalen indien encoder idle is */
    if (!encoder_active)
    {
        uint32_t current_tail = tail;

        if (current_tail == head)
        {
            Cy_GPIO_Set(LINE_PORT, LINE_PIN);   /* rust: hoog */
            return;
        }

        shift_pattern = ring[current_tail & RX_MASK];

        tail = current_tail + 1u;

        ticks_left = 16u;
        encoder_active = true;
    }

    /* Niveau van deze halve bit */
    if ((shift_pattern & 0x8000u) != 0u)
    {
        Cy_GPIO_Set(LINE_PORT, LINE_PIN);
    }
    else
    {
        Cy_GPIO_Clr(LINE_PORT, LINE_PIN);
    }

    /* Volgende halve bit */
    shift_pattern <<= 1u;

    /* Byte volledig verzonden? */
    if (--ticks_left == 0u)
    {
        encoder_active = false;
    }
}

/*******************************************************************************
 * Main
 ******************************************************************************/

int main(void)
{
    cy_rslt_t result;

#if defined(CY_DEVICE_SECURE) && defined(CY_USING_HAL)

    cyhal_wdt_t wdt_obj;

    result = cyhal_wdt_init(
        &wdt_obj,
        cyhal_wdt_get_max_timeout_ms()
    );

    CY_ASSERT(CY_RSLT_SUCCESS == result);

    cyhal_wdt_free(&wdt_obj);

#endif

    /* Board initialization */

    result = cybsp_init();
    CY_ASSERT(CY_RSLT_SUCCESS == result);

    __enable_irq();

    /***************************************************************************
     * GPIO initialization
     **************************************************************************/

    result = cyhal_gpio_init(PIN_LINE_OUT, CYHAL_GPIO_DIR_OUTPUT, CYHAL_GPIO_DRIVE_STRONG, true);   /* rust: hoog */

    CY_ASSERT(CY_RSLT_SUCCESS == result);

    /***************************************************************************
     * SPI Slave initialization
     **************************************************************************/

    result = cyhal_spi_init(&spi, PIN_SPI_MOSI, PIN_SPI_MISO, PIN_SPI_CLK, PIN_SPI_CS, NULL, 8u, CYHAL_SPI_MODE_00_MSB, true);

    CY_ASSERT(CY_RSLT_SUCCESS == result);

    cyhal_spi_register_callback(&spi, spi_cb, NULL);

    cyhal_spi_enable_event(&spi, CYHAL_SPI_IRQ_DONE, 3u, true);

    result = cyhal_spi_transfer_async(&spi, &dummy_tx, 1u, &rx_byte, 1u);

    CY_ASSERT(CY_RSLT_SUCCESS == result);

    /***************************************************************************
     * Timer initialization
     **************************************************************************/

    const cyhal_timer_cfg_t cfg =
    {
        .is_continuous = true,
        .direction = CYHAL_TIMER_DIR_UP,
        .is_compare = false,
        .period = (TIMER_CLK_HZ / TICK_HZ) - 1u,
        .compare_value = 0u,
        .value = 0u
    };

    result = cyhal_timer_init(&tick_timer, NC, NULL);

    CY_ASSERT(CY_RSLT_SUCCESS == result);

    result = cyhal_timer_configure(&tick_timer, &cfg);

    CY_ASSERT(CY_RSLT_SUCCESS == result);

    result = cyhal_timer_set_frequency(&tick_timer, TIMER_CLK_HZ);

    CY_ASSERT(CY_RSLT_SUCCESS == result);

    cyhal_timer_register_callback(&tick_timer, tick_cb, NULL);
    cyhal_timer_enable_event(&tick_timer, CYHAL_TIMER_IRQ_TERMINAL_COUNT, 0u, true);

    result = cyhal_timer_start(&tick_timer);

    CY_ASSERT(CY_RSLT_SUCCESS == result);

    /***************************************************************************
     * Main loop
     **************************************************************************/

    for (;;)
    {
    }
}

/* [] END OF FILE */
