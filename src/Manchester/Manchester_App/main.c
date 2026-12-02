#include "cyhal.h"
#include "cybsp.h"
#include "cy_pdl.h"

void handle_error(uint32_t status)
{
    if (status != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }
}

int main(void)
{
    cy_rslt_t result;
    cy_en_smartio_status_t status;

    result = cybsp_init();
    handle_error(result);

    __enable_irq();

    status = Cy_SmartIO_Init(
        ioss_0_port_9_smartio_0_HW,
        &ioss_0_port_9_smartio_0_config
    );

    if (status != CY_SMARTIO_SUCCESS)
    {
        CY_ASSERT(0);
    }

    Cy_SmartIO_Enable(
        ioss_0_port_9_smartio_0_HW
    );

    for (;;)
    {
    }
}