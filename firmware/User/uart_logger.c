#include "NuMicro.h"
#include "ring_buffer.h"
#include "uart_logger.h"
#include <string.h>

static RingBuffer_t tx;
static RingBuffer_t rx;

static void logger_init(void)
{
    NVIC_DisableIRQ(UART02_IRQn);
    RingBuffer_Init(&tx);
    RingBuffer_Init(&rx);
    SYS_UnlockReg();
    CLK_EnableXtalRC(CLK_PWRCTL_HIRCEN_Msk);
    CLK_WaitClockReady(CLK_STATUS_HIRCSTB_Msk);
    CLK_SetModuleClock(UART0_MODULE, CLK_CLKSEL1_UART0SEL_HIRC, CLK_CLKDIV0_UART0(1));
    CLK_EnableModuleClock(UART0_MODULE);
    SYS_ResetModule(UART0_RST);
    SYS->GPB_MFPH = (SYS->GPB_MFPH & ~(SYS_GPB_MFPH_PB12MFP_Msk | SYS_GPB_MFPH_PB13MFP_Msk))
                  | SYS_GPB_MFPH_PB12MFP_UART0_RXD | SYS_GPB_MFPH_PB13MFP_UART0_TXD;
    SYS_LockReg();
    UART_Open(UART0, 115200);
    UART_SetTimeoutCnt(UART0, 40);
    UART0->INTEN |= UART_INTEN_RDAIEN_Msk | UART_INTEN_RXTOIEN_Msk;
    NVIC_ClearPendingIRQ(UART02_IRQn);
    NVIC_EnableIRQ(UART02_IRQn);
}

/* Main loop is the sole producer. ISR can only increase available space. */
static bool write_line(const char *text)
{
    size_t length = strlen(text);
    uint32_t used = tx.head - tx.tail;
    if (length > RING_CAPACITY - used) {
        tx.overflow_count++;
        return false;
    }
    for (size_t i = 0; i < length; ++i)
        tx.push(&tx, (uint8_t)text[i]);
    UART0->INTEN |= UART_INTEN_THREIEN_Msk;
    return true;
}

static bool read_byte(uint8_t *out)
{
    return rx.pop(&rx, out);
}

static uint32_t get_tx_overflow_count(void)
{
    return tx.overflow_count;
}

static uint32_t get_rx_overflow_count(void)
{
    return rx.overflow_count;
}

const UART_Logger_t *UART_Logger_GetInstance(void)
{
    static const UART_Logger_t logger = {
        .init = logger_init,
        .write_line = write_line,
        .read_byte = read_byte,
        .get_tx_overflow_count = get_tx_overflow_count,
        .get_rx_overflow_count = get_rx_overflow_count
    };
    return &logger;
}
void UART02_IRQHandler(void)
{
    uint8_t byte;
    while ((UART0->FIFOSTS & UART_FIFOSTS_RXEMPTY_Msk) == 0u)
        rx.push(&rx, (uint8_t)UART_READ(UART0));

    if ((UART0->INTSTS & UART_INTSTS_THREINT_Msk) != 0u) {
        while (!UART_IS_TX_FULL(UART0) && tx.pop(&tx, &byte))
            UART_WRITE(UART0, byte);
        if (tx.is_empty(&tx))
            UART0->INTEN &= ~UART_INTEN_THREIEN_Msk;
    }
}
