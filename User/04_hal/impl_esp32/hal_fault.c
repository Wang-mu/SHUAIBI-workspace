#include "hal_fault.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stddef.h>

static hal_fault_indicator_t s_indicator;

void hal_fault_indicator_register(hal_fault_indicator_t indicator)
{
    s_indicator = indicator;
}

void hal_fault_indicator_run(hal_fault_t fault)
{
    (void)fault;

    for (;;)
    {
        if (s_indicator != NULL)
        {
            s_indicator(1U);
        }
        vTaskDelay(pdMS_TO_TICKS(100));

        if (s_indicator != NULL)
        {
            s_indicator(0U);
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
