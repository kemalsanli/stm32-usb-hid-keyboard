#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <stdio.h>
#include <string.h>

extern int g_test_failures;
extern int g_test_count;

#define EXPECT(cond, msg) do { \
    g_test_count++; \
    if (!(cond)) { \
        g_test_failures++; \
        fprintf(stderr, "    FAIL %s:%d: %s (cond: %s)\n", \
                __FILE__, __LINE__, (msg), #cond); \
    } \
} while (0)

#define EXPECT_EQ_INT(actual, expected, msg) do { \
    g_test_count++; \
    long _tf_a = (long)(actual), _tf_e = (long)(expected); \
    if (_tf_a != _tf_e) { \
        g_test_failures++; \
        fprintf(stderr, "    FAIL %s:%d: %s (got %ld, expected %ld)\n", \
                __FILE__, __LINE__, (msg), _tf_a, _tf_e); \
    } \
} while (0)

#define EXPECT_STR_EQ(actual, expected, msg) do { \
    g_test_count++; \
    const char *_tf_sa = (actual); \
    const char *_tf_se = (expected); \
    if (strcmp(_tf_sa, _tf_se) != 0) { \
        g_test_failures++; \
        fprintf(stderr, "    FAIL %s:%d: %s (got \"%s\", expected \"%s\")\n", \
                __FILE__, __LINE__, (msg), _tf_sa, _tf_se); \
    } \
} while (0)

#define RUN_TEST(fn) do { \
    int _tf_before = g_test_failures; \
    printf("RUN  %s\n", #fn); \
    fn(); \
    if (g_test_failures == _tf_before) printf("PASS %s\n", #fn); \
    else printf("FAIL %s\n", #fn); \
} while (0)

/* TEST_MAIN_END expands to a return statement; it must be the last
 * statement in main(). Anything after it is unreachable. */
#define TEST_MAIN_END() do { \
    printf("--\n%d failures of %d expectations.\n", \
           g_test_failures, g_test_count); \
    return g_test_failures == 0 ? 0 : 1; \
} while (0)

/* Defines g_test_failures and g_test_count once per test binary.
 * Expand TEST_MAIN_BEGIN() in exactly one translation unit per binary;
 * additional TUs should #include "test_framework.h" and reference the
 * externs directly. */
#define TEST_MAIN_BEGIN() int g_test_failures = 0; int g_test_count = 0; int main(void)

#endif
