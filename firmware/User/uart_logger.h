#ifndef UART_LOGGER_H
#define UART_LOGGER_H
#include <stdbool.h>
#include <stdint.h>
typedef struct {
    void (*init)(void);
    bool (*write_line)(const char *text);
    bool (*read_byte)(uint8_t *out);
} UART_Logger_t;
const UART_Logger_t *UART_Logger_GetInstance(void);
#endif
