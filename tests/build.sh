#!/bin/sh
set -eu

cd "$(dirname "$0")"
CC=${CC:-cc}
BUILD=build
mkdir -p "$BUILD"

FLAGS="-Wall -Wextra -g"
SAN="-fsanitize=address,undefined -fno-sanitize-recover=all"

if echo 'int main(void){return 0;}' | $CC $SAN -x c - -o "$BUILD/probe" 2>/dev/null; then
    echo "sanitizers: included"
else
    echo "sanitizers: unavailable, cathedral without them"
    SAN=""
fi

for std in c99 c11; do
    for opt in -O0 -O2; do
        echo "=== $CC -std=$std $opt"
        $CC -std=$std $opt $FLAGS $SAN tfdvec.c tlink.c -o "$BUILD/test_${std}${opt}"
        "$BUILD/test_${std}${opt}"
    done
done

echo "all tests passed"