#include "hal_trace.h"
#include "esp_rom_uart.h"

/* ESP32 没有 Cortex-M 的 ITM/SWO，调试通道直接复用 UART0 控制台。 */

void hal_trace_init(void)
{
}

void hal_trace_putc(char c)
{
    esp_rom_output_tx_one_char((uint8_t)c);
}
