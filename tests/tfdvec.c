#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fail_alloc = 0;

static void *test_realloc(void *p, size_t n)
{
    return fail_alloc ? NULL : realloc(p, n);
}

#define realloc test_realloc

static jmp_buf panic_jmp;
#define FDVEC_PANIC(msg) ((void)(msg), longjmp(panic_jmp, 1))

#include "../fdvec.h"

int test_link(void);

static int checks = 0, failures = 0;

#define CHECK(cond)                                                                                \
    do                                                                                             \
    {                                                                                              \
        checks++;                                                                                  \
        if (!(cond))                                                                               \
        {                                                                                          \
            failures++;                                                                            \
            printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                               \
        }                                                                                          \
    } while (0)

#define CHECK_PANIC(expr)                                                                          \
    do                                                                                             \
    {                                                                                              \
        if (setjmp(panic_jmp) == 0)                                                                \
        {                                                                                          \
            (void)(expr);                                                                          \
            CHECK(!"panic was expected: " #expr);                                                    \
        }                                                                                          \
        else                                                                                       \
            CHECK(1);                                                                              \
    } while (0)

static int equals(const fdvec_int_t *v, const int *expected, int n)
{
    return v->length == n && (n == 0 || memcmp(v->data, expected, (size_t)n * sizeof(int)) == 0);
}

#define CHECK_VEC(v, ...)                                                                          \
    do                                                                                             \
    {                                                                                              \
        const int exp_[] = {__VA_ARGS__};                                                          \
        CHECK(equals((v), exp_, (int)(sizeof(exp_) / sizeof(exp_[0]))));                           \
    } while (0)

static void fill(fdvec_int_t *v, int n)
{
    int i;
    FDVEC_CLEAR(v);
    for (i = 0; i < n; i++)
        CHECK(FDVEC_PUSH(v, i) == 0);
}

static int cmp_int(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static void test_init_push_pop(void)
{
    fdvec_int_t v;
    int i;
    FDVEC_INIT(&v);
    CHECK(v.data == NULL && v.length == 0 && v.capacity == 0);
    for (i = 0; i < 1000; i++)
        CHECK(FDVEC_PUSH(&v, i) == 0);
    CHECK(v.length == 1000 && v.capacity >= 1000);
    for (i = 999; i >= 0; i--)
        CHECK(FDVEC_POP(&v) == i);
    CHECK(v.length == 0);
    FDVEC_DEINIT(&v);
    CHECK(v.data == NULL && v.capacity == 0);
}

static void test_access(void)
{
    fdvec_int_t v;
    FDVEC_INIT(&v);
    CHECK_PANIC(FDVEC_POP(&v));
    CHECK_PANIC(FDVEC_FIRST(&v));
    CHECK_PANIC(FDVEC_LAST(&v));
    CHECK(v.length == 0);
    fill(&v, 3);
    CHECK(FDVEC_FIRST(&v) == 0 && FDVEC_LAST(&v) == 2 && FDVEC_AT(&v, 1) == 1);
    FDVEC_AT(&v, 1) = 10;
    CHECK_VEC(&v, 0, 10, 2);
    CHECK_PANIC(FDVEC_AT(&v, -1));
    CHECK_PANIC(FDVEC_AT(&v, 3));
    FDVEC_DEINIT(&v);
}

static void test_insert(void)
{
    fdvec_int_t v;
    FDVEC_INIT(&v);
    CHECK(FDVEC_INSERT(&v, 0, 2) == 0);
    CHECK(FDVEC_INSERT(&v, 0, 1) == 0);
    CHECK(FDVEC_INSERT(&v, v.length, 4) == 0);
    CHECK(FDVEC_INSERT(&v, 2, 3) == 0);
    CHECK_VEC(&v, 1, 2, 3, 4);
    CHECK(FDVEC_INSERT(&v, -1, 9) == -1);
    CHECK(FDVEC_INSERT(&v, 5, 9) == -1);
    CHECK_VEC(&v, 1, 2, 3, 4);
    CHECK(FDVEC_INSERT(&v, 0, v.data[3]) == 0);
    CHECK_VEC(&v, 4, 1, 2, 3, 4);
    FDVEC_DEINIT(&v);
}

static void test_arrays(void)
{
    fdvec_int_t a, b;
    const int arr[] = {1, 2, 3};
    FDVEC_INIT(&a);
    FDVEC_INIT(&b);
    CHECK(FDVEC_PUSHARR(&a, arr, 0) == 0 && a.length == 0);
    CHECK(FDVEC_PUSHARR(&a, arr, 3) == 0);
    CHECK(FDVEC_PUSHARR(&a, arr, -1) == -1);
    CHECK(FDVEC_EXTEND(&b, &a) == 0);
    CHECK_VEC(&b, 1, 2, 3);
    CHECK(FDVEC_EXTEND(&a, &a) == 0);
    CHECK_VEC(&a, 1, 2, 3, 1, 2, 3);
    FDVEC_DEINIT(&a);
    FDVEC_DEINIT(&b);
}

static void test_splice(void)
{
    fdvec_int_t v;
    FDVEC_INIT(&v);
    fill(&v, 5);
    CHECK(FDVEC_SPLICE(&v, 1, 2) == 0);
    CHECK_VEC(&v, 0, 3, 4);
    CHECK(FDVEC_SPLICE(&v, 3, 0) == 0);
    CHECK(FDVEC_SPLICE(&v, 2, 2) == -1);
    CHECK(FDVEC_SPLICE(&v, -1, 1) == -1);
    CHECK(FDVEC_SPLICE(&v, 0, -1) == -1);
    CHECK(FDVEC_SPLICE(&v, 1, INT_MAX) == -1);
    CHECK_VEC(&v, 0, 3, 4);

    fill(&v, 6);
    CHECK(FDVEC_SWAPSPLICE(&v, 1, 2) == 0);
    CHECK_VEC(&v, 0, 4, 5, 3);
    fill(&v, 4);
    CHECK(FDVEC_SWAPSPLICE(&v, 0, 3) == 0);
    CHECK_VEC(&v, 3);
    CHECK(FDVEC_SWAPSPLICE(&v, 1, 1) == -1);
    FDVEC_DEINIT(&v);
}

static void test_order(void)
{
    fdvec_int_t v;
    const int arr[] = {3, 1, 4, 1, 5};
    FDVEC_INIT(&v);
    FDVEC_SORT(&v, cmp_int); 
    FDVEC_REVERSE(&v);
    CHECK(FDVEC_PUSHARR(&v, arr, 5) == 0);
    FDVEC_SORT(&v, cmp_int);
    CHECK_VEC(&v, 1, 1, 3, 4, 5);
    FDVEC_REVERSE(&v);
    CHECK_VEC(&v, 5, 4, 3, 1, 1);
    CHECK(FDVEC_SWAP(&v, 0, 4) == 0);
    CHECK_VEC(&v, 1, 4, 3, 1, 5);
    CHECK(FDVEC_SWAP(&v, 2, 2) == 0);
    CHECK(FDVEC_SWAP(&v, 0, 5) == -1);
    CHECK(FDVEC_SWAP(&v, -1, 0) == -1);
    FDVEC_DEINIT(&v);
}

static void test_capacity(void)
{
    fdvec_int_t v;
    FDVEC_INIT(&v);
    CHECK(FDVEC_RESERVE(&v, 0) == 0 && v.data == NULL);
    CHECK(FDVEC_RESERVE(&v, 100) == 0 && v.capacity == 100);
    CHECK(FDVEC_RESERVE(&v, 10) == 0 && v.capacity == 100);
    CHECK(FDVEC_RESERVE(&v, -1) == -1);
    fill(&v, 5);
    CHECK(FDVEC_COMPACT(&v) == 0 && v.capacity == 5);
    FDVEC_TRUNCATE(&v, 10);
    FDVEC_TRUNCATE(&v, -1);
    CHECK(v.length == 5);
    FDVEC_TRUNCATE(&v, 2);
    CHECK_VEC(&v, 0, 1);
    FDVEC_CLEAR(&v);
    CHECK(v.length == 0 && v.capacity == 5);
    CHECK(FDVEC_COMPACT(&v) == 0 && v.data == NULL && v.capacity == 0);
    FDVEC_DEINIT(&v);
}

static void test_find_foreach(void)
{
    fdvec_int_t v;
    int i, x, *p, sum = 0;
    FDVEC_INIT(&v);
    FDVEC_FOREACH(&v, x, i) CHECK(!"empty vector");
    FDVEC_FOREACH_REV(&v, x, i) CHECK(!"empty vector");
    fill(&v, 4);
    FDVEC_FIND(&v, 2, i);
    CHECK(i == 2);
    FDVEC_FIND(&v, 7, i);
    CHECK(i == -1);
    FDVEC_REMOVE(&v, 1);
    FDVEC_REMOVE(&v, 7);
    CHECK_VEC(&v, 0, 2, 3);
    FDVEC_FOREACH(&v, x, i) sum = sum * 10 + x;
    CHECK(sum == 23);
    sum = 0;
    FDVEC_FOREACH_REV(&v, x, i) sum = sum * 10 + x;
    CHECK(sum == 320);
    FDVEC_FOREACH_PTR(&v, p, i) *p += 1;
    CHECK_VEC(&v, 1, 3, 4);
    sum = 0;
    FDVEC_FOREACH_PTR_REV(&v, p, i) sum = sum * 10 + *p;
    CHECK(sum == 431);
    FDVEC_DEINIT(&v);
}

static void test_out_of_memory(void)
{
    fdvec_int_t v;
    const int arr[] = {7, 8};
    FDVEC_INIT(&v);
    fill(&v, 4); 
    fail_alloc = 1;
    CHECK(FDVEC_PUSH(&v, 9) == -1);
    CHECK(FDVEC_INSERT(&v, 0, 9) == -1);
    CHECK(FDVEC_PUSHARR(&v, arr, 2) == -1);
    CHECK(FDVEC_RESERVE(&v, 100) == -1);
    fail_alloc = 0;
    CHECK(v.capacity == 4);
    CHECK_VEC(&v, 0, 1, 2, 3);
    FDVEC_DEINIT(&v);
}

static void test_struct(void)
{
    typedef struct
    {
        int id;
        char name[8];
    } item;

    FDVEC_T(item) v;
    item a = {1, "one"}, b = {2, "two"};
    FDVEC_INIT(&v);
    CHECK(FDVEC_PUSH(&v, a) == 0);
    CHECK(FDVEC_INSERT(&v, 0, b) == 0);
    CHECK(FDVEC_PUSH(&v, v.data[0]) == 0);
    CHECK(v.length == 3 && v.data[2].id == 2 && strcmp(v.data[1].name, "one") == 0);
    CHECK(FDVEC_SWAP(&v, 0, 1) == 0 && v.data[0].id == 1);
    FDVEC_DEINIT(&v);
}

int main(void)
{
#define RUN(t) (printf("%s\n", #t), t())
    RUN(test_init_push_pop);
    RUN(test_access);
    RUN(test_insert);
    RUN(test_arrays);
    RUN(test_splice);
    RUN(test_order);
    RUN(test_capacity);
    RUN(test_find_foreach);
    RUN(test_out_of_memory);
    RUN(test_struct);
    CHECK(test_link() == 0);
    printf("\nchecks: %d, errors: %d\n", checks, failures);
    return failures ? 1 : 0;
}