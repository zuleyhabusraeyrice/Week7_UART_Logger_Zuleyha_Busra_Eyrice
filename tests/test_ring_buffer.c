#include "ring_buffer.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    static RingBuffer_t queue;
    uint8_t byte = 0;
    unsigned i;
    const char letters[] = "ABC";
    RingBuffer_Init(&queue);
    assert(queue.is_empty(&queue));
    assert(!queue.pop(&queue, &byte));

    for (i = 0; i < 3; i++)
        assert(queue.push(&queue, (uint8_t)letters[i]));
    for (i = 0; i < 3; i++) {
        assert(queue.pop(&queue, &byte));
        assert(byte == (uint8_t)letters[i]);
        putchar(byte);
    }
    puts(" - FIFO PASS");

    for (i = 0; i < RING_CAPACITY; i++)
        assert(queue.push(&queue, (uint8_t)i));
    assert(!queue.push(&queue, 42));
    assert(queue.overflow_count == 1);
    for (i = 0; i < RING_CAPACITY; i++) {
        assert(queue.pop(&queue, &byte));
        assert(byte == (uint8_t)i);
    }
    assert(queue.is_empty(&queue));
    puts("Empty, full, overflow and wrap-around: PASS");
    return 0;
}
