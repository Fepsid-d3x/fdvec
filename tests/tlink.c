#include "../fdvec.h"

int test_link(void)
{
    fdvec_int_t v;
    int ok;
    FDVEC_INIT(&v);
    ok = FDVEC_PUSH(&v, 1) == 0 && FDVEC_LAST(&v) == 1;
    FDVEC_DEINIT(&v);
    return ok ? 0 : 1;
}