#include "ring_buffer.h"

static bool push(RingBuffer_t *self, uint8_t byte)
{
    uint32_t head = self->head;
    if ((uint32_t)(head - self->tail) >= RING_CAPACITY) {
        self->overflow_count++;
        return false;
    }
    self->data[head & (RING_CAPACITY - 1u)] = byte;
    self->head = head + 1u;
    return true;
}

static bool pop(RingBuffer_t *self, uint8_t *byte)
{
    uint32_t tail = self->tail;
    if (tail == self->head) {
        return false;
    }
    *byte = self->data[tail & (RING_CAPACITY - 1u)];
    self->tail = tail + 1u;
    return true;
}

static bool is_empty(const RingBuffer_t *self)
{
    return self->tail == self->head;
}

void RingBuffer_Init(RingBuffer_t *self)
{
    self->head = 0;
    self->tail = 0;
    self->overflow_count = 0;
    self->push = push;
    self->pop = pop;
    self->is_empty = is_empty;
}
