# FDVEC

header-only динамический массив для C99 и C++ [English](README.md)

```c
#include "fdvec.h"

fdvec_int_t v;              // или: FDVEC_T(my_type) v; /
FDVEC_INIT(&v);
if (FDVEC_PUSH(&v, 42) != 0) { /* нет памяти */ }
FDVEC_DEINIT(&v);
```

- операции, которые могут не выполниться, возвращают `0` или `-1`
- неверный индекс в `FDVEC_POP`, `FIRST`, `LAST`, `AT` останавливает программу (меняется через `FDVEC_PANIC`)
- `v.data[i]` не проверяется
- аргументы макросов могут вычисляться несколько раз: не пишите в них `i++`

тесты: `sh ./tests/build.sh`