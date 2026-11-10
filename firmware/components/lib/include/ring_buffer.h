#ifndef RING_BUFFER_H
#define RING_BUFFER_H

/*
 * Byte ring buffer, single producer / single consumer (SPSC), lock-free.
 *
 * Ownership rule: `head` is written only by the producer (ring_buffer_push),
 * `tail` is written only by the consumer (ring_buffer_pop). Each side only
 * reads the other's index, so no lock is needed. Supported model: exactly one
 * producer context (task or ISR) and exactly one consumer context.
 *
 * Memory ordering: push issues a release fence between the slot write and the
 * head store, pop issues an acquire fence after reading head and a release
 * fence between the slot read and the tail store (C11 <stdatomic.h>). This
 * makes the buffer valid for producer/consumer on one core (task vs ISR) and
 * across the two cores of the ESP32.
 *
 * Overflow policy: a push on a full buffer REJECTS the new byte (old data is
 * kept) and increments `dropped`.
 *
 * Pure C, no ESP-IDF or HAL dependencies.
 */

#include <stdint.h>

typedef enum { RB_OK = 0, RB_ERR_PARAM, RB_ERR_FULL, RB_ERR_EMPTY } rb_status_t;

typedef struct {
    uint8_t *storage;
    uint32_t mask;          /* size - 1; size is a power of two, >= 2 */
    volatile uint32_t head; /* free-running, written only by the producer */
    volatile uint32_t tail; /* free-running, written only by the consumer */
    uint32_t dropped;       /* bytes rejected because the buffer was full */
} ring_buffer_t;

/**
 * Initialise a ring buffer over caller-provided storage.
 * @param rb      buffer object to initialise
 * @param storage backing array, at least `size` bytes
 * @param size    capacity in bytes; must be a power of two and >= 2
 * @return RB_OK, or RB_ERR_PARAM if rb/storage is NULL or size is invalid.
 *         On RB_ERR_PARAM with a non-NULL rb, the buffer is left in a rejected
 *         state (storage NULL, indices 0): push/pop return RB_ERR_PARAM and
 *         count/free return 0. Using a struct that was never passed to init and
 *         is not zeroed is still undefined behaviour.
 */
rb_status_t ring_buffer_init(ring_buffer_t *rb, uint8_t *storage, uint32_t size);

/**
 * Append one byte. Producer side only.
 * @param rb   initialised buffer
 * @param byte value to store
 * @return RB_OK; RB_ERR_FULL if full (byte rejected, `dropped` incremented);
 *         RB_ERR_PARAM if rb is NULL or the buffer is not successfully initialised
 */
rb_status_t ring_buffer_push(ring_buffer_t *rb, uint8_t byte);

/**
 * Remove the oldest byte. Consumer side only.
 * @param rb   initialised buffer
 * @param byte output; left untouched unless RB_OK is returned
 * @return RB_OK; RB_ERR_EMPTY if empty; RB_ERR_PARAM if rb or byte is NULL or the
 *         buffer is not successfully initialised
 */
rb_status_t ring_buffer_pop(ring_buffer_t *rb, uint8_t *byte);

/**
 * Number of bytes currently stored.
 * @param rb buffer
 * @return byte count; 0 if rb is NULL or not initialised
 */
uint32_t ring_buffer_count(const ring_buffer_t *rb);

/**
 * Number of bytes that can still be pushed.
 * @param rb buffer
 * @return free space; 0 if rb is NULL or not initialised
 */
uint32_t ring_buffer_free(const ring_buffer_t *rb);

#endif /* RING_BUFFER_H */
