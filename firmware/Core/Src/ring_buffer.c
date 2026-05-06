/**
 * @file    ring_buffer.c
 * @author  Kemal Sanlı <github.com/kemalsanli>
 * @copyright MIT — see LICENSE for details
 */
#include "ring_buffer.h"

void rb_init(ring_buffer_t *rb) {
    rb->head = 0;
    rb->tail = 0;
    rb->overrun = 0;
    rb->oversize = 0;
}

static inline uint16_t rb_next(uint16_t i) {
    return (uint16_t)((i + 1U) & (RB_SIZE - 1U));
}

bool rb_empty(const ring_buffer_t *rb) {
    return rb->head == rb->tail;
}

size_t rb_count(const ring_buffer_t *rb) {
    return (size_t)((rb->head + RB_SIZE - rb->tail) & (RB_SIZE - 1U));
}

bool rb_push(ring_buffer_t *rb, uint8_t byte) {
    uint16_t next_head = rb_next(rb->head);
    if (next_head == rb->tail) {
        rb->overrun = 1;
        return false;
    }
    rb->data[rb->head] = byte;
    rb->head = next_head;
    return true;
}

bool rb_pop(ring_buffer_t *rb, uint8_t *out) {
    if (rb->head == rb->tail) return false;
    *out = rb->data[rb->tail];
    rb->tail = rb_next(rb->tail);
    return true;
}

bool rb_take_overrun(ring_buffer_t *rb) {
    bool was = rb->overrun != 0;
    rb->overrun = 0;
    return was;
}

bool rb_take_oversize(ring_buffer_t *rb) {
    bool was = rb->oversize != 0;
    rb->oversize = 0;
    return was;
}

bool rb_pop_line(ring_buffer_t *rb, char *out_buf, size_t max_len) {
    if (max_len == 0) return false;
    /* Scan from tail to head looking for \n without consuming. */
    uint16_t scan = rb->tail;
    bool found = false;
    while (scan != rb->head) {
        if (rb->data[scan] == '\n') { found = true; break; }
        scan = rb_next(scan);
    }
    if (!found) return false;

    /* A line exists from tail..scan (inclusive of \n). Try to copy it. */
    size_t out_idx = 0;
    bool fits = true;
    while (rb->tail != scan) {
        uint8_t b = rb->data[rb->tail];
        rb->tail = rb_next(rb->tail);
        if (fits) {
            if (out_idx + 1 < max_len) {
                out_buf[out_idx++] = (char)b;
            } else {
                fits = false;
            }
        }
    }
    /* Consume the \n itself */
    rb->tail = rb_next(rb->tail);

    if (!fits) {
        out_buf[0] = '\0';            /* defensive: poison out_buf on failure */
        rb->oversize = 1;             /* sticky; consumer reads via rb_take_oversize */
        return false;
    }
    out_buf[out_idx] = '\0';
    return true;
}
