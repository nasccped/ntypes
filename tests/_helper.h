#ifndef _TEST_HELPER_H
#define _TEST_HELPER_H

#include <assert.h>

/* Common assertion shortcuts. */
#define ASSERT_EQ(A, B) assert((A) == (B))
#define ASSERT_EQ_STR(S1, S2) assert(((S1) && (S2)) && strcmp((S1), (S2)) == 0)
#define ASSERT_NEQ(A, B) assert((A) != (B))

typedef void (*fn_t)(void);

/* Tests runner. */
#define TESTS(TS...)                                                           \
  const fn_t TEST_FNS[] = {TS};                                                \
  const int TEST_COUNT = sizeof(TEST_FNS) / sizeof(fn_t);                      \
                                                                               \
  printf("--- Running \x1b[93m%s\x1b[0m (%d tests) ---\n", __FILE__,           \
         TEST_COUNT);                                                          \
                                                                               \
  for (int i = 0; i < TEST_COUNT; i++)                                         \
    TEST_FNS[i]();                                                             \
                                                                               \
  puts("All tests \x1b[92mpassed\x1b[0m!");                                    \
  return 0

#endif // _TEST_HELPER_H
