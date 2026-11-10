#include "ring_buffer.h"

#include <stddef.h>

#define RB_MIN_SIZE 2u

rb_status_t ring_buffer_init(ring_buffer_t *rb, uint8_t *storage, uint32_t size)
{
    rb_status_t status = RB_ERR_PARAM;

    if (rb != NULL) {
        rb->head = 0u;
        rb->tail = 0u;
        rb->dropped = 0u;
        if ((storage != NULL) && (size >= RB_MIN_SIZE) && ((size & (size - 1u)) == 0u)) {
            rb->storage = storage;
            rb->mask = size - 1u;
            status = RB_OK;
        } else {
            rb->storage = NULL;
            rb->mask = 0u;
        }
    }
    return status;
}

rb_status_t ring_buffer_push(ring_buffer_t *rb, uint8_t byte)
{
    rb_status_t status = RB_ERR_PARAM;

    if ((rb != NULL) && (rb->storage != NULL)) {
        const uint32_t head = rb->head;
        if ((head - rb->tail) > rb->mask) {
            rb->dropped++;
            status = RB_ERR_FULL;
        } else {
            rb->storage[head & rb->mask] = byte;
            rb->head = head + 1u;
            status = RB_OK;
        }
    }
    return status;
}

rb_status_t ring_buffer_pop(ring_buffer_t *rb, uint8_t *byte)
{
    rb_status_t status = RB_ERR_PARAM;

    if ((rb != NULL) && (rb->storage != NULL) && (byte != NULL)) {
        const uint32_t tail = rb->tail;
        if (rb->head == tail) {
            status = RB_ERR_EMPTY;
        } else {
            *byte = rb->storage[tail & rb->mask];
            rb->tail = tail + 1u;
            status = RB_OK;
        }
    }
    return status;
}

uint32_t ring_buffer_count(const ring_buffer_t *rb)
{
    uint32_t count = 0u;

    if ((rb != NULL) && (rb->storage != NULL)) {
        count = rb->head - rb->tail;
    }
    return count;
}

uint32_t ring_buffer_free(const ring_buffer_t *rb)
{
    uint32_t space = 0u;

    if ((rb != NULL) && (rb->storage != NULL)) {
        space = (rb->mask + 1u) - (rb->head - rb->tail);
    }
    return space;
}
