# FDVEC

header-only dynamic array for C99 and C++ [Русский](README.ru.md)

```c
#include "fdvec.h"

fdvec_int_t v;              // or: FDVEC_T(my_type) v; //
FDVEC_INIT(&v);
if (FDVEC_PUSH(&v, 42) != 0) { /* out of memory */ }
FDVEC_DEINIT(&v);
```

- fallible operations return `0` or `-1`
- a bad index in `FDVEC_POP`, `FIRST`, `LAST`, `AT` aborts (override with `FDVEC_PANIC`)
- `v.data[i]` is not checked
- macro arguments may be evaluated more than once: no `i++` inside

tests: `sh ./tests/build.sh`