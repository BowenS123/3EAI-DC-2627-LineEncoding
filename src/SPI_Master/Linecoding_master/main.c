/*
 *	Evaluation for Line Encoding
 *
 *	Received UART data is send over SPI (SCB2 master, mode 0, MSB first, 1 MHz)
 *		P9_0 => MOSI
 *		P9_2 => CLK
 *		P9_4 => SS/CS (actief laag, als GPIO bediend rond elke byte)
 */

#include "cyhal.h"
#include "cybsp.h"
#include "cy_retarget_io.h"

#define SPI_FREQ_HZ     1000000UL

int main(void)
{
    cyhal_spi_t mSPI;
    cy_rslt_t result;
    uint8_t c;

    cybsp_init();

    cyhal_gpio_init(CYBSP_USER_LED, CYHAL_GPIO_DIR_OUTPUT, CYHAL_GPIO_DRIVE_STRONG, CYBSP_LED_STATE_OFF);

    cy_retarget_io_init(CYBSP_DEBUG_UART_TX, CYBSP_DEBUG_UART_RX, CY_RETARGET_IO_BAUDRATE);

    __enable_irq();

    printf("\x1b[2J\x1b[;H");
    printf("   Evaluation Line Coding - SPI Master  \r\n");

    /* CS als gewone GPIO: hoog = niet geselecteerd */
    cyhal_gpio_init(CYBSP_SPI_CS, CYHAL_GPIO_DIR_OUTPUT, CYHAL_GPIO_DRIVE_STRONG, true);

    /* SPI master op SCB2: MOSI P9_0, geen MISO, CLK P9_2, CS zelf bediend */
    result = cyhal_spi_init(&mSPI, CYBSP_SPI_MOSI, NC, CYBSP_SPI_CLK, NC, NULL, 8, CYHAL_SPI_MODE_00_MSB, false);

    if (result == CY_RSLT_SUCCESS)
    {
        result = cyhal_spi_set_frequency(&mSPI, SPI_FREQ_HZ);
    }

    if (result == CY_RSLT_SUCCESS)
    {
        printf("SPI Initialisatie GELUKT!\r\n");
    }
    else
    {
        printf("SPI Initialisatie MISLUKT! Error: 0x%08X\r\n", (unsigned int)result);
    }

    printf("\r\nTyp een karakter: het wordt meteen via SPI verzonden.\r\n\r\n");

    for (;;)
    {
        if (result == CY_RSLT_SUCCESS)
        {
            /* Wacht op 1 karakter van de UART (geen Enter nodig) */
            if (cyhal_uart_getc(&cy_retarget_io_uart_obj, &c, 0) == CY_RSLT_SUCCESS)
            {
                cyhal_gpio_write(CYBSP_SPI_CS, false);    /* CS actief */
                cyhal_spi_send(&mSPI, c);               /* blokkeert tot byte weg is */
                cyhal_gpio_write(CYBSP_SPI_CS, true);     /* CS inactief */

                printf("Verzonden via SPI: '%c' (0x%02X)\r\n", (c >= 0x20 && c < 0x7F) ? c : '.', c);
                cyhal_gpio_toggle(CYBSP_USER_LED);
            }
        }
        else
        {
            cyhal_gpio_toggle(CYBSP_USER_LED);
            cyhal_system_delay_ms(1000);
        }
    }
}
