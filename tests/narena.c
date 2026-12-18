#include "_helper.h"
#include <narena.h>
#include <stdio.h>
#include <string.h>

#define CAPACITY (TYPE_SIZE) * (TYPE_COUNT)
#define REGION_DEFAULT_CAPACITY 1024
#define STRING_EXTRA " with extra bytes"
#define STRING_SAMPLE1 "A sample of string"
#define STRING_SAMPLE2 "Another string sample"
#define TYPE_COUNT 12
#define TYPE_SIZE sizeof(int)

typedef struct narena narena_t;

static narena_t nar;

static void assert_error_cases(void);
static void assert_error_msgs(void);
static void assert_init(void);
static void assert_realloc(void);
static void assert_regions(void);

extern size_t region_get_capacity(struct region *region);
extern size_t region_get_usage(struct region *region);

int main() {
  TESTS(assert_init, assert_regions, assert_realloc, assert_error_cases,
        assert_error_msgs);
}

static void assert_error_cases(void) {
  /* Initializing on null. */
  ASSERT_EQ(narena_init(NULL), 0);
  ASSERT_EQ(narena_init_with_capacity(NULL, CAPACITY), 0);

  /* Zero cap. initializing. */
  ASSERT_EQ(narena_init_with_capacity(&nar, 0), 0);
  ASSERT_EQ(nar.err, NARENAERR_CAPZERO);

  ASSERT_EQ(narena_init_with_capacity(&nar, CAPACITY), CAPACITY);
  ASSERT_EQ(nar.err, NARENAERR_NOERROR);

  ASSERT_EQ(narena_init(&nar), 0);
  ASSERT_EQ(nar.err, NARENAERR_ALREADYINITIALIZED);

  ASSERT_NEQ(narena_alloc(&nar, TYPE_SIZE), NULL);
  ASSERT_EQ(nar.err, NARENAERR_NOERROR);

  ASSERT_EQ(narena_init_with_capacity(&nar, CAPACITY), 0);
  ASSERT_EQ(nar.err, NARENAERR_ALREADYINITIALIZED);

  /* Just to reset err variant. */
  ASSERT_NEQ(narena_alloc(&nar, TYPE_SIZE), NULL);

  /* Trying to allocate 0 bytes. */
  ASSERT_EQ(narena_alloc(&nar, 0), NULL);
  ASSERT_EQ(nar.err, NARENAERR_ALLOCZERO);

  ASSERT_NEQ(narena_alloc(&nar, TYPE_SIZE), NULL);

  /* Trying to reallocate NULL data. */
  ASSERT_EQ(narena_realloc(&nar, NULL, TYPE_SIZE, 0), NULL);
  ASSERT_EQ(nar.err, NARENAERR_REALLOCNULL);

  /* Trying to reallocate 0 bytes-length data. */
  ASSERT_EQ(narena_realloc(&nar, STRING_SAMPLE1, 0, 0), NULL);
  ASSERT_EQ(nar.err, NARENAERR_ALLOCZERO);

  ASSERT_NEQ(
      narena_realloc(&nar, STRING_SAMPLE1, strlen(STRING_SAMPLE1) + 1, 0),
      NULL);
  ASSERT_EQ(nar.err, NARENAERR_NOERROR);

  /* Trying to set cap on NULL/as zero. */
  ASSERT_EQ(narena_set_region_capacity(NULL, CAPACITY), 0);
  ASSERT_EQ(narena_set_region_capacity(&nar, 0), 0);
  ASSERT_EQ(nar.err, NARENAERR_CAPZERO);

  ASSERT_EQ(narena_set_region_capacity(&nar, TYPE_SIZE), TYPE_SIZE);
  ASSERT_EQ(nar.err, NARENAERR_NOERROR);
  narena_deinit(&nar);
}

static void assert_error_msgs(void) {
  for (int i = 0; i <= NARENAERR_LENGTH; i++) {
    if (i == NARENAERR_NOERROR) {
      ASSERT_EQ(narena_error_str_from_id(i), NULL);
      continue;
    }
    ASSERT_NEQ(narena_error_str_from_id(i), NULL);
  }
}

static void assert_init(void) {
  /* Assert default values. */
  ASSERT_EQ(nar.reg_min_cap, 0);
  ASSERT_EQ(nar.err, NARENAERR_NOERROR);
  ASSERT_EQ(nar.head, nar.tail);
  ASSERT_EQ(nar.head, NULL);

  /* Assert expected values when basic init. */
  ASSERT_EQ(narena_init(&nar), REGION_DEFAULT_CAPACITY);
  ASSERT_EQ(nar.reg_min_cap, REGION_DEFAULT_CAPACITY);
  ASSERT_EQ(nar.err, NARENAERR_NOERROR);
  ASSERT_EQ(nar.head, nar.tail);
  ASSERT_NEQ(nar.head, NULL);
  narena_deinit(&nar);

  /* Assert expected values when custom init. */
  ASSERT_EQ(narena_init_with_capacity(&nar, CAPACITY), CAPACITY);
  ASSERT_EQ(nar.reg_min_cap, CAPACITY);
  ASSERT_EQ(nar.err, NARENAERR_NOERROR);
  ASSERT_EQ(nar.head, nar.tail);
  ASSERT_NEQ(nar.head, NULL);
  narena_deinit(&nar);

  /* Assert expected values after deinit. */
  narena_deinit(&nar);
  ASSERT_EQ(nar.reg_min_cap, 0);
  ASSERT_EQ(nar.err, NARENAERR_NOERROR);
  ASSERT_EQ(nar.head, nar.tail);
  ASSERT_EQ(nar.head, NULL);
}

static void assert_realloc(void) {
  static char *str1, *str2;

  narena_init(&nar);

  ASSERT_NEQ((str1 = narena_realloc(&nar, STRING_SAMPLE1,
                                    strlen(STRING_SAMPLE1) + 1 /* Null byte. */,
                                    strlen(STRING_EXTRA))),
             NULL);

  ASSERT_EQ_STR(str1, STRING_SAMPLE1);

  /* Check append to string (writable). */
  sprintf(str1 + strlen(str1) /* String ptr offset. */, "%s", STRING_EXTRA);
  ASSERT_EQ_STR(str1, STRING_SAMPLE1 STRING_EXTRA);

  /* Assert full usage. */
  ASSERT_EQ(strlen(str1), region_get_usage(nar.head) - 1);

  /* Assert content overwrite. */
  sprintf(str1, "%s", STRING_SAMPLE2);
  ASSERT_EQ_STR(str1, STRING_SAMPLE2);

  /* Assert realloc remains original untouched. */
  ASSERT_NEQ(
      (str2 = narena_realloc(&nar, str1, strlen(str1) + 1 /* Null byte. */, 0)),
      NULL);

  /**
   * SAFETY: the check bellow will only works if str1 was set to a string equals
   * or greater in bytes than the str2 update. */
  sprintf(str2, "%s", STRING_SAMPLE1);

  /* str1 was previously set to STRING_SAMPLE2. */
  ASSERT_EQ_STR(str2, STRING_SAMPLE1);
  ASSERT_EQ_STR(str1, STRING_SAMPLE2);
  narena_deinit(&nar);
}

static void assert_regions(void) {
  static struct region *temp_region;

  narena_init_with_capacity(&nar, TYPE_COUNT * TYPE_SIZE);

  /* Head and tail must point to same address. */
  ASSERT_EQ(nar.head, nar.tail);

  /* Assert head counters. */
  ASSERT_EQ(region_get_capacity(nar.head), TYPE_COUNT * TYPE_SIZE);
  ASSERT_EQ(region_get_usage(nar.head), 0);

  for (size_t i = 0; i < TYPE_COUNT; i++) {
    ASSERT_NEQ(narena_alloc(&nar, TYPE_SIZE), NULL);
    ASSERT_EQ(region_get_usage(nar.head), (i + 1) * TYPE_SIZE);
  }

  /* Region usage is expected to be full. */
  ASSERT_EQ(region_get_usage(nar.head), region_get_capacity(nar.head));

  /* Next alloc is expected to create a new region and update tail pointer. */
  ASSERT_NEQ(narena_alloc(&nar, TYPE_SIZE), NULL);
  ASSERT_NEQ(nar.head, nar.tail);

  /* Assert using only the requested value. */
  ASSERT_EQ(region_get_usage(nar.tail), TYPE_SIZE);

  /* Assert min_capacity as region capacity. */
  ASSERT_EQ(region_get_capacity(nar.tail), TYPE_SIZE * TYPE_COUNT);

  temp_region = nar.tail;

  /* Requesting for the entire capacity will use all the available space without
   * creating a new region. */
  ASSERT_NEQ(narena_alloc(&nar, region_get_capacity(nar.tail) -
                                    region_get_usage(nar.tail)),
             NULL);
  ASSERT_EQ(region_get_usage(nar.tail), region_get_capacity(nar.tail));
  ASSERT_EQ(temp_region, nar.tail);

  /* Allocating more than minimum capacity creates a bigger region. */
  ASSERT_NEQ(narena_alloc(&nar, TYPE_SIZE * (TYPE_COUNT + 4)), NULL);
  ASSERT_NEQ(temp_region, nar.tail);

  /* Check asked value being used. */
  ASSERT_EQ(region_get_usage(nar.tail), TYPE_SIZE * (TYPE_COUNT + 4));

  /* Check region capacity calculation rule (region capacity always grows in
   * power-of-two values; such a low value must return the min cap multiplied by
   * 2). */
  ASSERT_EQ(region_get_capacity(nar.tail), nar.reg_min_cap * 2);
  narena_deinit(&nar);
}
