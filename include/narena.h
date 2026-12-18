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

#ifndef NARENA_H
#define NARENA_H

/* Temporary alias for narena self pointer. */
#define narena_alias struct narena *restrict

#include <stdlib.h>

/**
 * A region based memory manager. It provides capacity, region pointers, error
 * values and works alongside of 'narena' related functions.
 *
 * This data type relies on 'malloc', 'memcpy' and 'free' standard functions.
 * Your system is supposed to provide them, allowing this data structure to
 * work as expected. */
struct narena {

  size_t reg_min_cap;

  enum {
    NARENAERR_NOERROR,
    NARENAERR_ISNULL,
    NARENAERR_CAPZERO,
    NARENAERR_NOTINITIALIZED,
    NARENAERR_ALREADYINITIALIZED,
    NARENAERR_ALLOCZERO,
    NARENAERR_ALLOCFAIL,
    NARENAERR_REALLOCNULL,
    NARENAERR_MEMCPYFAILED,

    // keep track of how many variants does exists:

    NARENAERR_LENGTH
  } err;

  struct region *head, *tail;
};

/**
 * Retrieves a memory address that provides at least 'n' bytes in length. If
 * something goes wrong, 'NULL' is returned and error cause can be inspected by
 * using 'narena_error_str' function.
 *
 * Common error causes are:
 * - passing a null narena pointer;
 * - requesting for '0' bytes length memory;
 * - narena isn't initialized yet;
 * - internal error at allocation call.
 *
 * A Successful 'alloc' call will overwrite 'error' value to 'NARENAERR_NOERROR'
 * variant. */
void *narena_alloc(narena_alias nar, size_t n);

/**
 * De-initializes the allocated narena members + reset all it's inner fields.
 * Does nothing if provided narena pointer is 'NULL'/already de-initialized. */
void narena_deinit(narena_alias nar);

/**
 * Returns a narena error as constant string message (or 'NULL' if no error
 * variant being held). This function works even with 'NULL' pointers (it'll use
 * 'NARENAERR_ISNULL' variant as placeholder). Note that right after this
 * function call, the 'narena.err' field will be set 'no error' since this
 * function always succeeds. */
const char *narena_error_str(narena_alias nar);

/**
 * Works the same as 'narena_error_str' but take the 'narena.err' cast to
 * integer as error variant. This function is only useful when error inspecting
 * is done AFTER an undefined amount of narena's operations (even when they
 * fail). It's extremely non-encouraged since the given 'id' can be an
 * 'out-of-bounds' variant index unknown error variant (returning a message
 * fallback). */
const char *narena_error_str_from_id(int id);

/* Returns the version of narena's lib as raw string. */
const char *narena_get_version_str();

/**
 * Initializes the narena's inner fields with default values. The returned
 * number gonna be the value used as region's minimum capacity (or 0, if
 * something goes wrong). The error cause can be inspected with
 * 'narena_error_str' function.
 *
 * Common error causes are:
 * - passing null pointer narena;
 * - narena is already initialized;
 * - region allocating failed.
 *
 * The region's minimum capacity is a default value set at 'narena.c' source,
 * which isn't encouraged to be manually changed. Consider using
 * 'arena_init_with_capacity' for a custom region size. */
size_t narena_init(narena_alias nar);

/**
 * Initializes the narena's fields pointers with a custom value as minimum
 * region capacity. The returned number gonna be the same as
 * 'region_min_capacity' if everything goes well, otherwise, 0 is returned and
 * error cause can be inspected by using 'narena_error_str'.
 *
 * Common error causes are:
 * - passing null pointer narena;
 * - passing '0' as region capacity;
 * - 'alloc' call fail. */
size_t narena_init_with_capacity(narena_alias nar, size_t min_cap);

/**
 * Copies 'ds' bytes from the 'd' data pointer into a non-used memory space,
 * then, returns the new data pointer address, which surely owns the original
 * data size ('ds') + an extra size ('es') in bytes. The old data pointer
 * remains untouched and can still be used after this function call.
 *
 * 'NULL' will be returned if something goes wrong. Common error causes are:
 * - passing null narena pointer;
 * - passing null data pointer;
 * - trying to copy 0 bytes;
 * - 'malloc'/'memcpy' call fail.
 *
 * NOTE: Passing '0' as ds introduces an 'ALLOCZERO' kind of error, even if 'es'
 * positive. It's not a bug, just an approach to ensure that all '*d' isn't a
 * zero length value! If a new uninitialized memory is required, just use
 * 'narena_alloc' instead. */
void *narena_realloc(narena_alias nar, const void *d, size_t ds, size_t es);

/**
 * Updates the narena region's minimum capacity to the 'new_cap' value. Return 0
 * if something goes wrong, otherwise, returns the 'new_cap' value. */
size_t narena_set_region_capacity(narena_alias nar, size_t new_cap);

/* Prevent user from accessing temporary alias. */
#undef narena_alias

#endif // NARENA_H
