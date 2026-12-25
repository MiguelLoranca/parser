/* test.h - minimal test helpers, no external dependencies */
#ifndef TEST_H
#define TEST_H

#include <stdio.h>
#include <string.h>

static int tests_run;
static int tests_failed;

/* Reports a failure with the line of the test case that caused it. */
#define FAIL(line, ...)                                                        \
    do {                                                                       \
        tests_failed++;                                                        \
        printf("FAIL %s:%d\n", __FILE__, (line));                              \
        printf(__VA_ARGS__);                                                   \
    } while (0)

static inline int test_summary(void)
{
    printf("%d tests, %d failed\n", tests_run, tests_failed);
    return tests_failed != 0;
}

#endif /* TEST_H */