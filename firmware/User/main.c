#include "NuMicro.h"
#include "uart_logger.h"

static volatile uint32_t milliseconds;
void SysTick_Handler(void)
{
    ++milliseconds;
}

int main(void)
{
    const UART_Logger_t *logger = UART_Logger_GetInstance();
    uint32_t last = 0;
    logger->init();
    SystemCoreClockUpdate();
    if (SysTick_Config(SystemCoreClock / 1000u) != 0u)
        for (;;) { __WFI(); }
    for (;;) {
        uint32_t now = milliseconds;
        if ((uint32_t)(now - last) >= 1000u) {
            last = now;
            logger->write_line("UART READY\r\n");
        }
        __WFI();
    }
}
