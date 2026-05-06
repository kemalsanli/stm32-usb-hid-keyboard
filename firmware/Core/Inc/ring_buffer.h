/**
 * @file    ring_buffer.h
 * @brief   Single-producer single-consumer (SPSC) byte ring buffer.
 *
 * A small, lock-free byte ring buffer designed for the producer-on-ISR /
 * consumer-on-main-loop pattern that the firmware uses for USART2 RX. It
 * also extracts complete `\n`-terminated lines on demand and tracks two
 * sticky error flags.
 *
 * @par Producer / consumer split
 * The producer (e.g. a UART RX ISR) calls @ref rb_push only — it writes
 * @c head and may set the @c overrun flag. The consumer (e.g. the main
 * super-loop) calls @ref rb_pop, @ref rb_pop_line, @ref rb_count,
 * @ref rb_empty, @ref rb_take_overrun and @ref rb_take_oversize — it
 * writes @c tail and may clear the sticky flags.
 *
 * @par Concurrency
 * Lock-free under the SPSC contract on Cortex-M4 because aligned
 * @c uint16_t reads and writes are single-instruction (LDRH/STRH), so
 * no torn values are possible. Counts and empty/full checks are
 * advisory; an interrupt pushing during a consumer-side query may make
 * a fresh value available immediately afterwards. That is harmless — the
 * consumer will see it on its next call.
 *
 * @par Sticky flags
 * Two flags accumulate until the consumer reads them via the
 * `rb_take_*` accessors:
 *   - @c overrun  — set when @ref rb_push hit a full buffer and dropped
 *                   a byte.
 *   - @c oversize — set when @ref rb_pop_line drained a complete line
 *                   that did not fit the caller's buffer.
 *
 * @author    Kemal Sanlı <github.com/kemalsanli>
 * @copyright MIT — see LICENSE for details
 */
#ifndef RING_BUFFER_H
#define RING_BUFFER_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/** Capacity of the buffer in bytes. Must be a power of two. */
#define RB_SIZE 512U
_Static_assert((RB_SIZE & (RB_SIZE - 1U)) == 0U, "RB_SIZE must be a power of two");

/**
 * @brief Ring buffer storage and bookkeeping.
 *
 * The structure is exposed (not opaque) so callers can statically
 * allocate one. Field accesses outside this module's API are
 * discouraged; they exist for inspection in a debugger only.
 */
typedef struct {
    volatile uint8_t  data[RB_SIZE]; /**< Backing storage. */
    volatile uint16_t head;          /**< Producer index (next write slot). */
    volatile uint16_t tail;          /**< Consumer index (next read slot). */
    volatile uint8_t  overrun;       /**< Sticky: 1 if @ref rb_push lost a byte. */
    volatile uint8_t  oversize;      /**< Sticky: 1 if @ref rb_pop_line drained an oversize line. */
} ring_buffer_t;

/**
 * @brief Initialise (or reset) a ring buffer.
 *
 * Clears head, tail and both sticky flags. Safe to call before the
 * producer-side ISR is armed; do not call after that without disabling
 * the ISR first.
 *
 * @param rb Ring buffer to initialise.
 */
void   rb_init(ring_buffer_t *rb);

/**
 * @brief Push one byte (producer side).
 *
 * On a full buffer the byte is discarded and the sticky @c overrun flag
 * is set. The flag can only be observed via @ref rb_take_overrun;
 * subsequent successful pushes return @c true and do not surface the
 * earlier loss.
 *
 * @param rb   Ring buffer.
 * @param byte Byte to enqueue.
 * @return     @c true if stored, @c false if the buffer was full.
 */
bool   rb_push(ring_buffer_t *rb, uint8_t byte);

/**
 * @brief Pop one byte (consumer side).
 *
 * @param rb  Ring buffer.
 * @param out Receives the popped byte on success; untouched on empty.
 * @return    @c true if a byte was returned, @c false if the buffer was empty.
 */
bool   rb_pop(ring_buffer_t *rb, uint8_t *out);

/**
 * @brief Number of bytes currently in the buffer.
 *
 * Advisory — a producer ISR may add a byte immediately after this
 * returns. The value never overshoots; at worst it under-reports by the
 * number of bytes pushed during the read.
 */
size_t rb_count(const ring_buffer_t *rb);

/** @brief @c true iff @ref rb_count would return zero. */
bool   rb_empty(const ring_buffer_t *rb);

/**
 * @brief Pop a complete `\n`-terminated line into a NUL-terminated C
 *        string.
 *
 * Behaviour:
 *   - @b NoLine: if the buffer does not yet contain a `\n`, returns
 *     @c false and the buffer is unchanged.
 *   - @b OK:     a complete line of length < @p max_len is copied
 *     (without the trailing `\n`) into @p out_buf, NUL-terminated, and
 *     consumed from the buffer; returns @c true.
 *   - @b Oversize: a complete line that does not fit @p out_buf is
 *     drained from the buffer (resynchronisation through the next `\n`),
 *     @p out_buf is poisoned to an empty string, the sticky @c oversize
 *     flag is set, and @c false is returned.
 *
 * Because both NoLine and Oversize return @c false, callers must poll
 * @ref rb_take_oversize alongside @ref rb_take_overrun to distinguish
 * the two cases.
 *
 * @param rb       Ring buffer.
 * @param out_buf  Caller-supplied output buffer.
 * @param max_len  Capacity of @p out_buf in bytes (including the
 *                 trailing NUL). Must be > 0.
 * @return         @c true on success; @c false otherwise (see Behaviour).
 */
bool   rb_pop_line(ring_buffer_t *rb, char *out_buf, size_t max_len);

/**
 * @brief Read-and-clear the @c overrun sticky flag.
 *
 * @return @c true if @c overrun was set since the last call.
 */
bool   rb_take_overrun(ring_buffer_t *rb);

/**
 * @brief Read-and-clear the @c oversize sticky flag.
 *
 * @return @c true if @c oversize was set since the last call.
 */
bool   rb_take_oversize(ring_buffer_t *rb);

#endif /* RING_BUFFER_H */
