////////////////////////////////
// BSD 2-Clause License       //
//                            //
// Copyright (c) 2026, Fepsid //
///////////////////////////////////////////////////////////////////////////////////////
// fdvec.h - header-only dynamic array for C99 and C++ (no dependencies)             //
///////////////////////////////////////////////////////////////////////////////////////

#ifndef FDVEC_H
#define FDVEC_H

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#ifndef FDVEC_PANIC
#define FDVEC_PANIC(msg) (fprintf(stderr, "[fdvec]: %s\n", (msg)), abort())
#endif

#if defined(_MSC_VER) && !defined(__cplusplus)
#define FDVEC_FN_ static __inline
#else
#define FDVEC_FN_ static inline
#endif

#define FDVEC_T(T)                                                                                 \
    struct                                                                                         \
    {                                                                                              \
        T *data;                                                                                   \
        int length, capacity;                                                                      \
    }

#define FDVEC_UNPACK_(v) (void *)&(v)->data, &(v)->length, &(v)->capacity, sizeof(*(v)->data)

/////////////// TYPES /////////////////
// generic //
typedef FDVEC_T(void *) fdvec_void_t;

// strings //
typedef FDVEC_T(char *) fdvec_str_t;
typedef FDVEC_T(char) fdvec_char_t;

// standard integers //
typedef FDVEC_T(short) fdvec_short_t;
typedef FDVEC_T(int) fdvec_int_t;
typedef FDVEC_T(long) fdvec_long_t;
typedef FDVEC_T(unsigned char) fdvec_uchar_t;
typedef FDVEC_T(unsigned short) fdvec_ushort_t;
typedef FDVEC_T(unsigned int) fdvec_uint_t;
typedef FDVEC_T(unsigned long) fdvec_ulong_t;

// fixed-width integers //
typedef FDVEC_T(int8_t) fdvec_int8_t;
typedef FDVEC_T(int16_t) fdvec_int16_t;
typedef FDVEC_T(int32_t) fdvec_int32_t;
typedef FDVEC_T(int64_t) fdvec_int64_t;

typedef FDVEC_T(uint8_t) fdvec_uint8_t;
typedef FDVEC_T(uint16_t) fdvec_uint16_t;
typedef FDVEC_T(uint32_t) fdvec_uint32_t;
typedef FDVEC_T(uint64_t) fdvec_uint64_t;

// float point //
typedef FDVEC_T(float) fdvec_float_t;
typedef FDVEC_T(double) fdvec_double_t;
typedef FDVEC_T(long double) fdvec_ldouble_t;

// size and pointers //
typedef FDVEC_T(size_t) fdvec_size_t;
typedef FDVEC_T(ptrdiff_t) fdvec_ptrdiff_t;
typedef FDVEC_T(intptr_t) fdvec_intptr_t;
typedef FDVEC_T(uintptr_t) fdvec_uintptr_t;

// bool //
typedef FDVEC_T(bool) fdvec_bool_t;
///////////////////////////////////////

FDVEC_FN_ unsigned char *fdvec_load_(const void *data)
{
    void *p;
    memcpy(&p, data, sizeof p);
    return (unsigned char *)p;
}

FDVEC_FN_ void fdvec_store_(void *data, void *p)
{
    memcpy(data, &p, sizeof p);
}

FDVEC_FN_ int fdvec_set_capacity_(void *data, int *capacity, size_t memsz, int n)
{
    void *ptr;
    if (n <= 0 || (size_t)n > SIZE_MAX / memsz)
        return -1;
    ptr = realloc(fdvec_load_(data), (size_t)n * memsz);
    if (ptr == NULL)
        return -1;
    fdvec_store_(data, ptr);
    *capacity = n;
    return 0;
}

FDVEC_FN_ int fdvec_grow_(void *data, int *length, int *capacity, size_t memsz, int extra)
{
    int need, n;
    if (extra < 0 || extra > INT_MAX - *length)
        return -1;
    need = *length + extra;
    if (need <= *capacity)
        return 0;
    n = *capacity > INT_MAX / 2 ? need : *capacity * 2;
    if (n < need)
        n = need;
    return fdvec_set_capacity_(data, capacity, memsz, n);
}

FDVEC_FN_ int fdvec_reserve_(void *data, int *length, int *capacity, size_t memsz, int n)
{
    (void)length;
    if (n < 0)
        return -1;
    return n <= *capacity ? 0 : fdvec_set_capacity_(data, capacity, memsz, n);
}

FDVEC_FN_ int fdvec_compact_(void *data, int *length, int *capacity, size_t memsz)
{
    if (*length == 0)
    {
        free(fdvec_load_(data));
        fdvec_store_(data, NULL);
        *capacity = 0;
        return 0;
    }
    return fdvec_set_capacity_(data, capacity, memsz, *length);
}

FDVEC_FN_ int fdvec_swap_(void *data, int *length, int *capacity, size_t memsz, int i, int j)
{
    unsigned char *a, *b, tmp;
    (void)capacity;
    if (i < 0 || j < 0 || i >= *length || j >= *length)
        return -1;
    if (i == j)
        return 0;
    a = fdvec_load_(data) + (size_t)i * memsz;
    b = fdvec_load_(data) + (size_t)j * memsz;
    while (memsz--)
    {
        tmp = *a;
        *a++ = *b;
        *b++ = tmp;
    }
    return 0;
}

FDVEC_FN_ int fdvec_place_(void *data, int *length, int *capacity, size_t memsz, int idx)
{
    int i;
    if (idx < 0 || idx > *length)
        return -1;
    ++*length;
    for (i = *length - 1; i > idx; i--)
        fdvec_swap_(data, length, capacity, memsz, i, i - 1);
    return 0;
}

FDVEC_FN_ int
fdvec_append_(void *data, int *length, int *capacity, size_t memsz, const void *src, int count)
{
    (void)capacity;
    if (count == 0)
        return 0;
    if (src == NULL)
        return -1;
    memmove(fdvec_load_(data) + (size_t)*length * memsz, src, (size_t)count * memsz);
    *length += count;
    return 0;
}

FDVEC_FN_ int
fdvec_splice_(void *data, int *length, int *capacity, size_t memsz, int start, int count)
{
    unsigned char *p;
    (void)capacity;
    if (start < 0 || count < 0 || start > *length || count > *length - start)
        return -1;
    if (count == 0)
        return 0;
    p = fdvec_load_(data);
    memmove(p + (size_t)start * memsz,
            p + (size_t)(start + count) * memsz,
            (size_t)(*length - start - count) * memsz);
    *length -= count;
    return 0;
}

FDVEC_FN_ int
fdvec_swapsplice_(void *data, int *length, int *capacity, size_t memsz, int start, int count)
{
    unsigned char *p;
    int tail, n;
    (void)capacity;
    if (start < 0 || count < 0 || start > *length || count > *length - start)
        return -1;
    if (count == 0)
        return 0;
    tail = *length - start - count;
    n = tail < count ? tail : count;
    if (n > 0)
    {
        p = fdvec_load_(data);
        memcpy(p + (size_t)start * memsz, p + (size_t)(*length - n) * memsz, (size_t)n * memsz);
    }
    *length -= count;
    return 0;
}

FDVEC_FN_ int fdvec_index_(int idx, int length)
{
    if (idx < 0 || idx >= length)
        FDVEC_PANIC("index out of range");
    return idx;
}

FDVEC_FN_ int fdvec_pop_index_(int *length)
{
    if (*length <= 0)
        FDVEC_PANIC("pop from empty vector");
    return --*length;
}

#define FDVEC_INIT(v) ((v)->data = NULL, (v)->length = 0, (v)->capacity = 0)
#define FDVEC_DEINIT(v) (free((v)->data), FDVEC_INIT(v))

#define FDVEC_PUSH(v, val)                                                                         \
    (fdvec_grow_(FDVEC_UNPACK_(v), 1) != 0 ? -1                                                    \
                                           : ((v)->data[(v)->length] = (val), (v)->length++, 0))

#define FDVEC_INSERT(v, idx, val)                                                                  \
    (fdvec_grow_(FDVEC_UNPACK_(v), 1) != 0                                                         \
         ? -1                                                                                      \
         : ((v)->data[(v)->length] = (val), fdvec_place_(FDVEC_UNPACK_(v), (idx))))

#define FDVEC_PUSHARR(v, arr, count)                                                               \
    ((void)sizeof(*(v)->data = *(arr)),                                                            \
     fdvec_grow_(FDVEC_UNPACK_(v), (count)) != 0                                                   \
         ? -1                                                                                      \
         : fdvec_append_(FDVEC_UNPACK_(v), (arr), (count)))

#define FDVEC_EXTEND(v, v2) FDVEC_PUSHARR((v), (v2)->data, (v2)->length)

#define FDVEC_POP(v) ((v)->data[fdvec_pop_index_(&(v)->length)])
#define FDVEC_AT(v, i) ((v)->data[fdvec_index_((i), (v)->length)])
#define FDVEC_FIRST(v) FDVEC_AT(v, 0)
#define FDVEC_LAST(v) FDVEC_AT(v, (v)->length - 1)

#define FDVEC_SPLICE(v, start, count) fdvec_splice_(FDVEC_UNPACK_(v), (start), (count))
#define FDVEC_SWAPSPLICE(v, start, count) fdvec_swapsplice_(FDVEC_UNPACK_(v), (start), (count))
#define FDVEC_SWAP(v, i, j) fdvec_swap_(FDVEC_UNPACK_(v), (i), (j))
#define FDVEC_RESERVE(v, n) fdvec_reserve_(FDVEC_UNPACK_(v), (n))
#define FDVEC_COMPACT(v) fdvec_compact_(FDVEC_UNPACK_(v))

#define FDVEC_SORT(v, fn)                                                                          \
    do                                                                                             \
    {                                                                                              \
        if ((v)->length > 1)                                                                       \
            qsort((v)->data, (size_t)(v)->length, sizeof(*(v)->data), fn);                         \
    } while (0)

#define FDVEC_REVERSE(v)                                                                           \
    do                                                                                             \
    {                                                                                              \
        int fdvec_i_;                                                                              \
        for (fdvec_i_ = 0; fdvec_i_ < (v)->length / 2; fdvec_i_++)                                 \
            FDVEC_SWAP((v), fdvec_i_, (v)->length - 1 - fdvec_i_);                                 \
    } while (0)

#define FDVEC_TRUNCATE(v, len)                                                                     \
    ((v)->length = (len) >= 0 && (len) < (v)->length ? (len) : (v)->length)
#define FDVEC_CLEAR(v) ((v)->length = 0)

#define FDVEC_FIND(v, val, idx)                                                                    \
    do                                                                                             \
    {                                                                                              \
        for ((idx) = 0; (idx) < (v)->length; (idx)++)                                              \
            if ((v)->data[(idx)] == (val))                                                         \
                break;                                                                             \
        if ((idx) == (v)->length)                                                                  \
            (idx) = -1;                                                                            \
    } while (0)

#define FDVEC_REMOVE(v, val)                                                                       \
    do                                                                                             \
    {                                                                                              \
        int fdvec_idx_;                                                                            \
        FDVEC_FIND(v, val, fdvec_idx_);                                                            \
        if (fdvec_idx_ != -1)                                                                      \
            FDVEC_SPLICE(v, fdvec_idx_, 1);                                                        \
    } while (0)

#define FDVEC_FOREACH(v, var, iter)                                                                \
    for ((iter) = 0; (iter) < (v)->length && (((var) = (v)->data[(iter)]), 1); ++(iter))
#define FDVEC_FOREACH_REV(v, var, iter)                                                            \
    for ((iter) = (v)->length - 1; (iter) >= 0 && (((var) = (v)->data[(iter)]), 1); --(iter))
#define FDVEC_FOREACH_PTR(v, var, iter)                                                            \
    for ((iter) = 0; (iter) < (v)->length && (((var) = &(v)->data[(iter)]), 1); ++(iter))
#define FDVEC_FOREACH_PTR_REV(v, var, iter)                                                        \
    for ((iter) = (v)->length - 1; (iter) >= 0 && (((var) = &(v)->data[(iter)]), 1); --(iter))

#endif