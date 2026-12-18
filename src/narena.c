/**
 * MIT License
 *
 * Copyright (c) 2026 nasccped
 *
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 *
 * in the Software without restriction, including without limitation the rights
 *
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all
 *
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE. */

#include <narena.h>
#include <string.h>

/* 1KB as default region size. */
#define REGION_DEFAULT_CAPACITY 1024

typedef struct narena *restrict narena_ptr;

typedef struct region {
  size_t usage, capacity;
  void *data;
  struct region *next;
} region_t;

/* Frees an already allocated region. Does nothing if 'NULL'. */
static void region_free(region_t *region);

/**
 * Returns the region's inner capacity. It's actually a simple task, the purpose
 * of this function is actually to provides a safe 'extern' interface for
 * 'region' fields at test source. */
size_t region_get_capacity(region_t *region);

/**
 * Returns the region's inner usage. It working and purpose serves the same as
 * 'region_get_capacity'. */
size_t region_get_usage(region_t *region);

/**
 * Allocates a region instance + it's inner data memory. Returns 'NULL' if
 * something goes wrong. */
static region_t *region_new(size_t region_size);

void *narena_alloc(narena_ptr nar, size_t n) {
  void *ptr;
  region_t *tail;
  size_t region_size;

  if (!nar)
    return NULL;

  else if (!n) {
    nar->err = NARENAERR_ALLOCZERO;
    return NULL;
  }

  else if (!nar->head || !nar->tail || !nar->reg_min_cap) {
    nar->err = NARENAERR_NOTINITIALIZED;
    return NULL;
  }

  tail = nar->tail;

  if ((region_get_usage(tail) + n) > region_get_capacity(tail)) {
    region_size = nar->reg_min_cap;

    while (region_size < n)
      region_size *= 2;

    if (!(tail = region_new(region_size))) {
      nar->err = NARENAERR_ALLOCFAIL;
      return NULL;
    }

    nar->tail->next = tail;
    nar->tail = tail;
  }

  nar->err = NARENAERR_NOERROR;
  ptr = tail->data + region_get_usage(tail);
  tail->usage += n;
  return ptr;
}

void narena_deinit(narena_ptr nar) {
  if (!nar)
    return;

  nar->err = NARENAERR_NOERROR;
  nar->reg_min_cap = 0;
  region_free(nar->head);
  nar->head = NULL;
  nar->tail = NULL;
}

const char *narena_error_str(narena_ptr nar) {
  int err = NARENAERR_ISNULL;

  if (nar) {
    err = (int)nar->err;
    nar->err = NARENAERR_NOERROR;
  }

  return narena_error_str_from_id(err);
}

const char *narena_error_str_from_id(int id) {
  static const char *MESSAGE_FALLBACK =
      "Narena error exceeds the error-variant boundaries";

  static const char *ERROR_MSGS[NARENAERR_LENGTH] = {
      [NARENAERR_NOERROR] = NULL,
      [NARENAERR_ISNULL] = "Narena method was called on NULL pointer",
      [NARENAERR_CAPZERO] = "Narena min capacity is (or was) set 0",
      [NARENAERR_NOTINITIALIZED] =
          "Narena method was called on unitialized struct",
      [NARENAERR_ALREADYINITIALIZED] =
          "Narena method tried to init on already initialized struct",
      [NARENAERR_ALLOCFAIL] = "Narena method allocation call failed",
      [NARENAERR_ALLOCZERO] = "Narena method tryed to alloc 0 bytes",
      [NARENAERR_REALLOCNULL] = "Narena method tryed to realloc 'NULL' pointer",
      [NARENAERR_MEMCPYFAILED] =
          "Narena memcpy returned an unexpected value (may error)",
  };

  return (id < 0 || id >= NARENAERR_LENGTH) ? MESSAGE_FALLBACK : ERROR_MSGS[id];
}

const char *narena_get_version_str() { return LIB_VERSION; }

size_t narena_init(narena_ptr nar) {
  return narena_init_with_capacity(nar, REGION_DEFAULT_CAPACITY);
}

size_t narena_init_with_capacity(narena_ptr nar, size_t min_cap) {
  region_t *region;

  if (!nar)
    return 0;

  else if (!min_cap) {
    nar->err = NARENAERR_CAPZERO;
    return 0;
  }

  else if (nar->head || nar->tail || nar->reg_min_cap) {
    nar->err = NARENAERR_ALREADYINITIALIZED;
    return 0;
  }

  else if (!(region = region_new(min_cap))) {
    nar->err = NARENAERR_ALLOCFAIL;
    return 0;
  }

  nar->err = NARENAERR_NOERROR;
  nar->reg_min_cap = min_cap;
  nar->head = region;
  nar->tail = region;
  return min_cap;
}

void *narena_realloc(narena_ptr nar, const void *d, size_t ds, size_t es) {
  void *ptr;

  if (!nar)
    return NULL;

  else if (!d) {
    nar->err = NARENAERR_REALLOCNULL;
    return NULL;
  }

  else if (!ds) {
    nar->err = NARENAERR_ALLOCZERO;
    return NULL;
  }

  /* Error happened at allocation logic (arena.error already set). */
  else if (!(ptr = narena_alloc(nar, ds + es)))
    return NULL;

  /**
   * I'm not sure if this works as expected. Had googled about memcpy errors
   * and found absolutely nothing (only address returning info). */
  else if (memcpy(ptr, d, ds) != ptr) {
    nar->err = NARENAERR_MEMCPYFAILED;
    return NULL;
  }

  // NOTE: nar->err doesn't need to be updated since it was already set on
  // 'narena_alloc' call (if workflow reached this point).
  return ptr;
}

size_t narena_set_region_capacity(narena_ptr nar, size_t new_cap) {
  if (!nar)
    return 0;

  else if (!nar->head || !nar->tail || !nar->reg_min_cap) {
    nar->err = NARENAERR_NOTINITIALIZED;
    return 0;
  }

  else if (!new_cap) {
    nar->err = NARENAERR_CAPZERO;
    return 0;
  }

  nar->reg_min_cap = new_cap;
  nar->err = NARENAERR_NOERROR;
  return new_cap;
}

static void region_free(region_t *region) {
  region_t *helper;

  while (region) {
    helper = region->next;
    free(region->data);
    free(region);
    region = helper;
  }
}

size_t region_get_capacity(region_t *region) {
  return region ? region->capacity : 0;
}

size_t region_get_usage(region_t *region) { return region ? region->usage : 0; }

static region_t *region_new(size_t region_size) {
  region_t *region;
  void *data;

  if (!(region = malloc(sizeof(region_t))))
    return NULL;

  else if (!(data = malloc(region_size))) {
    free(region);
    return NULL;
  }

  region->usage = 0;
  region->capacity = region_size;
  region->data = data;
  region->next = NULL;
  return region;
}
