/*******************************************************************************
* Polaire biphase differential Manchester - Smart I/O (PDL)
*
* Pinnen (zelfde als het Manchester-project, verbind P9_x van de master
* met P9_x van dit bord + GND):
*   P9_0 SPI_SLAVE_MOSI  ingang
*   P9_2 SPI_SLAVE_CLK   ingang (SPI mode 0)
*   P9_4 SPI_SLAVE_CS    ingang (actief laag)
*   P9_1 OUTPUT_MAN      uitgang: differential Manchester
*
* Werking in Smart I/O (klok = div_8[6] = clk_peri, ingangen gesynchroniseerd):
*   LUT0  SCLK_d = reg(SCLK)                       vertraagde klok
*   LUT3  t      = SCLK & !SCLK_d & MOSI           stijgende flank met bit 1
*   LUT5  r      = reg(r ^ t)                      toggle-bit: wisselt bij elke 1
*   LUT4  CS doorgeven, LUT2  m = MOSI | CS        buiten een byte: m = 1
*   LUT1  out    = reg(SCLK_d ? !r : r ^ m)        -> P9_1
*******************************************************************************/

#include "cy_pdl.h"
#include "cybsp.h"

int main(void)
{
    cy_rslt_t result;
    cy_en_smartio_status_t status;

    /* Pinnen, klokdeler (div_8[6]) en routing uit design.modus */
    result = cybsp_init();
    CY_ASSERT(CY_RSLT_SUCCESS == result);
    (void)result;

    /* cybsp_init() start de Smart I/O niet zelf */
    status = Cy_SmartIO_Init(ioss_0_port_9_smartio_0_HW, &ioss_0_port_9_smartio_0_config);
    CY_ASSERT(CY_SMARTIO_SUCCESS == status);
    (void)status;

    Cy_SmartIO_Enable(ioss_0_port_9_smartio_0_HW);

    for (;;)
    {
        /* Alles gebeurt in de Smart I/O hardware */
    }
}

/* [] END OF FILE */
