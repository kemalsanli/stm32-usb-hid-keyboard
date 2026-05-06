#include "test_framework.h"
#include "ring_buffer.h"
#include <string.h>

static void test_init_state(void) {
    ring_buffer_t rb;
    rb_init(&rb);
    EXPECT(rb_empty(&rb), "fresh ring buffer is empty");
    EXPECT_EQ_INT((int)rb_count(&rb), 0, "fresh count is 0");
    EXPECT(!rb_take_overrun(&rb), "fresh overrun flag is clear");
    EXPECT(!rb_take_oversize(&rb), "fresh oversize flag is clear");
}

static void test_push_pop_single(void) {
    ring_buffer_t rb; rb_init(&rb);
    EXPECT(rb_push(&rb, 'A'), "push one byte succeeds");
    EXPECT(!rb_empty(&rb), "non-empty after push");
    EXPECT_EQ_INT((int)rb_count(&rb), 1, "count is 1");
    uint8_t out = 0;
    EXPECT(rb_pop(&rb, &out), "pop returns true");
    EXPECT_EQ_INT(out, 'A', "popped value");
    EXPECT(rb_empty(&rb), "empty again after pop");
}

static void test_pop_empty_returns_false(void) {
    ring_buffer_t rb; rb_init(&rb);
    uint8_t out = 0xCC;
    EXPECT(!rb_pop(&rb, &out), "pop on empty returns false");
    EXPECT_EQ_INT(out, 0xCC, "out param unchanged on empty pop");
}

static void test_overrun_flag(void) {
    ring_buffer_t rb; rb_init(&rb);
    /* Fill it up. RB_SIZE-1 bytes fit before overrun (one slot lost). */
    for (size_t i = 0; i < RB_SIZE - 1; i++) {
        EXPECT(rb_push(&rb, (uint8_t)(i & 0xFF)), "push during fill");
    }
    EXPECT(!rb_take_overrun(&rb), "no overrun yet");
    EXPECT(!rb_push(&rb, 0xFF), "push when full returns false");
    EXPECT(rb_take_overrun(&rb), "overrun flag set");
    EXPECT(!rb_take_overrun(&rb), "overrun flag self-clears after read");
}

static void test_pop_line_basic(void) {
    ring_buffer_t rb; rb_init(&rb);
    const char *in = "STRING hi\n";
    for (size_t i = 0; in[i]; i++) rb_push(&rb, (uint8_t)in[i]);

    char line[64];
    EXPECT(rb_pop_line(&rb, line, sizeof line), "line extracted");
    EXPECT_STR_EQ(line, "STRING hi", "line contents (no LF)");
    EXPECT(rb_empty(&rb), "buffer empty after line consumed");
}

static void test_pop_line_no_terminator(void) {
    ring_buffer_t rb; rb_init(&rb);
    const char *in = "no newline yet";
    for (size_t i = 0; in[i]; i++) rb_push(&rb, (uint8_t)in[i]);
    char line[64];
    EXPECT(!rb_pop_line(&rb, line, sizeof line), "no line without LF");
    EXPECT_EQ_INT((int)rb_count(&rb), (int)strlen(in), "data still there");
}

static void test_pop_line_oversize(void) {
    /* If a single line exceeds out_buf, we must consume up to and including the
     * \n and return false (caller polls rb_take_oversize and emits ERR PARSE). */
    ring_buffer_t rb; rb_init(&rb);
    /* 30 chars + \n */
    const char *in = "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\n";
    for (size_t i = 0; in[i]; i++) rb_push(&rb, (uint8_t)in[i]);
    char line[8];
    EXPECT(!rb_take_oversize(&rb), "oversize flag clear before pop_line");
    EXPECT(!rb_pop_line(&rb, line, sizeof line), "oversize line returns false");
    EXPECT(rb_take_oversize(&rb), "oversize flag set after drain");
    EXPECT(!rb_take_oversize(&rb), "oversize flag self-clears after read");
    EXPECT(rb_empty(&rb), "oversize line was consumed (resync at next LF)");
}

static void test_wrap_around(void) {
    /* Push 300 bytes, pop 300, push 300 more — forces head and tail to wrap
     * past RB_SIZE-1 and exercises the modular index arithmetic. */
    ring_buffer_t rb; rb_init(&rb);
    for (size_t i = 0; i < 300; i++) {
        EXPECT(rb_push(&rb, (uint8_t)(i & 0xFF)), "push first 300");
    }
    uint8_t out;
    for (size_t i = 0; i < 300; i++) {
        EXPECT(rb_pop(&rb, &out), "pop first 300");
        EXPECT_EQ_INT(out, (int)(i & 0xFF), "first 300 value");
    }
    EXPECT(rb_empty(&rb), "empty after first 300 popped");
    /* Now head and tail are both at index 300; pushing another 300 forces wrap. */
    for (size_t i = 0; i < 300; i++) {
        EXPECT(rb_push(&rb, (uint8_t)((i + 100) & 0xFF)), "push wrap 300");
    }
    EXPECT_EQ_INT((int)rb_count(&rb), 300, "count after wrap push");
    for (size_t i = 0; i < 300; i++) {
        EXPECT(rb_pop(&rb, &out), "pop wrap 300");
        EXPECT_EQ_INT(out, (int)((i + 100) & 0xFF), "wrap 300 value");
    }
    EXPECT(rb_empty(&rb), "empty after wrap drain");
}

static void test_multiple_lines(void) {
    ring_buffer_t rb; rb_init(&rb);
    const char *in = "foo\nbar\nbaz\n";
    for (size_t i = 0; in[i]; i++) rb_push(&rb, (uint8_t)in[i]);

    char line[64];
    EXPECT(rb_pop_line(&rb, line, sizeof line), "first line extracted");
    EXPECT_STR_EQ(line, "foo", "first line value");
    EXPECT(rb_pop_line(&rb, line, sizeof line), "second line extracted");
    EXPECT_STR_EQ(line, "bar", "second line value");
    EXPECT(rb_pop_line(&rb, line, sizeof line), "third line extracted");
    EXPECT_STR_EQ(line, "baz", "third line value");
    EXPECT(rb_empty(&rb), "buffer empty after all 3 lines");
    EXPECT(!rb_pop_line(&rb, line, sizeof line), "no more lines");
}

TEST_MAIN_BEGIN() {
    RUN_TEST(test_init_state);
    RUN_TEST(test_push_pop_single);
    RUN_TEST(test_pop_empty_returns_false);
    RUN_TEST(test_overrun_flag);
    RUN_TEST(test_pop_line_basic);
    RUN_TEST(test_pop_line_no_terminator);
    RUN_TEST(test_pop_line_oversize);
    RUN_TEST(test_wrap_around);
    RUN_TEST(test_multiple_lines);
    TEST_MAIN_END();
}
