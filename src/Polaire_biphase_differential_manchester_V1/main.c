/*******************************************************************************
* Header Files
*******************************************************************************/
#if defined (CY_USING_HAL)
#include "cyhal.h"
#endif
#include "cybsp.h"
/******************************************************************************
* Macros
*******************************************************************************/
/* Uitgangen */
#define PIN_LINE_OUT    P9_0     /* Differential Manchester uitgang */
#define PIN_LAT_TEST    P9_1     /* latency-meetpin voor logic analyzer */

/* SPI-slave pinnen */
#define PIN_SPI_MOSI    P13_0
#define PIN_SPI_MISO    P13_1    /* niet bedraad, maar HAL vraagt er een */
#define PIN_SPI_CLK     P13_2
#define PIN_SPI_CS      P13_3

/* Timing */
#define BITRATE_HZ      1000u                 /* test: 1k, 10k, 50k, 100k */
#define TICK_HZ         (BITRATE_HZ * 2u)     /* 1 tick = halve bittijd */
#define TIMER_CLK_HZ    1000000u

/* Ringbuffer voor ontvangen SPI-bytes (macht van 2) */
#define RX_SIZE         64u

/*******************************************************************************
* Global Variables
*******************************************************************************/
static cyhal_spi_t   spi;
static cyhal_timer_t tick_timer;

static volatile uint8_t  ring[RX_SIZE];
static volatile uint32_t head = 0;
static volatile uint32_t tail = 0;

static uint8_t rx_byte;
static uint8_t dummy_tx = 0x00;

/* Encoder-state (alleen gebruikt in de timer-ISR) */
static uint8_t cur_byte;
static int8_t  bit_idx = -1;    /* -1 = idle */
static uint8_t half = 0;        /* 0 = begin bit, 1 = midden bit */
static bool    level = false;

/*******************************************************************************
* Function Prototypes
*******************************************************************************/
static void spi_cb(void *arg, cyhal_spi_event_t event);
static void tick_cb(void *arg, cyhal_timer_event_t event);

/*******************************************************************************
* Function Definitions
*******************************************************************************/

/*******************************************************************************
* Function Name: spi_cb
*********************************************************************************
* Summary:
* SPI-slave callback. Zet het ontvangen byte in de ringbuffer en start direct
* een nieuwe ontvangst.
*******************************************************************************/
static void spi_cb(void *arg, cyhal_spi_event_t event)
{
    (void)arg;

    if (event & CYHAL_SPI_IRQ_DONE)
    {
        cyhal_gpio_write(PIN_LAT_TEST, true);              /* t0: byte binnen */

        if ((head - tail) < RX_SIZE)
        {
            ring[head & (RX_SIZE - 1u)] = rx_byte;
            head++;
        }
        /* buffer vol: byte wordt genegeerd */

        cyhal_spi_transfer_async(&spi, &dummy_tx, 1, &rx_byte, 1);
    }
}

/*******************************************************************************
* Function Name: tick_cb
*********************************************************************************
* Summary:
* Timer-ISR, elke halve bittijd. Differential Manchester, MSB first:
*   - bit 0: transitie aan het begin van de bit
*   - bit 1: geen transitie aan het begin
*   - altijd een transitie in het midden van de bit
*******************************************************************************/
static void tick_cb(void *arg, cyhal_timer_event_t event)
{
    (void)arg;
    (void)event;

    if (bit_idx < 0)                          /* idle: wacht op nieuwe byte */
    {
        if (tail == head)
        {
            return;
        }
        cur_byte = ring[tail & (RX_SIZE - 1u)];
        tail++;
        bit_idx = 7;
        half = 0;
    }

    if (half == 0)
    {
        if (((cur_byte >> bit_idx) & 1u) == 0u)
        {
            level = !level;                   /* 0 = transitie aan begin */
        }
        half = 1;
    }
    else
    {
        level = !level;                       /* altijd transitie in midden */
        half = 0;
        bit_idx--;
    }

    cyhal_gpio_write(PIN_LINE_OUT, level);
    cyhal_gpio_write(PIN_LAT_TEST, false);    /* t1: uitgaande flank */
}

/*******************************************************************************
* Function Name: main
*********************************************************************************
* Summary:
* Initialiseert de board, GPIO, SPI-slave en timer. Daarna wordt alles door de
* ISR's afgehandeld.
*******************************************************************************/
int main(void)
{
    cy_rslt_t result;

#if defined (CY_DEVICE_SECURE) && defined (CY_USING_HAL)
    cyhal_wdt_t wdt_obj;

    /* Clear watchdog timer so that it doesn't trigger a reset */
    result = cyhal_wdt_init(&wdt_obj, cyhal_wdt_get_max_timeout_ms());
    CY_ASSERT(CY_RSLT_SUCCESS == result);
    cyhal_wdt_free(&wdt_obj);
#endif

    /* Initialize the device and board peripherals */
    result = cybsp_init();
    CY_ASSERT(CY_RSLT_SUCCESS == result);

    /* Enable global interrupts */
    __enable_irq();

    /* GPIO */
    result = cyhal_gpio_init(PIN_LINE_OUT, CYHAL_GPIO_DIR_OUTPUT, CYHAL_GPIO_DRIVE_STRONG, false);
    CY_ASSERT(CY_RSLT_SUCCESS == result);
    result = cyhal_gpio_init(PIN_LAT_TEST, CYHAL_GPIO_DIR_OUTPUT, CYHAL_GPIO_DRIVE_STRONG, false);
    CY_ASSERT(CY_RSLT_SUCCESS == result);

    /* SPI slave, mode 0, 8 bit, MSB first */
    result = cyhal_spi_init(&spi, PIN_SPI_MOSI, PIN_SPI_MISO, PIN_SPI_CLK, PIN_SPI_CS,
                            NULL, 8, CYHAL_SPI_MODE_00_MSB, true);
    CY_ASSERT(CY_RSLT_SUCCESS == result);
    cyhal_spi_register_callback(&spi, spi_cb, NULL);
    cyhal_spi_enable_event(&spi, CYHAL_SPI_IRQ_DONE, 3, true);
    cyhal_spi_transfer_async(&spi, &dummy_tx, 1, &rx_byte, 1);

    /* Timer op halve bittijd */
    const cyhal_timer_cfg_t cfg =
    {
        .is_continuous = true,
        .direction     = CYHAL_TIMER_DIR_UP,
        .is_compare    = false,
        .period        = (TIMER_CLK_HZ / TICK_HZ) - 1u,
        .compare_value = 0,
        .value         = 0
    };
    result = cyhal_timer_init(&tick_timer, NC, NULL);
    CY_ASSERT(CY_RSLT_SUCCESS == result);
    cyhal_timer_configure(&tick_timer, &cfg);
    cyhal_timer_set_frequency(&tick_timer, TIMER_CLK_HZ);
    cyhal_timer_register_callback(&tick_timer, tick_cb, NULL);
    cyhal_timer_enable_event(&tick_timer, CYHAL_TIMER_IRQ_TERMINAL_COUNT, 3, true);
    cyhal_timer_start(&tick_timer);

    for (;;)
    {
        /* alles gebeurt in de ISR's */
    }
}

/* [] END OF FILE */