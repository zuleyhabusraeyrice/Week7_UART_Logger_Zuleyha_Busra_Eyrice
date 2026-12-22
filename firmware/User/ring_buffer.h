#ifndef RING_BUFFER_H
#define RING_BUFFER_H
#include <stdbool.h>
#include <stdint.h>

#define RING_CAPACITY 256u
typedef struct RingBuffer RingBuffer_t;

/* One producer and one consumer per queue. Initialize before enabling IRQs. */
struct RingBuffer {
    volatile uint8_t data[RING_CAPACITY];
    volatile uint32_t head;
    volatile uint32_t tail;
    volatile uint32_t overflow_count;
    bool (*push)(RingBuffer_t *self, uint8_t byte);
    bool (*pop)(RingBuffer_t *self, uint8_t *byte);
    bool (*is_empty)(const RingBuffer_t *self);
};

void RingBuffer_Init(RingBuffer_t *self);
#endif
