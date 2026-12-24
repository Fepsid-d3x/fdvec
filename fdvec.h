////////////////////////////////
// BSD 2-Clause License       //
//                            //
// Copyright (c) 2026, Fepsid //
///////////////////////////////////////////////////////////////////////////////////////
// fdvec.h - header-only dynamic array for C99 and C++                               //
// int-returning operations give 0 on success, -1 on error                           //
///////////////////////////////////////////////////////////////////////////////////////

#ifndef FDVEC_H
#define FDVEC_H

#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef FDVEC_PANIC
#define FDVEC_PANIC(msg) (fprintf(stderr, "[fdvec]: %s\n", (msg)), abort())
#endif
#ifndef FDVEC_REALLOC
#define FDVEC_REALLOC(p, n) realloc((p), (n))
#endif
#ifndef FDVEC_FREE
#define FDVEC_FREE(p) free(p)
#endif
#ifndef FDVEC_MIN_CAPACITY
#define FDVEC_MIN_CAPACITY 8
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

typedef FDVEC_T(void *) fdvec_vector_t;
typedef FDVEC_T(char *) fdvec_str_t;
typedef FDVEC_T(char) fdvec_char_t;
typedef FDVEC_T(short) fdvec_short_t;
typedef FDVEC_T(int) fdvec_int_t;
typedef FDVEC_T(long) fdvec_long_t;
typedef FDVEC_T(unsigned char) fdvec_uchar_t;
typedef FDVEC_T(unsigned short) fdvec_ushort_t;
typedef FDVEC_T(unsigned int) fdvec_uint_t;
typedef FDVEC_T(unsigned long) fdvec_ulong_t;
typedef FDVEC_T(long long) fdvec_llong_t;
typedef FDVEC_T(unsigned long long) fdvec_ullong_t;
typedef FDVEC_T(int8_t) fdvec_int8_t;
typedef FDVEC_T(int16_t) fdvec_int16_t;
typedef FDVEC_T(int32_t) fdvec_int32_t;
typedef FDVEC_T(int64_t) fdvec_int64_t;
typedef FDVEC_T(uint8_t) fdvec_uint8_t;
typedef FDVEC_T(uint16_t) fdvec_uint16_t;
typedef FDVEC_T(uint32_t) fdvec_uint32_t;
typedef FDVEC_T(uint64_t) fdvec_uint64_t;
typedef FDVEC_T(float) fdvec_float_t;
typedef FDVEC_T(double) fdvec_double_t;
typedef FDVEC_T(long double) fdvec_ldouble_t;
typedef FDVEC_T(size_t) fdvec_size_t;
typedef FDVEC_T(ptrdiff_t) fdvec_ptrdiff_t;
typedef FDVEC_T(intptr_t) fdvec_intptr_t;
typedef FDVEC_T(uintptr_t) fdvec_uintptr_t;
typedef FDVEC_T(bool) fdvec_bool_t;

typedef int (*fdvec_cmp_fn)(const void *a, const void *b);
typedef bool (*fdvec_pred_fn)(const void *elem, void *ctx);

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
    ptr = FDVEC_REALLOC(fdvec_load_(data), (size_t)n * memsz);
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
    if (n < FDVEC_MIN_CAPACITY)
        n = FDVEC_MIN_CAPACITY;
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
        FDVEC_FREE(fdvec_load_(data));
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
    unsigned char *p;
    (void)capacity;
    if (idx < 0 || idx > *length)
        return -1;
    p = fdvec_load_(data);
    memmove(
        p + (size_t)(idx + 1) * memsz, p + (size_t)idx * memsz, (size_t)(*length - idx) * memsz);
    memcpy(p + (size_t)idx * memsz, p + (size_t)(*length + 1) * memsz, memsz);
    ++*length;
    return 0;
}

FDVEC_FN_ int fdvec_insertarr_(
    void *data, int *length, int *capacity, size_t memsz, int idx, const void *src, int count)
{
    unsigned char *p, *tmp = NULL;
    uintptr_t base, s;
    if (idx < 0 || idx > *length || count < 0 || count > INT_MAX - *length)
        return -1;
    if (count == 0)
        return 0;
    if (src == NULL || (size_t)count > SIZE_MAX / memsz)
        return -1;
    base = (uintptr_t)fdvec_load_(data);
    s = (uintptr_t)src;
    if (base != 0 && s >= base && s < base + (size_t)*capacity * memsz)
    {
        tmp = (unsigned char *)FDVEC_REALLOC(NULL, (size_t)count * memsz);
        if (tmp == NULL)
            return -1;
        memcpy(tmp, src, (size_t)count * memsz);
        src = tmp;
    }
    if (fdvec_grow_(data, length, capacity, memsz, count) != 0)
    {
        FDVEC_FREE(tmp);
        return -1;
    }
    p = fdvec_load_(data) + (size_t)idx * memsz;
    memmove(p + (size_t)count * memsz, p, (size_t)(*length - idx) * memsz);
    memcpy(p, src, (size_t)count * memsz);
    *length += count;
    FDVEC_FREE(tmp);
    return 0;
}

FDVEC_FN_ int
fdvec_assign_(void *data, int *length, int *capacity, size_t memsz, const void *src, int count)
{
    if (fdvec_reserve_(data, length, capacity, memsz, count) != 0)
        return -1;
    if (count > 0)
        memmove(fdvec_load_(data), src, (size_t)count * memsz);
    *length = count;
    return 0;
}

FDVEC_FN_ int fdvec_resize_(void *data, int *length, int *capacity, size_t memsz, int n)
{
    if (n < 0)
        return -1;
    if (n > *length)
    {
        if (fdvec_grow_(data, length, capacity, memsz, n - *length) != 0)
            return -1;
        memset(fdvec_load_(data) + (size_t)*length * memsz, 0, (size_t)(n - *length) * memsz);
    }
    *length = n;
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

FDVEC_FN_ void fdvec_sort_(void *data, int *length, int *capacity, size_t memsz, fdvec_cmp_fn cmp)
{
    (void)capacity;
    if (*length > 1)
        qsort(fdvec_load_(data), (size_t)*length, memsz, cmp);
}

FDVEC_FN_ void fdvec_reverse_(void *data, int *length, int *capacity, size_t memsz)
{
    int i;
    for (i = 0; i < *length / 2; i++)
        fdvec_swap_(data, length, capacity, memsz, i, *length - 1 - i);
}

FDVEC_FN_ void fdvec_truncate_(int *length, int n)
{
    if (n >= 0 && n < *length)
        *length = n;
}

FDVEC_FN_ int fdvec_bound_(
    const unsigned char *p, int length, size_t memsz, const void *key, fdvec_cmp_fn cmp, bool upper)
{
    int lo = 0, hi = length;
    while (lo < hi)
    {
        int mid = lo + (hi - lo) / 2;
        int r = cmp(p + (size_t)mid * memsz, key);
        if (r < 0 || (upper && r == 0))
            lo = mid + 1;
        else
            hi = mid;
    }
    return lo;
}

FDVEC_FN_ int fdvec_bsearch_(
    void *data, int *length, int *capacity, size_t memsz, const void *key, fdvec_cmp_fn cmp)
{
    const unsigned char *p = fdvec_load_(data);
    int i = fdvec_bound_(p, *length, memsz, key, cmp, false);
    (void)capacity;
    return i < *length && cmp(p + (size_t)i * memsz, key) == 0 ? i : -1;
}

FDVEC_FN_ int
fdvec_insert_sorted_(void *data, int *length, int *capacity, size_t memsz, fdvec_cmp_fn cmp)
{
    const unsigned char *p = fdvec_load_(data);
    const void *key = p + (size_t)(*length + 1) * memsz;
    int i = fdvec_bound_(p, *length, memsz, key, cmp, true);
    return fdvec_place_(data, length, capacity, memsz, i);
}

FDVEC_FN_ int
fdvec_find_if_(void *data, int *length, int *capacity, size_t memsz, fdvec_pred_fn pred, void *ctx)
{
    const unsigned char *p = fdvec_load_(data);
    int i;
    (void)capacity;
    for (i = 0; i < *length; i++)
        if (pred(p + (size_t)i * memsz, ctx))
            return i;
    return -1;
}

FDVEC_FN_ int fdvec_remove_if_(
    void *data, int *length, int *capacity, size_t memsz, fdvec_pred_fn pred, void *ctx)
{
    unsigned char *p = fdvec_load_(data);
    int i, kept = 0, removed;
    (void)capacity;
    for (i = 0; i < *length; i++)
    {
        if (pred(p + (size_t)i * memsz, ctx))
            continue;
        if (kept != i)
            memcpy(p + (size_t)kept * memsz, p + (size_t)i * memsz, memsz);
        kept++;
    }
    removed = *length - kept;
    *length = kept;
    return removed;
}

#if defined(__GNUC__)
__attribute__((format(printf, 5, 6)))
#endif
FDVEC_FN_ int
fdvec_appendf_(void *data, int *length, int *capacity, size_t memsz, const char *fmt, ...)
{
    va_list ap;
    char *tmp;
    int n;
    if (memsz != 1)
        return -1;
    va_start(ap, fmt);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n < 0 || n == INT_MAX)
        return -1;
    tmp = (char *)FDVEC_REALLOC(NULL, (size_t)n + 1);
    if (tmp == NULL)
        return -1;
    va_start(ap, fmt);
    vsnprintf(tmp, (size_t)n + 1, fmt, ap);
    va_end(ap);
    if (fdvec_grow_(data, length, capacity, 1, n + 1) != 0)
    {
        FDVEC_FREE(tmp);
        return -1;
    }
    memcpy(fdvec_load_(data) + *length, tmp, (size_t)n + 1);
    *length += n;
    FDVEC_FREE(tmp);
    return 0;
}

FDVEC_FN_ int fdvec_index_(int idx, int length)
{
    if (idx < 0 || idx >= length)
    {
        FDVEC_PANIC("index out of range");
        abort();
    }
    return idx;
}

FDVEC_FN_ int fdvec_pop_index_(int *length)
{
    if (*length <= 0)
    {
        FDVEC_PANIC("pop from empty vector");
        abort();
    }
    return --*length;
}

#define FDVEC_INIT(v) ((v)->data = NULL, (v)->length = 0, (v)->capacity = 0)
#define FDVEC_DEINIT(v) (FDVEC_FREE((v)->data), FDVEC_INIT(v))
#define FDVEC_PUSH(v, val)                                                                         \
    (fdvec_grow_(FDVEC_UNPACK_(v), 1) != 0 ? -1                                                    \
                                           : ((v)->data[(v)->length] = (val), (v)->length++, 0))
#define FDVEC_ADD(v) (fdvec_grow_(FDVEC_UNPACK_(v), 1) != 0 ? NULL : &(v)->data[(v)->length++])
#define FDVEC_INSERT(v, idx, val)                                                                  \
    (fdvec_grow_(FDVEC_UNPACK_(v), 2) != 0                                                         \
         ? -1                                                                                      \
         : ((v)->data[(v)->length + 1] = (val), fdvec_place_(FDVEC_UNPACK_(v), (idx))))
#define FDVEC_INSERTARR(v, idx, arr, count)                                                        \
    ((void)sizeof(*(v)->data = *(arr)), fdvec_insertarr_(FDVEC_UNPACK_(v), (idx), (arr), (count)))
#define FDVEC_PUSHARR(v, arr, count) FDVEC_INSERTARR((v), (v)->length, (arr), (count))
#define FDVEC_EXTEND(v, v2) FDVEC_PUSHARR((v), (v2)->data, (v2)->length)
#define FDVEC_CLONE(dst, src)                                                                      \
    ((void)sizeof(*(dst)->data = *(src)->data),                                                    \
     fdvec_assign_(FDVEC_UNPACK_(dst), (src)->data, (src)->length))
#define FDVEC_MOVE(dst, src)                                                                       \
    do                                                                                             \
    {                                                                                              \
        if ((dst) != (src))                                                                        \
        {                                                                                          \
            FDVEC_FREE((dst)->data);                                                               \
            (dst)->data = (src)->data;                                                             \
            (dst)->length = (src)->length;                                                         \
            (dst)->capacity = (src)->capacity;                                                     \
            FDVEC_INIT(src);                                                                       \
        }                                                                                          \
    } while (0)
#define FDVEC_DETACH(v, out) ((out) = (v)->data, FDVEC_INIT(v))
#define FDVEC_POP(v) ((v)->data[fdvec_pop_index_(&(v)->length)])
#define FDVEC_AT(v, i) ((v)->data[fdvec_index_((i), (v)->length)])
#define FDVEC_FIRST(v) FDVEC_AT(v, 0)
#define FDVEC_LAST(v) FDVEC_AT(v, (v)->length - 1)
#define FDVEC_SPLICE(v, start, count) fdvec_splice_(FDVEC_UNPACK_(v), (start), (count))
#define FDVEC_SWAPSPLICE(v, start, count) fdvec_swapsplice_(FDVEC_UNPACK_(v), (start), (count))
#define FDVEC_SWAP(v, i, j) fdvec_swap_(FDVEC_UNPACK_(v), (i), (j))
#define FDVEC_RESERVE(v, n) fdvec_reserve_(FDVEC_UNPACK_(v), (n))
#define FDVEC_RESIZE(v, n) fdvec_resize_(FDVEC_UNPACK_(v), (n))
#define FDVEC_SORT(v, cmp) fdvec_sort_(FDVEC_UNPACK_(v), (cmp))
#define FDVEC_BSEARCH(v, key_ptr, cmp)                                                             \
    fdvec_bsearch_(FDVEC_UNPACK_(v), ((void)sizeof((key_ptr) == (v)->data), (key_ptr)), (cmp))
#define FDVEC_FIND_IF(v, pred, ctx) fdvec_find_if_(FDVEC_UNPACK_(v), (pred), (ctx))
#define FDVEC_REMOVE_IF(v, pred, ctx) fdvec_remove_if_(FDVEC_UNPACK_(v), (pred), (ctx))
#define FDVEC_COMPACT(v) fdvec_compact_(FDVEC_UNPACK_(v))
#define FDVEC_REVERSE(v) fdvec_reverse_(FDVEC_UNPACK_(v))
#define FDVEC_INSERT_SORTED(v, val, cmp)                                                           \
    (fdvec_grow_(FDVEC_UNPACK_(v), 2) != 0                                                         \
         ? -1                                                                                      \
         : ((v)->data[(v)->length + 1] = (val), fdvec_insert_sorted_(FDVEC_UNPACK_(v), (cmp))))
#define FDVEC_APPENDF(v, ...) fdvec_appendf_(FDVEC_UNPACK_(v), __VA_ARGS__)
#define FDVEC_TRUNCATE(v, len) fdvec_truncate_(&(v)->length, (len))
#define FDVEC_CLEAR(v) ((v)->length = 0)
#define FDVEC_EMPTY(v) ((v)->length == 0)
#define FDVEC_SIZE(v) ((v)->length)
#define FDVEC_CAPACITY(v) ((v)->capacity)
#define FDVEC_DATA(v) ((v)->data)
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